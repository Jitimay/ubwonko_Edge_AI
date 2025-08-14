import json

def generate_c_code(model):
    layers = model["layers"]
    learning_rule = model.get("learning_rule", "hebbian")
    lr = model.get("learning_rate", 0.01)
    stdp_tau_plus = model.get("stdp_tau_plus", 20.0)
    stdp_tau_minus = model.get("stdp_tau_minus", 20.0)
    stdp_a_plus = model.get("stdp_a_plus", 0.01)
    stdp_a_minus = model.get("stdp_a_minus", 0.012)

    header = "#ifndef MODEL_H\n#define MODEL_H\n\n"
    
    # Learning rule selection via compile-time defines
    header += "// Learning rule selection - uncomment one:\n"
    header += "// #define USE_HEBBIAN\n"
    header += "// #define USE_STDP\n"
    header += "// #define USE_REWARD_HEBBIAN\n\n"
    
    # Set default based on JSON
    if learning_rule == "hebbian":
        header += "#ifndef USE_STDP\n#ifndef USE_REWARD_HEBBIAN\n#define USE_HEBBIAN\n#endif\n#endif\n\n"
    elif learning_rule == "stdp":
        header += "#ifndef USE_HEBBIAN\n#ifndef USE_REWARD_HEBBIAN\n#define USE_STDP\n#endif\n#endif\n\n"
    elif learning_rule == "reward_hebbian":
        header += "#ifndef USE_HEBBIAN\n#ifndef USE_STDP\n#define USE_REWARD_HEBBIAN\n#endif\n#endif\n\n"
    
    # Learning parameters
    header += "#define LEARNING_RATE %.6ff\n" % lr
    header += "#define STDP_TAU_PLUS %.6ff\n" % stdp_tau_plus
    header += "#define STDP_TAU_MINUS %.6ff\n" % stdp_tau_minus
    header += "#define STDP_A_PLUS %.6ff\n" % stdp_a_plus
    header += "#define STDP_A_MINUS %.6ff\n" % stdp_a_minus
    header += "#define MAX_SPIKE_HISTORY 10\n\n"

    # Enhanced struct with spike timing and reward tracking
    header += "typedef struct {\n"
    header += "    int input_dim;\n"
    header += "    int output_dim;\n"
    header += "    float weights[32][32];\n"
    header += "    float bias[32];\n"
    header += "    float outputs[32];\n"
    header += "    float pre_trace[32];     // For STDP pre-synaptic traces\n"
    header += "    float post_trace[32];    // For STDP post-synaptic traces\n"
    header += "    float eligibility[32][32]; // For reward-modulated learning\n"
    header += "    unsigned long last_spike_time[32]; // Spike timing\n"
    header += "} DenseLayer;\n\n"

    # Global reward signal for reward-modulated learning
    header += "extern float global_reward;\n"
    header += "extern unsigned long current_time_ms;\n\n"

    # Forward declarations for all learning rules
    header += "void dense_forward(DenseLayer *layer, float input[]);\n"
    header += "void hebbian_update(DenseLayer *layer, float input[], float output[], float lr);\n"
    header += "void stdp_update(DenseLayer *layer, float input[], float output[], float dt_ms);\n"
    header += "void reward_hebbian_update(DenseLayer *layer, float input[], float output[], float reward, float lr);\n"
    header += "void update_traces(DenseLayer *layer, float input[], float output[]);\n"
    header += "void apply_reward_modulation(DenseLayer *layer, float reward);\n\n"

    # Model API
    header += "void model_forward(float input[], float output[]);\n"
    header += "void model_update(float input[], float reward);\n"
    header += "void model_set_reward(float reward);\n"
    header += "void model_reset_traces(void);\n\n"

    # Utility functions
    header += "float activation_relu(float x);\n"
    header += "float activation_tanh(float x);\n"
    header += "float activation_sigmoid(float x);\n\n"

    # ESP32 persistence functions (conditional)
    header += "#ifdef ESP32\n"
    header += "int model_save_weights(const char* namespace_name);\n"
    header += "int model_load_weights(const char* namespace_name);\n"
    header += "#endif\n\n"

    # Declare layers
    for i, layer in enumerate(layers):
        header += f"extern DenseLayer dense{i+1};\n"

    header += "\n#endif\n"
    return header

