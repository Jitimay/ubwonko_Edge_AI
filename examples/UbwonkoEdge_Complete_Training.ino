/*
 * UbwonkoEdge AI - Complete Training Example for Arduino IDE
 * 
 * This demonstrates BOTH phases of AI training:
 * 
 * PHASE 1: Initial Training (Done in Python, weights loaded here)
 * PHASE 2: Real-time Learning (Happens on Arduino continuously)
 * 
 * HARDWARE SETUP:
 * - Arduino Nano RP2040 Connect (or any Arduino)
 * - Pin A0: Light sensor (or potentiometer)
 * - Pin A1: Time sensor (or potentiometer) 
 * - Pin A2: Motion sensor (or button/potentiometer)
 * - Pin A3: User preference (or potentiometer)
 * - Pin 9: LED output (PWM for brightness)
 * - Pin 10: Auto mode LED
 * - Pin 2: Reward button (press when behavior is good)
 * - Pin 3: Punishment button (press when behavior is bad)
 * 
 * WHAT HAPPENS:
 * 1. Arduino starts with pre-trained weights (from Python training)
 * 2. Reads sensors continuously
 * 3. Makes decisions using neural network
 * 4. You give feedback with buttons
 * 5. Network updates weights in real-time
 * 6. Gets better at your specific preferences!
 */

#include "arduino_model.h"

// Pin definitions
#define LIGHT_SENSOR A0
#define TIME_SENSOR A1
#define MOTION_SENSOR A2
#define USER_PREF A3
#define LED_OUTPUT 9        // PWM pin for LED brightness
#define AUTO_MODE_LED 10    // Auto mode indicator
#define REWARD_BTN 2        // "Good behavior" button
#define PUNISH_BTN 3        // "Bad behavior" button

// Variables
float sensor_input[4];
float model_output[2];
unsigned long last_update = 0;
unsigned long last_print = 0;

// Learning statistics
int total_feedback = 0;
int positive_feedback = 0;
float learning_progress = 0.0f;

// Training history
struct TrainingExample {
    float inputs[4];
    float outputs[2];
    float reward;
    unsigned long timestamp;
} training_history[50];
int history_index = 0;

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000); // Wait for serial
    
    Serial.println("=" * 60);
    Serial.println("🧠 UbwonkoEdge AI - Complete Training Demo");
    Serial.println("=" * 60);
    
    // Setup pins
    pinMode(LED_OUTPUT, OUTPUT);
    pinMode(AUTO_MODE_LED, OUTPUT);
    pinMode(REWARD_BTN, INPUT_PULLUP);
    pinMode(PUNISH_BTN, INPUT_PULLUP);
    
    // Initialize model (starts with pre-trained weights)
    model_reset_traces();
    current_time_ms = millis();
    
    Serial.println("\n📚 TRAINING EXPLANATION:");
    Serial.println("This AI has TWO training phases:");
    Serial.println();
    Serial.println("🔬 PHASE 1: Initial Training (Already Done)");
    Serial.println("   - Trained in Python with 100 examples");
    Serial.println("   - Learned basic light sensor → LED control");
    Serial.println("   - Weights loaded into Arduino at startup");
    Serial.println();
    Serial.println("⚡ PHASE 2: Real-time Learning (Happening Now!)");
    Serial.println("   - Continuously adapts to YOUR preferences");
    Serial.println("   - Updates weights based on your feedback");
    Serial.println("   - Gets better over time with use");
    Serial.println();
    
    Serial.println("🎛️  CONTROLS:");
    Serial.println("   A0: Light level (0-100%)");
    Serial.println("   A1: Time of day (0-100%)");
    Serial.println("   A2: Motion detected (0-100%)");
    Serial.println("   A3: Your brightness preference (0-100%)");
    Serial.println("   Pin 9: LED brightness output");
    Serial.println("   Pin 10: Auto mode indicator");
    Serial.println("   Pin 2: REWARD button (good behavior)");
    Serial.println("   Pin 3: PUNISH button (bad behavior)");
    Serial.println();
    
    // Test the pre-trained model
    test_pretrained_model();
    
    Serial.println("🚀 Starting real-time learning...");
    Serial.println("Adjust sensors and give feedback to train the AI!");
    Serial.println();
}

