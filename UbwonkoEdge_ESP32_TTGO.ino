/*
 * UbwonkoEdge AI - ESP32 TTGO T-Call Version
 * 
 * HARDWARE: LilyGO TTGO T-Call ESP32 SIM800L
 * 
 * CONNECTIONS:
 * - A0 (GPIO36) → Potentiometer 1 (Light sensor simulation)
 * - A3 (GPIO39) → Potentiometer 2 (Temperature simulation)
 * - A6 (GPIO34) → Potentiometer 3 (Motion simulation)
 * - A7 (GPIO35) → Potentiometer 4 (User preference)
 * - GPIO2 → Built-in LED (Action A) - already on board
 * - GPIO4 → External LED (Action B)
 * - GPIO0 → BOOT button (GOOD feedback) - already on board
 * - GPIO14 → External button (BAD feedback)
 * 
 * FEATURES:
 * - Uses ESP32's built-in LED and BOOT button
 * - Higher performance with 240MHz CPU
 * - More memory for complex learning
 * - Serial output at 115200 baud
 */

#include "arduino_model.h"

// Pin definitions for ESP32 TTGO T-Call
#define SENSOR1_PIN A0    // GPIO36 - Light sensor
#define SENSOR2_PIN A3    // GPIO39 - Temperature sensor  
#define SENSOR3_PIN A6    // GPIO34 - Motion sensor
#define SENSOR4_PIN A7    // GPIO35 - User preference
#define LED1_PIN 2        // GPIO2 - Built-in LED (Action A)
#define LED2_PIN 4        // GPIO4 - External LED (Action B)
#define GOOD_BTN 0        // GPIO0 - BOOT button (GOOD feedback)
#define BAD_BTN 14        // GPIO14 - External button (BAD feedback)

// Variables
float sensor_input[4];
float model_output[2];
int feedback_count = 0;
int positive_feedback = 0;
unsigned long last_print = 0;
unsigned long last_inference = 0;

// ESP32 performance tracking
unsigned long inference_time = 0;
unsigned long learning_time = 0;

