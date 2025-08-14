#include "arduino_model.h"
#include <math.h>
#include <string.h>

float global_reward = 0.0f;
unsigned long current_time_ms = 0;

// Initialize layers with simple test weights
DenseLayer dense1 = {
    .input_dim = 4,
    .output_dim = 3,
    .weights = {
        {0.1f, 0.2f, 0.3f},
        {0.4f, 0.5f, 0.6f},
        {0.7f, 0.8f, 0.9f},
        {0.01f, 0.02f, 0.03f},
    },
    .bias = {0.01f, 0.02f, 0.03f},
    .pre_trace = {0},
    .post_trace = {0},
    .eligibility = {{0}},
    .last_spike_time = {0}
};

DenseLayer dense2 = {
    .input_dim = 3,
    .output_dim = 2,
    .weights = {
        {0.2f, 0.3f},
        {0.4f, 0.5f},
        {0.6f, 0.7f},
    },
    .bias = {0.01f, 0.02f},
    .pre_trace = {0},
    .post_trace = {0},
    .eligibility = {{0}},
    .last_spike_time = {0}
};

// Activation functions - ESP32 optimized
float activation_relu(float x) {
    return fmaxf(0.0f, x);  // Use fmaxf for better ESP32 performance
}

float activation_tanh(float x) {
    return tanhf(x);  // Use tanhf for better performance
}

float activation_sigmoid(float x) {
    return 1.0f / (1.0f + expf(-x));  // Use expf for better performance
}

// Forward pass through a layer
void dense_forward(DenseLayer *layer, float input[]) {
    for (int j = 0; j < layer->output_dim; j++) {
        float sum = layer->bias[j];
        for (int i = 0; i < layer->input_dim; i++) {
            sum += input[i] * layer->weights[i][j];
        }
        layer->outputs[j] = activation_relu(sum);
    }
}

// Hebbian learning algorithm
void hebbian_update(DenseLayer *layer, float input[], float output[], float lr) {
    for (int i = 0; i < layer->input_dim; i++) {
        for (int j = 0; j < layer->output_dim; j++) {
            // Classic Hebbian: Δw = η * pre * post
            layer->weights[i][j] += lr * input[i] * output[j];
            
            // Weight decay to prevent runaway growth
            layer->weights[i][j] *= 0.9999f;
        }
    }
}

// STDP learning algorithm
void stdp_update(DenseLayer *layer, float input[], float output[], float dt_ms) {
    // Update pre-synaptic traces
    for (int i = 0; i < layer->input_dim; i++) {
        layer->pre_trace[i] *= expf(-dt_ms / STDP_TAU_PLUS);
        if (input[i] > 0.5f) {  // Spike threshold
            layer->pre_trace[i] += 1.0f;
            layer->last_spike_time[i] = current_time_ms;
        }
    }
    
    // Update post-synaptic traces and apply STDP
    for (int j = 0; j < layer->output_dim; j++) {
        layer->post_trace[j] *= expf(-dt_ms / STDP_TAU_MINUS);
        if (output[j] > 0.5f) {  // Spike threshold
            layer->post_trace[j] += 1.0f;
            
            // LTP: strengthen weights from recently active pre-synaptic neurons
            for (int i = 0; i < layer->input_dim; i++) {
                layer->weights[i][j] += STDP_A_PLUS * layer->pre_trace[i];
            }
        }
        
        // LTD: weaken weights to recently active post-synaptic neurons
        for (int i = 0; i < layer->input_dim; i++) {
            if (input[i] > 0.5f) {
                layer->weights[i][j] -= STDP_A_MINUS * layer->post_trace[j];
            }
        }
    }
}

// Reward-modulated Hebbian learning algorithm
void reward_hebbian_update(DenseLayer *layer, float input[], float output[], float reward, float lr) {
    for (int i = 0; i < layer->input_dim; i++) {
        for (int j = 0; j < layer->output_dim; j++) {
            // Decay eligibility trace
            layer->eligibility[i][j] *= 0.95f;
            
            // Add current correlation
            layer->eligibility[i][j] += input[i] * output[j];
            
            // Apply reward modulation: Δw = η * reward * eligibility
            layer->weights[i][j] += lr * reward * layer->eligibility[i][j];
            
            // Optional weight bounds for stability
            if (layer->weights[i][j] > 2.0f) layer->weights[i][j] = 2.0f;
            if (layer->weights[i][j] < -2.0f) layer->weights[i][j] = -2.0f;
        }
    }
}