void loop() {
    current_time_ms = millis();
    
    // Read all sensors
    read_sensors();
    
    // Get neural network decision (using current weights)
    model_forward(sensor_input, model_output);
    
    // Convert outputs to control signals
    float led_brightness = constrain(model_output[0], 0.0f, 1.0f);
    float auto_mode = model_output[1] > 0.5f ? 1.0f : 0.0f;
    
    // Control hardware
    analogWrite(LED_OUTPUT, (int)(led_brightness * 255));
    digitalWrite(AUTO_MODE_LED, auto_mode > 0.5f ? HIGH : LOW);
    
    // Check for feedback buttons
    handle_feedback_buttons();
    
    // Print status every 2 seconds
    if (millis() - last_print > 2000) {
        print_current_status(led_brightness, auto_mode);
        last_print = millis();
    }
    
    delay(100); // 10Hz update rate
}

void read_sensors() {
    // Read and normalize all sensor inputs (0-1 range)
    sensor_input[0] = analogRead(LIGHT_SENSOR) / 1023.0f;    // Light level
    sensor_input[1] = analogRead(TIME_SENSOR) / 1023.0f;     // Time of day
    sensor_input[2] = analogRead(MOTION_SENSOR) / 1023.0f;   // Motion detected
    sensor_input[3] = analogRead(USER_PREF) / 1023.0f;       // User preference
}

void handle_feedback_buttons() {
    static bool last_reward = HIGH, last_punish = HIGH;
    bool current_reward = digitalRead(REWARD_BTN);
    bool current_punish = digitalRead(PUNISH_BTN);
    
    // Reward button pressed
    if (last_reward == HIGH && current_reward == LOW) {
        total_feedback++;
        positive_feedback++;
        
        Serial.print("✅ REWARD! ");
        print_sensor_values();
        Serial.print(" → LED: ");
        Serial.print((int)(model_output[0] * 100));
        Serial.print("%, Auto: ");
        Serial.print(model_output[1] > 0.5f ? "ON" : "OFF");
        
        // THIS IS WHERE REAL-TIME LEARNING HAPPENS!
        model_update(sensor_input, 1.0f);  // Positive reward
        
        Serial.print(" | Learning progress: ");
        Serial.print((positive_feedback * 100) / total_feedback);
        Serial.println("%");
        
        // Store in training history
        store_training_example(1.0f);
        
        // Flash confirmation
        flash_leds(2);
    }
    
    // Punishment button pressed
    if (last_punish == HIGH && current_punish == LOW) {
        total_feedback++;
        
        Serial.print("❌ PUNISH! ");
        print_sensor_values();
        Serial.println(" - Network learning from mistake...");
        
        // THIS IS WHERE REAL-TIME LEARNING HAPPENS!
        model_update(sensor_input, -0.5f);  // Negative reward
        
        // Store in training history
        store_training_example(-0.5f);
        
        // Flash error pattern
        flash_leds(4);
    }
    
    last_reward = current_reward;
    last_punish = current_punish;
}

void test_pretrained_model() {
    Serial.println("🧪 Testing Pre-trained Model:");
    
    float test_cases[4][4] = {
        {0.1f, 0.2f, 1.0f, 0.5f},  // Dark, morning, motion, medium pref
        {0.9f, 0.8f, 0.0f, 0.3f},  // Bright, evening, no motion, low pref
        {0.5f, 0.5f, 1.0f, 0.8f},  // Medium, midday, motion, high pref
        {0.2f, 0.9f, 0.0f, 0.2f}   // Dark, night, no motion, low pref
    };
    
    const char* descriptions[] = {
        "Dark morning with motion",
        "Bright evening, no motion",
        "Medium light, motion detected",
        "Dark night, no motion"
    };
    
    for (int i = 0; i < 4; i++) {
        float output[2];
        model_forward(test_cases[i], output);
        
        Serial.print("   ");
        Serial.print(descriptions[i]);
        Serial.print(" → LED: ");
        Serial.print((int)(output[0] * 100));
        Serial.print("%, Auto: ");
        Serial.println(output[1] > 0.5f ? "ON" : "OFF");
    }
    Serial.println();
}