void setup() {
    Serial.begin(115200);
    delay(1000); // ESP32 startup delay
    
    Serial.println("=== UbwonkoEdge AI - ESP32 TTGO T-Call ===");
    Serial.println("Adaptive AI Learning on ESP32!");
    Serial.println();
    
    // Print ESP32 info
    Serial.printf("ESP32 Chip: %s\n", ESP.getChipModel());
    Serial.printf("CPU Frequency: %d MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
    Serial.printf("Flash Size: %d bytes\n", ESP.getFlashChipSize());
    Serial.println();
    
    // Setup pins
    pinMode(LED1_PIN, OUTPUT);
    pinMode(LED2_PIN, OUTPUT);
    pinMode(GOOD_BTN, INPUT_PULLUP);  // BOOT button
    pinMode(BAD_BTN, INPUT_PULLUP);   // External button
    
    // Initialize AI model
    model_reset_traces();
    current_time_ms = millis();
    
    Serial.println("Hardware Setup (ESP32 TTGO T-Call):");
    Serial.println("- A0 (GPIO36): Light sensor (potentiometer)");
    Serial.println("- A3 (GPIO39): Temperature sensor (potentiometer)");
    Serial.println("- A6 (GPIO34): Motion sensor (potentiometer)");
    Serial.println("- A7 (GPIO35): User preference (potentiometer)");
    Serial.println("- GPIO2: Built-in LED (Action A)");
    Serial.println("- GPIO4: External LED (Action B)");
    Serial.println("- GPIO0: BOOT button (GOOD feedback)");
    Serial.println("- GPIO14: External button (BAD feedback)");
    Serial.println();
    Serial.println("Instructions:");
    Serial.println("1. Adjust potentiometers to create sensor patterns");
    Serial.println("2. Watch which LED lights up (AI decision)");
    Serial.println("3. Press BOOT button when AI does right thing");
    Serial.println("4. Press external button when AI does wrong thing");
    Serial.println("5. AI will learn your preferences!");
    Serial.println();
    Serial.println("Ready! ESP32 AI is learning...");
    Serial.println();
    
    // Flash startup sequence
    for (int i = 0; i < 3; i++) {
        digitalWrite(LED1_PIN, HIGH);
        digitalWrite(LED2_PIN, HIGH);
        delay(200);
        digitalWrite(LED1_PIN, LOW);
        digitalWrite(LED2_PIN, LOW);
        delay(200);
    }
}

void loop() {
    current_time_ms = millis();
    
    // High-frequency inference (50Hz for ESP32)
    if (millis() - last_inference >= 20) {
        last_inference = millis();
        
        // Read sensors with ESP32's 12-bit ADC
        sensor_input[0] = analogRead(SENSOR1_PIN) / 4095.0f;  // Light (12-bit ADC)
        sensor_input[1] = analogRead(SENSOR2_PIN) / 4095.0f;  // Temperature
        sensor_input[2] = analogRead(SENSOR3_PIN) / 4095.0f;  // Motion
        sensor_input[3] = analogRead(SENSOR4_PIN) / 4095.0f;  // User preference
        
        // Measure inference time
        unsigned long start_time = micros();
        model_forward(sensor_input, model_output);
        inference_time = micros() - start_time;
        
        // Convert outputs to LED control
        float action_a = model_output[0];
        float action_b = model_output[1];
        
        // Control LEDs based on AI decision
        if (action_a > action_b) {
            digitalWrite(LED1_PIN, HIGH);   // Built-in LED
            digitalWrite(LED2_PIN, LOW);
        } else {
            digitalWrite(LED1_PIN, LOW);
            digitalWrite(LED2_PIN, HIGH);   // External LED
        }
    }
    
    // Check for feedback buttons
    static bool last_good = HIGH, last_bad = HIGH;
    bool current_good = digitalRead(GOOD_BTN);
    bool current_bad = digitalRead(BAD_BTN);
    
    // BOOT button pressed (GOOD feedback)
    if (last_good == HIGH && current_good == LOW) {
        feedback_count++;
        positive_feedback++;
        
        Serial.print("✅ GOOD! ");
        print_current_state();
        Serial.print(" → Action: ");
        Serial.print(model_output[0] > model_output[1] ? "A" : "B");
        
        // Measure learning time
        unsigned long start_time = micros();
        model_update(sensor_input, 1.0f);  // Positive reward
        learning_time = micros() - start_time;
        
        Serial.printf(" | Success: %d%% | Inference: %luμs | Learning: %luμs\n", 
                     (positive_feedback * 100) / feedback_count, 
                     inference_time, learning_time);
        
        // Flash confirmation
        flash_confirmation();
    }
    
    // External button pressed (BAD feedback)
    if (last_bad == HIGH && current_bad == LOW) {
        feedback_count++;
        
        Serial.print("❌ BAD! ");
        print_current_state();
        Serial.println(" - ESP32 AI learning from mistake...");
        
        // Measure learning time
        unsigned long start_time = micros();
        model_update(sensor_input, -0.5f);  // Negative reward
        learning_time = micros() - start_time;
        
        Serial.printf("Learning time: %luμs\n", learning_time);
        
        // Flash error pattern
        flash_error();
    }
    
    last_good = current_good;
    last_bad = current_bad;
    
    // Print detailed status every 5 seconds
    if (millis() - last_print > 5000) {
        print_esp32_status();
        last_print = millis();
    }
    
    delay(10);  // 100Hz main loop for ESP32
}

void print_current_state() {
    Serial.printf("Sensors[%d,%d,%d,%d] AI[%.2f,%.2f]",
                 (int)(sensor_input[0] * 100),
                 (int)(sensor_input[1] * 100),
                 (int)(sensor_input[2] * 100),
                 (int)(sensor_input[3] * 100),
                 model_output[0], model_output[1]);
}

void print_esp32_status() {
    print_current_state();
    Serial.print(" → ");
    Serial.print(model_output[0] > model_output[1] ? "LED1" : "LED2");
    
    if (feedback_count > 0) {
        Serial.printf(" | Learning: %d%% (%d/%d)", 
                     (positive_feedback * 100) / feedback_count,
                     positive_feedback, feedback_count);
    }
    
    Serial.printf(" | Heap: %d bytes | Inference: %luμs\n", 
                 ESP.getFreeHeap(), inference_time);
}

void flash_confirmation() {
    // ESP32 optimized flash pattern
    for (int i = 0; i < 2; i++) {
        digitalWrite(LED1_PIN, HIGH);
        digitalWrite(LED2_PIN, HIGH);
        delay(100);
        digitalWrite(LED1_PIN, LOW);
        digitalWrite(LED2_PIN, LOW);
        delay(100);
    }
}

void flash_error() {
    // ESP32 optimized error pattern
    for (int i = 0; i < 4; i++) {
        digitalWrite(LED1_PIN, i % 2);
        digitalWrite(LED2_PIN, (i + 1) % 2);
        delay(150);
    }
    digitalWrite(LED1_PIN, LOW);
    digitalWrite(LED2_PIN, LOW);
}

/*
 * ESP32 TTGO T-Call ADVANTAGES:
 * 
 * 1. PERFORMANCE:
 *    - 240MHz dual-core CPU
 *    - 520KB RAM (vs 2KB on Arduino Uno)
 *    - 12-bit ADC (4096 levels vs 1024)
 *    - Microsecond timing precision
 * 
 * 2. BUILT-IN FEATURES:
 *    - Built-in LED on GPIO2
 *    - BOOT button on GPIO0
 *    - WiFi/Bluetooth capability
 *    - SIM800L for cellular connectivity
 * 
 * 3. AI PERFORMANCE:
 *    - Inference: ~10-50μs (vs 100μs+ on Arduino)
 *    - Learning: ~20-100μs per update
 *    - Can handle larger neural networks
 *    - Real-time performance monitoring
 * 
 * 4. FUTURE EXPANSION:
 *    - Add WiFi connectivity for remote monitoring
 *    - Use SIM800L for IoT data logging
 *    - Implement over-the-air model updates
 *    - Connect to cloud AI services
 */