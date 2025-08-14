#ifndef ARDUINO_MODEL_H
#define ARDUINO_MODEL_H

// Arduino compatibility layer for UbwonkoEdge AI
#include <Arduino.h>

// ESP32 specific optimizations
#ifdef ESP32
#define ARDUINO_ARCH_ESP32
// Use more memory for better performance
#undef MAX_SPIKE_HISTORY
#define MAX_SPIKE_HISTORY 20
#endif

// Learning rule selection - uncomment one:
// #define USE_HEBBIAN
// #define USE_STDP
#define USE_REWARD_HEBBIAN

#define LEARNING_RATE 0.010000f
#define STDP_TAU_PLUS 20.000000f
#define STDP_TAU_MINUS 20.000000f
#define STDP_A_PLUS 0.010000f
#define STDP_A_MINUS 0.012000f
#define MAX_SPIKE_HISTORY 10

typedef struct {
    int input_dim;
    int output_dim;
    float weights[32][32];
    float bias[32];
    float outputs[32];
    float pre_trace[32];
    float post_trace[32];
    float eligibility[32][32];
    unsigned long last_spike_time[32];
} DenseLayer;

extern float global_reward;
extern unsigned long current_time_ms;

// Core functions
void model_forward(float input[], float output[]);
void model_update(float input[], float reward);
void model_reset_traces(void);

// Utility functions
float activation_relu(float x);
float activation_tanh(float x);
float activation_sigmoid(float x);

// Learning algorithm functions
void hebbian_update(DenseLayer *layer, float input[], float output[], float lr);
void stdp_update(DenseLayer *layer, float input[], float output[], float dt_ms);
void reward_hebbian_update(DenseLayer *layer, float input[], float output[], float reward, float lr);

// ESP32 specific functions
#ifdef ESP32
void model_print_weights(void);
void model_get_stats(float *avg_weight1, float *avg_weight2, float *total_change);
#endif

// Additional utility functions
void model_set_reward(float reward);
float model_get_confidence(float output[], int size);
int model_get_prediction(float output[], int size);

// Layer declarations
extern DenseLayer dense1;
extern DenseLayer dense2;

#endif