void print_current_status(float led_brightness, float auto_mode) {
    Serial.print("Sensors: ");
    print_sensor_values();
    Serial.print(" → LED: ");
    Serial.print((int)(led_brightness * 100));
    Serial.print("%, Auto: ");
    Serial.print(auto_mode > 0.5f ? "ON" : "OFF");
    
    if (total_feedback > 0) {
        Serial.print(" | Accuracy: ");
        Serial.print((positive_feedback * 100) / total_feedback);
        Serial.print("% (");
        Serial.print(positive_feedback);
        Serial.print("/");
        Serial.print(total_feedback);
        Serial.print(")");
    }
    Serial.println();
}

void print_sensor_values() {
    Serial.print("Light:");
    Serial.print((int)(sensor_input[0] * 100));
    Serial.print("% Time:");
    Serial.print((int)(sensor_input[1] * 100));
    Serial.print("% Motion:");
    Serial.print((int)(sensor_input[2] * 100));
    Serial.print("% Pref:");
    Serial.print((int)(sensor_input[3] * 100));
    Serial.print("%");
}

void store_training_example(float reward) {
    // Store this training example for analysis
    for (int i = 0; i < 4; i++) {
        training_history[history_index].inputs[i] = sensor_input[i];
    }
    for (int i = 0; i < 2; i++) {
        training_history[history_index].outputs[i] = model_output[i];
    }
    training_history[history_index].reward = reward;
    training_history[history_index].timestamp = millis();
    
    history_index = (history_index + 1) % 50;
}

void flash_leds(int count) {
    for (int i = 0; i < count; i++) {
        digitalWrite(AUTO_MODE_LED, HIGH);
        analogWrite(LED_OUTPUT, 255);
        delay(100);
        digitalWrite(AUTO_MODE_LED, LOW);
        analogWrite(LED_OUTPUT, 0);
        delay(100);
    }
}

/*
 * 🎓 HOW THE TRAINING WORKS:
 * 
 * PHASE 1 - Initial Training (Python):
 * =====================================
 * 1. Create training data (100 examples of sensor → LED patterns)
 * 2. Initialize random neural network weights
 * 3. For each example:
 *    - Feed sensors through network
 *    - Compare output to desired output
 *    - Calculate error
 *    - Update weights to reduce error (backpropagation)
 * 4. Repeat until network learns the basic patterns
 * 5. Save trained weights to JSON file
 * 6. Convert to Arduino C code
 * 
 * PHASE 2 - Real-time Learning (Arduino):
 * =======================================
 * 1. Load pre-trained weights at startup
 * 2. Continuously:
 *    - Read sensors
 *    - Run neural network forward pass
 *    - Control LEDs based on output
 *    - Wait for user feedback
 *    - If feedback received:
 *      * Calculate reward signal (+1.0 or -0.5)
 *      * Update weights using reward-modulated learning
 *      * Network gets better at YOUR specific preferences
 * 
 * KEY INSIGHT:
 * ============
 * The AI starts with "general knowledge" (Phase 1) but becomes
 * personalized through real-time feedback (Phase 2). It's like
 * hiring someone with basic training who then learns your specific
 * preferences on the job!
 * 
 * LEARNING ALGORITHM (Reward-Modulated Hebbian):
 * ==============================================
 * For each connection between neurons:
 * 1. Track how much input and output neurons fire together
 * 2. When reward is received, strengthen connections that were active
 * 3. When punishment is received, weaken those connections
 * 4. Over time, network learns which patterns lead to rewards
 * 
 * This is biologically inspired - similar to how animal brains learn!
 */
