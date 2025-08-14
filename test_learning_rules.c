#include "model.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

// Test data for different scenarios
float eeg_patterns[4][4] = {
    {0.8f, 0.2f, 0.1f, 0.9f},  // Pattern 1: High alpha, low beta
    {0.1f, 0.9f, 0.8f, 0.2f},  // Pattern 2: Low alpha, high beta
    {0.5f, 0.5f, 0.3f, 0.7f},  // Pattern 3: Mixed signals
    {0.2f, 0.3f, 0.9f, 0.1f}   // Pattern 4: High gamma
};

float expected_outputs[4][2] = {
    {1.0f, 0.0f},  // Pattern 1 -> Action A
    {0.0f, 1.0f},  // Pattern 2 -> Action B
    {0.5f, 0.5f},  // Pattern 3 -> Mixed
    {0.2f, 0.8f}   // Pattern 4 -> Mostly B
};

void print_weights(DenseLayer *layer, const char* layer_name) {
    printf("\n%s Weights:\n", layer_name);
    for (int i = 0; i < layer->input_dim; i++) {
        for (int j = 0; j < layer->output_dim; j++) {
            printf("%8.4f ", layer->weights[i][j]);
        }
        printf("\n");
    }
}

void print_output(float output[], int size, const char* label) {
    printf("%s: [", label);
    for (int i = 0; i < size; i++) {
        printf("%.4f", output[i]);
        if (i < size - 1) printf(", ");
    }
    printf("]\n");
}

float calculate_reward(float output[], float expected[], int size) {
    float error = 0.0f;
    for (int i = 0; i < size; i++) {
        float diff = output[i] - expected[i];
        error += diff * diff;
    }
    // Convert error to reward (higher reward for lower error)
    return expf(-error * 2.0f);
}

void test_hebbian_learning() {
    printf("\n=== TESTING HEBBIAN LEARNING ===\n");
    
    // Reset traces
    model_reset_traces();
    
    printf("Initial weights:\n");
    print_weights(&dense1, "Layer 1");
    
    // Train for several epochs
    for (int epoch = 0; epoch < 10; epoch++) {
        printf("\nEpoch %d:\n", epoch + 1);
        
        for (int pattern = 0; pattern < 4; pattern++) {
            float output[2];
            
            // Forward pass
            model_forward(eeg_patterns[pattern], output);
            
            // Hebbian learning (no reward needed)
            model_update(eeg_patterns[pattern], 0.0f);
            
            printf("Pattern %d -> ", pattern + 1);
            print_output(output, 2, "Output");
        }
    }
    
    printf("\nFinal weights after Hebbian learning:\n");
    print_weights(&dense1, "Layer 1");
}

void test_stdp_learning() {
    printf("\n=== TESTING STDP LEARNING ===\n");
    
    // Reset traces
    model_reset_traces();
    current_time_ms = 0;
    
    printf("Initial weights:\n");
    print_weights(&dense1, "Layer 1");
    
    // Simulate spike-timing dependent learning
    for (int trial = 0; trial < 20; trial++) {
        current_time_ms += 50; // 50ms intervals
        
        // Create spike patterns (threshold inputs)
        float spike_input[4];
        for (int i = 0; i < 4; i++) {
            spike_input[i] = (eeg_patterns[trial % 4][i] > 0.5f) ? 1.0f : 0.0f;
        }
        
        float output[2];
        model_forward(spike_input, output);
        
        // STDP learning
        model_update(spike_input, 0.0f);
        
        if (trial % 5 == 0) {
            printf("Trial %d (t=%lums): ", trial + 1, current_time_ms);
            print_output(output, 2, "Spike Output");
        }
    }
    
    printf("\nFinal weights after STDP learning:\n");
    print_weights(&dense1, "Layer 1");
}

void test_reward_hebbian_learning() {
    printf("\n=== TESTING REWARD-MODULATED HEBBIAN LEARNING ===\n");
    
    // Reset traces
    model_reset_traces();
    
    printf("Initial weights:\n");
    print_weights(&dense1, "Layer 1");
    
    // Train with reward feedback
    for (int epoch = 0; epoch < 15; epoch++) {
        printf("\nEpoch %d:\n", epoch + 1);
        float total_reward = 0.0f;
        
        for (int pattern = 0; pattern < 4; pattern++) {
            float output[2];
            
            // Forward pass
            model_forward(eeg_patterns[pattern], output);
            
            // Calculate reward based on desired output
            float reward = calculate_reward(output, expected_outputs[pattern], 2);
            total_reward += reward;
            
            // Reward-modulated learning
            model_update(eeg_patterns[pattern], reward);
            
            printf("Pattern %d -> ", pattern + 1);
            print_output(output, 2, "Output");
            printf("  Reward: %.4f\n", reward);
        }
        
        printf("Average reward: %.4f\n", total_reward / 4.0f);
    }
    
    printf("\nFinal weights after reward-modulated learning:\n");
    print_weights(&dense1, "Layer 1");
}

void test_bci_simulation() {
    printf("\n=== BCI EEG SIMULATION ===\n");
    
    // Simulate real-time BCI processing
    printf("Simulating real-time EEG processing...\n");
    
    for (int sample = 0; sample < 10; sample++) {
        current_time_ms += 100; // 100ms samples
        
        // Simulate noisy EEG input
        float noisy_input[4];
        int base_pattern = sample % 4;
        
        for (int i = 0; i < 4; i++) {
            float noise = ((float)rand() / RAND_MAX - 0.5f) * 0.2f;
            noisy_input[i] = eeg_patterns[base_pattern][i] + noise;
            if (noisy_input[i] < 0.0f) noisy_input[i] = 0.0f;
            if (noisy_input[i] > 1.0f) noisy_input[i] = 1.0f;
        }
        
        float output[2];
        model_forward(noisy_input, output);
        
        // Determine action
        const char* action = (output[0] > output[1]) ? "LED_ON" : "MOTOR_MOVE";
        
        printf("Sample %d: EEG[%.2f,%.2f,%.2f,%.2f] -> %s (conf: %.3f)\n", 
               sample + 1, noisy_input[0], noisy_input[1], noisy_input[2], noisy_input[3],
               action, fmaxf(output[0], output[1]));
        
        // Simulate user feedback (reward)
        float feedback_reward = (rand() % 100 < 70) ? 1.0f : -0.5f; // 70% positive feedback
        model_update(noisy_input, feedback_reward);
    }
}

int main() {
    printf("UbwonkoEdge AI - Learning Rules Test Suite\n");
    printf("==========================================\n");
    
    srand(time(NULL));
    
    // Test each learning rule
    // Note: To switch learning rules, modify the #define in model.h and recompile
    
    printf("Current learning rule: ");
    #ifdef USE_HEBBIAN
        printf("HEBBIAN\n");
        test_hebbian_learning();
    #elif defined(USE_STDP)
        printf("STDP\n");
        test_stdp_learning();
    #elif defined(USE_REWARD_HEBBIAN)
        printf("REWARD_HEBBIAN\n");
        test_reward_hebbian_learning();
    #else
        printf("NONE (using default Hebbian)\n");
        test_hebbian_learning();
    #endif
    
    // Run BCI simulation regardless of learning rule
    test_bci_simulation();
    
    printf("\n=== TEST COMPLETE ===\n");
    printf("To test other learning rules:\n");
    printf("1. Edit model.h and uncomment desired #define USE_* line\n");
    printf("2. Recompile and run again\n");
    
    return 0;
}
