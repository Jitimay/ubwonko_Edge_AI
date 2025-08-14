/*
 * UbwonkoEdge AI - ESP32 Example
 * 
 * This example demonstrates how to use the generated model on ESP32
 * for real-time BCI EEG processing or sensor-based learning.
 * 
 * Hardware connections:
 * - A0-A3: Analog inputs (EEG channels or sensors)
 * - GPIO2: LED output (action A)
 * - GPIO4: Motor/servo output (action B)
 * - GPIO5: Feedback button (reward signal)
 * 
 * To use:
 * 1. Copy model.h and model.c to your Arduino sketch folder
 * 2. Upload this sketch to ESP32
 * 3. Monitor serial output for learning progress
 */

#include "model.h"

// Pin definitions
#define LED_PIN 2
#define MOTOR_PIN 4
#define FEEDBACK_PIN 5
#define ANALOG_PINS 4

// Timing
unsigned long last_inference = 0;
unsigned long last_learning = 0;
const unsigned long INFERENCE_INTERVAL = 50;  // 20Hz inference
const unsigned long LEARNING_INTERVAL = 200;  // 5Hz learning updates

// Data buffers
float sensor_buffer[ANALOG_PINS];
float output_buffer[2];
float reward_history[10] = {0};
int reward_index = 0;

// Statistics
int inference_count = 0;
int learning_count = 0;
float average_reward = 0.0f;

void setup() {
  Serial.begin(115200);
  Serial.println("UbwonkoEdge AI - ESP32 Demo Starting...");
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(FEEDBACK_PIN, INPUT_PULLUP);
  
  // Initialize model
  model_reset_traces();
  current_time_ms = millis();
  
  Serial.println("Model initialized. Learning rule active:");
  #ifdef USE_HEBBIAN
    Serial.println("- Hebbian Learning");
  #elif defined(USE_STDP)
    Serial.println("- STDP Learning");
  #elif defined(USE_REWARD_HEBBIAN)
    Serial.println("- Reward-Modulated Hebbian Learning");
  #endif
  
  Serial.println("\nStarting real-time processing...");
  Serial.println("Time(ms)\tInput[0-3]\t\tOutput[0-1]\t\tAction\tReward\tAvgReward");
}

void loop() {
  current_time_ms = millis();
  
  // Read analog sensors (normalize to 0-1 range)
  for (int i = 0; i < ANALOG_PINS; i++) {
    int raw = analogRead(A0 + i);
    sensor_buffer[i] = raw / 4095.0f;  // ESP32 ADC is 12-bit
    
    // Add some noise filtering
    static float prev_values[ANALOG_PINS] = {0};
    sensor_buffer[i] = 0.8f * prev_values[i] + 0.2f * sensor_buffer[i];
    prev_values[i] = sensor_buffer[i];
  }
  
  // Perform inference at regular intervals
  if (current_time_ms - last_inference >= INFERENCE_INTERVAL) {
    last_inference = current_time_ms;
    
    // Forward pass
    model_forward(sensor_buffer, output_buffer);
    inference_count++;
    
    // Determine action based on outputs
    bool action_a = output_buffer[0] > output_buffer[1];
    bool action_b = !action_a;
    
    // Control hardware
    digitalWrite(LED_PIN, action_a ? HIGH : LOW);
    analogWrite(MOTOR_PIN, action_b ? (int)(output_buffer[1] * 255) : 0);
    
    // Print status every 20 inferences (1 second at 20Hz)
    if (inference_count % 20 == 0) {
      Serial.printf("%lu\t", current_time_ms);
      Serial.printf("%.3f,%.3f,%.3f,%.3f\t", 
                   sensor_buffer[0], sensor_buffer[1], 
                   sensor_buffer[2], sensor_buffer[3]);
      Serial.printf("%.3f,%.3f\t\t", output_buffer[0], output_buffer[1]);
      Serial.printf("%s\t", action_a ? "LED" : "MOTOR");
      Serial.printf("%.3f\t%.3f\n", 
                   reward_history[reward_index], average_reward);
    }
  }
  
  // Perform learning updates at regular intervals
  if (current_time_ms - last_learning >= LEARNING_INTERVAL) {
    last_learning = current_time_ms;
    
    // Read feedback button (reward signal)
    float reward = 0.0f;
    static bool last_button_state = true;
    bool button_pressed = !digitalRead(FEEDBACK_PIN);  // Active low
    
    if (button_pressed && last_button_state) {
      reward = 1.0f;  // Positive reward for button press
    } else if (!button_pressed && !last_button_state) {
      reward = -0.1f; // Small negative reward for no feedback
    }
    last_button_state = button_pressed;
    
    // Automatic reward based on output consistency (for demo purposes)
    static float last_output_diff = 0.0f;
    float output_diff = fabs(output_buffer[0] - output_buffer[1]);
    if (output_diff > 0.3f) {  // Reward confident decisions
      reward += 0.2f;
    }
    last_output_diff = output_diff;
    
    // Update reward history
    reward_history[reward_index] = reward;
    reward_index = (reward_index + 1) % 10;
    
    // Calculate average reward
    float sum = 0.0f;
    for (int i = 0; i < 10; i++) {
      sum += reward_history[i];
    }
    average_reward = sum / 10.0f;
    
    // Perform learning update
    model_update(sensor_buffer, reward);
    learning_count++;
    
    // Print learning statistics every 25 updates (5 seconds at 5Hz)
    if (learning_count % 25 == 0) {
      Serial.printf("\n--- Learning Stats (Update #%d) ---\n", learning_count);
      Serial.printf("Average Reward: %.4f\n", average_reward);
      Serial.printf("Inference Rate: %.1f Hz\n", inference_count / (current_time_ms / 1000.0f));
      Serial.printf("Learning Rate: %.1f Hz\n", learning_count / (current_time_ms / 1000.0f));
      
      // Print current weights (first layer only, for brevity)
      Serial.println("Layer 1 Weights (sample):");
      extern DenseLayer dense1;
      for (int i = 0; i < min(2, dense1.input_dim); i++) {
        Serial.printf("  Row %d: ", i);
        for (int j = 0; j < min(3, dense1.output_dim); j++) {
          Serial.printf("%.4f ", dense1.weights[i][j]);
        }
        Serial.println();
      }
      Serial.println();
    }
  }
  
  // Small delay to prevent watchdog issues
  delay(1);
}

// Helper function for ESP32 compatibility
int min(int a, int b) {
  return (a < b) ? a : b;
}

/*
 * Usage Instructions:
 * 
 * 1. BCI Mode:
 *    - Connect EEG amplifier outputs to A0-A3
 *    - LED indicates detected pattern A (e.g., motor imagery)
 *    - Motor/servo indicates pattern B (e.g., rest state)
 *    - Press feedback button when classification is correct
 * 
 * 2. Sensor Mode:
 *    - Connect various sensors to A0-A3 (light, temperature, etc.)
 *    - System learns to associate sensor patterns with actions
 *    - Reward signal trains the system for desired behaviors
 * 
 * 3. Monitoring:
 *    - Open Serial Monitor at 115200 baud
 *    - Watch real-time inference and learning progress
 *    - Observe weight changes as system adapts
 * 
 * 4. Customization:
 *    - Modify INFERENCE_INTERVAL and LEARNING_INTERVAL for different rates
 *    - Adjust reward logic for your specific application
 *    - Add more sophisticated sensor preprocessing
 */
