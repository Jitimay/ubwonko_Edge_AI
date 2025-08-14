#ifndef MODEL_H
#define MODEL_H

// Learning rule selection - uncomment one:
// #define USE_HEBBIAN
// #define USE_STDP
// #define USE_REWARD_HEBBIAN

#ifndef USE_STDP
#ifndef USE_REWARD_HEBBIAN
#define USE_HEBBIAN
#endif
#endif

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
    float pre_trace[32];     // For STDP pre-synaptic traces
    float post_trace[32];    // For STDP post-synaptic traces
    float eligibility[32][32]; // For reward-modulated learning
    unsigned long last_spike_time[32]; // Spike timing
} DenseLayer;

extern float global_reward;
extern unsigned long current_time_ms;

void dense_forward(DenseLayer *layer, float input[]);
void hebbian_update(DenseLayer *layer, float input[], float output[], float lr);
void stdp_update(DenseLayer *layer, float input[], float output[], float dt_ms);
void reward_hebbian_update(DenseLayer *layer, float input[], float output[], float reward, float lr);
void update_traces(DenseLayer *layer, float input[], float output[]);
void apply_reward_modulation(DenseLayer *layer, float reward);

void model_forward(float input[], float output[]);
void model_update(float input[], float reward);
void model_set_reward(float reward);
void model_reset_traces(void);

float activation_relu(float x);
float activation_tanh(float x);
float activation_sigmoid(float x);

#ifdef ESP32
int model_save_weights(const char* namespace_name);
int model_load_weights(const char* namespace_name);
#endif

extern DenseLayer dense1;
extern DenseLayer dense2;

#endif