// Main model functions
void model_forward(float input[], float output[]) {
    float temp_buffer[32];
    
    // Layer 1
    dense_forward(&dense1, input);
    memcpy(temp_buffer, dense1.outputs, dense1.output_dim * sizeof(float));
    
    // Layer 2
    dense_forward(&dense2, temp_buffer);
    memcpy(output, dense2.outputs, dense2.output_dim * sizeof(float));
}

void model_update(float input[], float reward) {
    static float last_input[32];
    static float last_output[32];
    static unsigned long last_update_time = 0;
    
    // Store current input and get output
    memcpy(last_input, input, sizeof(float) * 4);
    model_forward(input, last_output);
    
    unsigned long dt = current_time_ms - last_update_time;
    last_update_time = current_time_ms;
    
    float *layer_input = last_input;
    
    // Update layer 1
    #ifdef USE_HEBBIAN
    hebbian_update(&dense1, layer_input, dense1.outputs, LEARNING_RATE);
    #elif defined(USE_STDP)
    stdp_update(&dense1, layer_input, dense1.outputs, (float)dt);
    #elif defined(USE_REWARD_HEBBIAN)
    reward_hebbian_update(&dense1, layer_input, dense1.outputs, reward, LEARNING_RATE);
    #endif
    
    layer_input = dense1.outputs;
    
    // Update layer 2
    #ifdef USE_HEBBIAN
    hebbian_update(&dense2, layer_input, dense2.outputs, LEARNING_RATE);
    #elif defined(USE_STDP)
    stdp_update(&dense2, layer_input, dense2.outputs, (float)dt);
    #elif defined(USE_REWARD_HEBBIAN)
    reward_hebbian_update(&dense2, layer_input, dense2.outputs, reward, LEARNING_RATE);
    #endif
}

void model_reset_traces(void) {
    memset(dense1.pre_trace, 0, sizeof(dense1.pre_trace));
    memset(dense1.post_trace, 0, sizeof(dense1.post_trace));
    memset(dense1.eligibility, 0, sizeof(dense1.eligibility));
    memset(dense2.pre_trace, 0, sizeof(dense2.pre_trace));
    memset(dense2.post_trace, 0, sizeof(dense2.post_trace));
    memset(dense2.eligibility, 0, sizeof(dense2.eligibility));
}

// ESP32 specific functions
#ifdef ESP32
void model_print_weights(void) {
    Serial.println("=== Neural Network Weights ===");
    Serial.println("Layer 1 weights:");
    for (int i = 0; i < dense1.input_dim; i++) {
        Serial.printf("  Input %d: ", i);
        for (int j = 0; j < dense1.output_dim; j++) {
            Serial.printf("%.4f ", dense1.weights[i][j]);
        }
        Serial.println();
    }
    
    Serial.println("Layer 2 weights:");
    for (int i = 0; i < dense2.input_dim; i++) {
        Serial.printf("  Input %d: ", i);
        for (int j = 0; j < dense2.output_dim; j++) {
            Serial.printf("%.4f ", dense2.weights[i][j]);
        }
        Serial.println();
    }
    Serial.println("===============================");
}

void model_get_stats(float *avg_weight1, float *avg_weight2, float *total_change) {
    float sum1 = 0.0f, sum2 = 0.0f;
    int count1 = 0, count2 = 0;
    
    // Calculate average weights
    for (int i = 0; i < dense1.input_dim; i++) {
        for (int j = 0; j < dense1.output_dim; j++) {
            sum1 += fabsf(dense1.weights[i][j]);
            count1++;
        }
    }
    
    for (int i = 0; i < dense2.input_dim; i++) {
        for (int j = 0; j < dense2.output_dim; j++) {
            sum2 += fabsf(dense2.weights[i][j]);
            count2++;
        }
    }
    
    *avg_weight1 = sum1 / count1;
    *avg_weight2 = sum2 / count2;
    *total_change = (*avg_weight1 + *avg_weight2) / 2.0f;
}
#endif

// Utility functions
void model_set_reward(float reward) {
    global_reward = reward;
}

float model_get_confidence(float output[], int size) {
    if (size < 2) return output[0];
    
    // Return the difference between top two outputs
    float max1 = -1000.0f, max2 = -1000.0f;
    for (int i = 0; i < size; i++) {
        if (output[i] > max1) {
            max2 = max1;
            max1 = output[i];
        } else if (output[i] > max2) {
            max2 = output[i];
        }
    }
    return max1 - max2;
}

int model_get_prediction(float output[], int size) {
    int best_idx = 0;
    float best_val = output[0];
    
    for (int i = 1; i < size; i++) {
        if (output[i] > best_val) {
            best_val = output[i];
            best_idx = i;
        }
    }
    return best_idx;
}