def generate_c_source(model):
    layers = model["layers"]
    learning_rule = model.get("learning_rule", "hebbian")
    lr = model.get("learning_rate", 0.01)

    src = '#include "model.h"\n#include <math.h>\n#include <string.h>\n\n'
    
    # Global variables
    src += "float global_reward = 0.0f;\n"
    src += "unsigned long current_time_ms = 0;\n\n"

    # Initialize layers with enhanced structure
    for i, layer in enumerate(layers):
        input_dim = layer["input_dim"]
        output_dim = layer["output_dim"]
        weights = layer["weights"]
        bias = layer["bias"]

        src += f"DenseLayer dense{i+1} = {{\n"
        src += f"    .input_dim = {input_dim},\n"
        src += f"    .output_dim = {output_dim},\n"
        src += "    .weights = {\n"
        for row in weights:
            src += "        {" + ", ".join([f"{w}f" for w in row]) + "},\n"
        src += "    },\n"
        src += "    .bias = {" + ", ".join([f"{b}f" for b in bias]) + "},\n"
        src += "    .pre_trace = {0},\n"
        src += "    .post_trace = {0},\n"
        src += "    .eligibility = {{0}},\n"
        src += "    .last_spike_time = {0}\n"
        src += "};\n\n"

    # Activation functions
    src += "float activation_relu(float x) {\n"
    src += "    return fmaxf(0.0f, x);\n"
    src += "}\n\n"
    
    src += "float activation_tanh(float x) {\n"
    src += "    return tanhf(x);\n"
    src += "}\n\n"
    
    src += "float activation_sigmoid(float x) {\n"
    src += "    return 1.0f / (1.0f + expf(-x));\n"
    src += "}\n\n"

    # Dense forward with configurable activation
    src += "void dense_forward(DenseLayer *layer, float input[]) {\n"
    src += "    for (int j = 0; j < layer->output_dim; j++) {\n"
    src += "        float sum = layer->bias[j];\n"
    src += "        for (int i = 0; i < layer->input_dim; i++) {\n"
    src += "            sum += input[i] * layer->weights[i][j];\n"
    src += "        }\n"
    
    # Generate activation based on layer configuration
    for i, layer in enumerate(layers):
        activation = layer.get("activation", "relu")
        src += f"        // Layer {i+1} activation: {activation}\n"
        if i == 0:
            src += "        if (layer == &dense1) {\n"
        else:
            src += f"        }} else if (layer == &dense{i+1}) {{\n"
        
        if activation == "relu":
            src += "            layer->outputs[j] = activation_relu(sum);\n"
        elif activation == "tanh":
            src += "            layer->outputs[j] = activation_tanh(sum);\n"
        elif activation == "sigmoid":
            src += "            layer->outputs[j] = activation_sigmoid(sum);\n"
        else:
            src += "            layer->outputs[j] = activation_relu(sum);  // Default to ReLU\n"
    
    src += "        } else {\n"
    src += "            layer->outputs[j] = activation_relu(sum);  // Default fallback\n"
    src += "        }\n"
    src += "    }\n"
    src += "}\n\n"

    # Hebbian learning implementation
    src += "void hebbian_update(DenseLayer *layer, float input[], float output[], float lr) {\n"
    src += "    for (int i = 0; i < layer->input_dim; i++) {\n"
    src += "        for (int j = 0; j < layer->output_dim; j++) {\n"
    src += "            // Classic Hebbian: Δw = η * pre * post\n"
    src += "            layer->weights[i][j] += lr * input[i] * output[j];\n"
    src += "            \n"
    src += "            // Optional weight decay to prevent runaway growth\n"
    src += "            layer->weights[i][j] *= 0.9999f;\n"
    src += "        }\n"
    src += "    }\n"
    src += "}\n\n"

    # STDP learning implementation
    src += "void stdp_update(DenseLayer *layer, float input[], float output[], float dt_ms) {\n"
    src += "    // Update pre-synaptic traces\n"
    src += "    for (int i = 0; i < layer->input_dim; i++) {\n"
    src += "        layer->pre_trace[i] *= expf(-dt_ms / STDP_TAU_PLUS);\n"
    src += "        if (input[i] > 0.5f) {  // Spike threshold\n"
    src += "            layer->pre_trace[i] += 1.0f;\n"
    src += "            layer->last_spike_time[i] = current_time_ms;\n"
    src += "        }\n"
    src += "    }\n"
    src += "    \n"
    src += "    // Update post-synaptic traces and apply STDP\n"
    src += "    for (int j = 0; j < layer->output_dim; j++) {\n"
    src += "        layer->post_trace[j] *= expf(-dt_ms / STDP_TAU_MINUS);\n"
    src += "        if (output[j] > 0.5f) {  // Spike threshold\n"
    src += "            layer->post_trace[j] += 1.0f;\n"
    src += "            \n"
    src += "            // LTP: strengthen weights from recently active pre-synaptic neurons\n"
    src += "            for (int i = 0; i < layer->input_dim; i++) {\n"
    src += "                layer->weights[i][j] += STDP_A_PLUS * layer->pre_trace[i];\n"
    src += "            }\n"
    src += "        }\n"
    src += "        \n"
    src += "        // LTD: weaken weights to recently active post-synaptic neurons\n"
    src += "        for (int i = 0; i < layer->input_dim; i++) {\n"
    src += "            if (input[i] > 0.5f) {\n"
    src += "                layer->weights[i][j] -= STDP_A_MINUS * layer->post_trace[j];\n"
    src += "            }\n"
    src += "        }\n"
    src += "    }\n"
    src += "}\n\n"

    # Reward-modulated Hebbian learning
    src += "void reward_hebbian_update(DenseLayer *layer, float input[], float output[], float reward, float lr) {\n"
    src += "    // Update eligibility traces\n"
    src += "    for (int i = 0; i < layer->input_dim; i++) {\n"
    src += "        for (int j = 0; j < layer->output_dim; j++) {\n"
    src += "            // Decay existing eligibility\n"
    src += "            layer->eligibility[i][j] *= 0.95f;\n"
    src += "            \n"
    src += "            // Add current pre-post correlation\n"
    src += "            layer->eligibility[i][j] += input[i] * output[j];\n"
    src += "            \n"
    src += "            // Apply reward modulation: Δw = η * reward * eligibility\n"
    src += "            layer->weights[i][j] += lr * reward * layer->eligibility[i][j];\n"
    src += "        }\n"
    src += "    }\n"
    src += "}\n\n"

    # Trace update utility
    src += "void update_traces(DenseLayer *layer, float input[], float output[]) {\n"
    src += "    // Update eligibility traces for reward-modulated learning\n"
    src += "    for (int i = 0; i < layer->input_dim; i++) {\n"
    src += "        for (int j = 0; j < layer->output_dim; j++) {\n"
    src += "            layer->eligibility[i][j] = layer->eligibility[i][j] * 0.9f + input[i] * output[j];\n"
    src += "        }\n"
    src += "    }\n"
    src += "}\n\n"

    # Apply reward modulation
    src += "void apply_reward_modulation(DenseLayer *layer, float reward) {\n"
    src += "    for (int i = 0; i < layer->input_dim; i++) {\n"
    src += "        for (int j = 0; j < layer->output_dim; j++) {\n"
    src += "            layer->weights[i][j] += LEARNING_RATE * reward * layer->eligibility[i][j];\n"
    src += "        }\n"
    src += "    }\n"
    src += "}\n\n"

    # Model forward pass
    src += "void model_forward(float input[], float output[]) {\n"
    src += "    float temp_buffers[%d][32];\n" % len(layers)
    src += "    float *cur_input = input;\n"
    src += "    \n"

    for i, layer in enumerate(layers):
        src += f"    dense_forward(&dense{i+1}, cur_input);\n"
        if i < len(layers) - 1:
            src += f"    memcpy(temp_buffers[{i}], dense{i+1}.outputs, dense{i+1}.output_dim * sizeof(float));\n"
            src += f"    cur_input = temp_buffers[{i}];\n"

    src += f"    memcpy(output, dense{len(layers)}.outputs, dense{len(layers)}.output_dim * sizeof(float));\n"
    src += "}\n\n"

    # Unified model update with compile-time learning rule selection
    src += "void model_update(float input[], float reward) {\n"
    src += "    static float last_input[32];\n"
    src += "    static float last_output[32];\n"
    src += "    static unsigned long last_update_time = 0;\n"
    src += "    \n"
    src += "    // Store current input and get output\n"
    src += "    memcpy(last_input, input, sizeof(float) * 32);\n"
    src += "    model_forward(input, last_output);\n"
    src += "    \n"
    src += "    unsigned long dt = current_time_ms - last_update_time;\n"
    src += "    last_update_time = current_time_ms;\n"
    src += "    \n"
    src += "    float *layer_input = last_input;\n"
    src += "    \n"

    for i, layer in enumerate(layers):
        src += f"    // Update layer {i+1}\n"
        src += "#ifdef USE_HEBBIAN\n"
        src += f"    hebbian_update(&dense{i+1}, layer_input, dense{i+1}.outputs, LEARNING_RATE);\n"
        src += f"    (void)reward; (void)dt; // Suppress unused parameter warnings\n"
        src += "#elif defined(USE_STDP)\n"
        src += f"    stdp_update(&dense{i+1}, layer_input, dense{i+1}.outputs, (float)dt);\n"
        src += f"    (void)reward; // Suppress unused parameter warning\n"
        src += "#elif defined(USE_REWARD_HEBBIAN)\n"
        src += f"    reward_hebbian_update(&dense{i+1}, layer_input, dense{i+1}.outputs, reward, LEARNING_RATE);\n"
        src += f"    (void)dt; // Suppress unused parameter warning\n"
        src += "#endif\n"
        
        if i < len(layers) - 1:
            src += f"    layer_input = dense{i+1}.outputs;\n"
        src += "    \n"

    src += "}\n\n"

    # Utility functions
    src += "void model_set_reward(float reward) {\n"
    src += "    global_reward = reward;\n"
    src += "}\n\n"

    src += "void model_reset_traces(void) {\n"
    for i, layer in enumerate(layers):
        src += f"    memset(dense{i+1}.pre_trace, 0, sizeof(dense{i+1}.pre_trace));\n"
        src += f"    memset(dense{i+1}.post_trace, 0, sizeof(dense{i+1}.post_trace));\n"
        src += f"    memset(dense{i+1}.eligibility, 0, sizeof(dense{i+1}.eligibility));\n"
    src += "}\n\n"

    # Add ESP32 persistence functions (conditional compilation)
    src += "#ifdef ESP32\n"
    src += "#include <nvs_flash.h>\n"
    src += "#include <nvs.h>\n\n"
    
    src += "// ESP32 NVS persistence functions\n"
    src += "int model_save_weights(const char* namespace_name) {\n"
    src += "    nvs_handle_t nvs_handle;\n"
    src += "    esp_err_t err;\n"
    src += "    \n"
    src += "    err = nvs_open(namespace_name, NVS_READWRITE, &nvs_handle);\n"
    src += "    if (err != ESP_OK) return -1;\n"
    src += "    \n"
    
    for i, layer in enumerate(layers):
        src += f"    // Save layer {i+1} weights\n"
        src += f"    err = nvs_set_blob(nvs_handle, \"layer{i+1}_w\", dense{i+1}.weights, sizeof(dense{i+1}.weights));\n"
        src += "    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }\n"
        src += f"    err = nvs_set_blob(nvs_handle, \"layer{i+1}_b\", dense{i+1}.bias, sizeof(dense{i+1}.bias));\n"
        src += "    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }\n"
        src += "    \n"
    
    src += "    err = nvs_commit(nvs_handle);\n"
    src += "    nvs_close(nvs_handle);\n"
    src += "    return (err == ESP_OK) ? 0 : -1;\n"
    src += "}\n\n"
    
    src += "int model_load_weights(const char* namespace_name) {\n"
    src += "    nvs_handle_t nvs_handle;\n"
    src += "    esp_err_t err;\n"
    src += "    size_t required_size;\n"
    src += "    \n"
    src += "    err = nvs_open(namespace_name, NVS_READONLY, &nvs_handle);\n"
    src += "    if (err != ESP_OK) return -1;\n"
    src += "    \n"
    
    for i, layer in enumerate(layers):
        src += f"    // Load layer {i+1} weights\n"
        src += f"    required_size = sizeof(dense{i+1}.weights);\n"
        src += f"    err = nvs_get_blob(nvs_handle, \"layer{i+1}_w\", dense{i+1}.weights, &required_size);\n"
        src += "    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }\n"
        src += f"    required_size = sizeof(dense{i+1}.bias);\n"
        src += f"    err = nvs_get_blob(nvs_handle, \"layer{i+1}_b\", dense{i+1}.bias, &required_size);\n"
        src += "    if (err != ESP_OK) { nvs_close(nvs_handle); return -1; }\n"
        src += "    \n"
    
    src += "    nvs_close(nvs_handle);\n"
    src += "    return 0;\n"
    src += "}\n"
    src += "#endif // ESP32\n"

    return src

