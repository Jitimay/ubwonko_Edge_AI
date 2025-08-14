#include "model.h"
#include <math.h>
#include <string.h>

float global_reward = 0.0f;
unsigned long current_time_ms = 0;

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

float activation_relu(float x) {
    return fmaxf(0.0f, x);
}

float activation_tanh(float x) {
    return tanhf(x);
}

float activation_sigmoid(float x) {
    return 1.0f / (1.0f + expf(-x));
}

void dense_forward(DenseLayer *layer, float input[]) {
    for (int j = 0; j < layer->output_dim; j++) {
        float sum = layer->bias[j];
        for (int i = 0; i < layer->input_dim; i++) {
            sum += input[i] * layer->weights[i][j];
        }
        // Layer 1 activation: relu
        if (layer == &dense1) {
            layer->outputs[j] = activation_relu(sum);
        // Layer 2 activation: relu
        } else if (layer == &dense2) {
            layer->outputs[j] = activation_relu(sum);
        } else {
            layer->outputs[j] = activation_relu(sum);  // Default fallback
        }
    }
}

void hebbian_update(DenseLayer *layer, float input[], float output[], float lr) {
    for (int i = 0; i < layer->input_dim; i++) {
        for (int j = 0; j < layer->output_dim; j++) {
            // Classic Hebbian: Δw = η * pre * post
            layer->weights[i][j] += lr * input[i] * output[j];
            
            // Optional weight decay to prevent runaway growth
            layer->weights[i][j] *= 0.9999f;
        }
    }
}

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

void reward_hebbian_update(DenseLayer *layer, float input[], float output[], float reward, float lr) {
    // Update eligibility traces
    for (int i = 0; i < layer->input_dim; i++) {
        for (int j = 0; j < layer->output_dim; j++) {
            // Decay existing eligibility
            layer->eligibility[i][j] *= 0.95f;
            
            // Add current pre-post correlation
            layer->eligibility[i][j] += input[i] * output[j];
            
            // Apply reward modulation: Δw = η * reward * eligibility
            layer->weights[i][j] += lr * reward * layer->eligibility[i][j];
        }
    }
}

void update_traces(DenseLayer *layer, float input[], float output[]) {
    // Update eligibility traces for reward-modulated learning
    for (int i = 0; i < layer->input_dim; i++) {
        for (int j = 0; j < layer->output_dim; j++) {
            layer->eligibility[i][j] = layer->eligibility[i][j] * 0.9f + input[i] * output[j];
        }
    }
}

void apply_reward_modulation(DenseLayer *layer, float reward) {
    for (int i = 0; i < layer->input_dim; i++) {
        for (int j = 0; j < layer->output_dim; j++) {
            layer->weights[i][j] += LEARNING_RATE * reward * layer->eligibility[i][j];
        }
    }
}

void model_forward(float input[], float output[]) {
    float temp_buffers[2][32];
    float *cur_input = input;
    
    dense_forward(&dense1, cur_input);
    memcpy(temp_buffers[0], dense1.outputs, dense1.output_dim * sizeof(float));
    cur_input = temp_buffers[0];
    dense_forward(&dense2, cur_input);
    memcpy(output, dense2.outputs, dense2.output_dim * sizeof(float));
}

void model_update(float input[], float reward) {
    static float last_input[32];
    static float last_output[32];
    static unsigned long last_update_time = 0;
    
    // Store current input and get output
    memcpy(last_input, input, sizeof(float) * 32);
    model_forward(input, last_output);
    
    unsigned long dt = current_time_ms - last_update_time;
    last_update_time = current_time_ms;
    
    float *layer_input = last_input;
    
    // Update layer 1
#ifdef USE_HEBBIAN
    hebbian_update(&dense1, layer_input, dense1.outputs, LEARNING_RATE);
    (void)reward; (void)dt; // Suppress unused parameter warnings
#elif defined(USE_STDP)
    stdp_update(&dense1, layer_input, dense1.outputs, (float)dt);
    (void)reward; // Suppress unused parameter warning
#elif defined(USE_REWARD_HEBBIAN)
    reward_hebbian_update(&dense1, layer_input, dense1.outputs, reward, LEARNING_RATE);
    (void)dt; // Suppress unused parameter warning
#endif
    layer_input = dense1.outputs;
    
    // Update layer 2
#ifdef USE_HEBBIAN
    hebbian_update(&dense2, layer_input, dense2.outputs, LEARNING_RATE);
    (void)reward; (void)dt; // Suppress unused parameter warnings
#elif defined(USE_STDP)
    stdp_update(&dense2, layer_input, dense2.outputs, (float)dt);
    (void)reward; // Suppress unused parameter warning
#elif defined(USE_REWARD_HEBBIAN)
    reward_hebbian_update(&dense2, layer_input, dense2.outputs, reward, LEARNING_RATE);
    (void)dt; // Suppress unused parameter warning
#endif
    
}

void model_set_reward(float reward) {
    global_reward = reward;
}

void model_reset_traces(void) {
    memset(dense1.pre_trace, 0, sizeof(dense1.pre_trace));
    memset(dense1.post_trace, 0, sizeof(dense1.post_trace));
    memset(dense1.eligibility, 0, sizeof(dense1.eligibility));
    memset(dense2.pre_trace, 0, sizeof(dense2.pre_trace));
    memset(dense2.post_trace, 0, sizeof(dense2.post_trace));
    memset(dense2.eligibility, 0, sizeof(dense2.eligibility));
}

#ifdef ESP32
#include <nvs_flash.h>
#include <nvs.h>

// ESP32 NVS persistence functions
int model_save_weights(const char* namespace_name) {
    nvs_handle_t nvs_handle;
    esp_err_t err;
    
    err = nvs_open(namespace_name, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) return -1;
    
    // Save layer 1 weights
    err = nvs_set_blob(nvs_handle, "layer1_w", dense1.weights, sizeof(dense1.weights));
    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }
    err = nvs_set_blob(nvs_handle, "layer1_b", dense1.bias, sizeof(dense1.bias));
    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }
    
    // Save layer 2 weights
    err = nvs_set_blob(nvs_handle, "layer2_w", dense2.weights, sizeof(dense2.weights));
    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }
    err = nvs_set_blob(nvs_handle, "layer2_b", dense2.bias, sizeof(dense2.bias));
    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }
    
    err = nvs_commit(nvs_handle);
    nvs_close(nvs_handle);
    return (err == ESP_OK) ? 0 : -1;
}

int model_load_weights(const char* namespace_name) {
    nvs_handle_t nvs_handle;
    esp_err_t err;
    size_t required_size;
    
    err = nvs_open(namespace_name, NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) return -1;
    
    // Load layer 1 weights
    required_size = sizeof(dense1.weights);
    err = nvs_get_blob(nvs_handle, "layer1_w", dense1.weights, &required_size);
    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }
    required_size = sizeof(dense1.bias);
    err = nvs_get_blob(nvs_handle, "layer1_b", dense1.bias, &required_size);
    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }
    
    // Load layer 2 weights
    required_size = sizeof(dense2.weights);
    err = nvs_get_blob(nvs_handle, "layer2_w", dense2.weights, &required_size);
    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }
    required_size = sizeof(dense2.bias);
    err = nvs_get_blob(nvs_handle, "layer2_b", dense2.bias, &required_size);
    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }
    
    nvs_close(nvs_handle);
    return 0;
}
#endif // ESP32