def generate_example_models():
    """Generate example model configurations for different applications"""
    
    # BCI EEG Model (4 EEG channels -> 2 actions)
    bci_model = {
        "layers": [
            {
                "type": "dense",
                "input_dim": 4,
                "output_dim": 8,
                "activation": "relu",
                "weights": [[0.1 * (i+j) for j in range(8)] for i in range(4)],
                "bias": [0.01 * (i+1) for i in range(8)]
            },
            {
                "type": "dense", 
                "input_dim": 8,
                "output_dim": 2,
                "activation": "tanh",
                "weights": [[0.2 * (i+j) for j in range(2)] for i in range(8)],
                "bias": [0.0, 0.0]
            }
        ],
        "learning_rule": "reward_hebbian",
        "learning_rate": 0.005,
        "description": "BCI EEG processing: 4 channels (alpha,beta,gamma,theta) -> 2 actions (LED/motor)"
    }
    
    # Ikimashini Vending Model (sensors -> vending logic)
    vending_model = {
        "layers": [
            {
                "type": "dense",
                "input_dim": 6,
                "output_dim": 12,
                "activation": "relu", 
                "weights": [[0.05 * (i+j+1) for j in range(12)] for i in range(6)],
                "bias": [0.01 * (i+1) for i in range(12)]
            },
            {
                "type": "dense",
                "input_dim": 12,
                "output_dim": 4,
                "activation": "sigmoid",
                "weights": [[0.1 * (i+j+1) for j in range(4)] for i in range(12)],
                "bias": [0.0, 0.0, 0.0, 0.0]
            }
        ],
        "learning_rule": "hebbian",
        "learning_rate": 0.01,
        "description": "Ikimashini 2.0: 6 sensors (buttons,coins,time,history) -> 4 vending outputs"
    }
    
    # Simple test model
    test_model = {
        "layers": [
            {
                "type": "dense",
                "input_dim": 2,
                "output_dim": 4,
                "activation": "relu",
                "weights": [[0.5, -0.3, 0.2, 0.1], [-0.2, 0.4, -0.1, 0.3]],
                "bias": [0.1, -0.1, 0.05, -0.05]
            },
            {
                "type": "dense",
                "input_dim": 4,
                "output_dim": 1,
                "activation": "sigmoid",
                "weights": [[0.6], [-0.4], [0.3], [-0.2]],
                "bias": [0.0]
            }
        ],
        "learning_rule": "stdp",
        "learning_rate": 0.02,
        "stdp_tau_plus": 15.0,
        "stdp_tau_minus": 25.0,
        "stdp_a_plus": 0.01,
        "stdp_a_minus": 0.012,
        "description": "Simple test model for STDP learning validation"
    }
    
    return {
        "bci_eeg": bci_model,
        "ikimashini_vending": vending_model,
        "test_stdp": test_model
    }

def main():
    import sys
    
    if len(sys.argv) > 1:
        if sys.argv[1] == "--generate-examples":
            examples = generate_example_models()
            for name, model in examples.items():
                filename = f"model_{name}.json"
                with open(filename, "w") as f:
                    json.dump(model, f, indent=2)
                print(f"Generated {filename}")
            return
        elif sys.argv[1] == "--model":
            model_file = sys.argv[2] if len(sys.argv) > 2 else "model.json"
        else:
            model_file = sys.argv[1]
    else:
        model_file = "model.json"

    try:
        with open(model_file, "r") as f:
            model = json.load(f)
    except FileNotFoundError:
        print(f"Error: {model_file} not found. Use --generate-examples to create example models.")
        return
    except json.JSONDecodeError as e:
        print(f"Error parsing {model_file}: {e}")
        return

    with open("model.h", "w") as f:
        f.write(generate_c_code(model))

    with open("model.c", "w") as f:
        f.write(generate_c_source(model))

    print(f"Generated model.c and model.h from {model_file}")
    if "description" in model:
        print(f"Model: {model['description']}")
    print(f"Learning rule: {model.get('learning_rule', 'hebbian')}")

if __name__ == "__main__":
    main()

