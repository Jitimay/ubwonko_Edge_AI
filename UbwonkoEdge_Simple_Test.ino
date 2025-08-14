/*
 * UbwonkoEdge AI - Simple Arduino Test
 * 
 * HARDWARE NEEDED:
 * - Arduino Nano RP2040 Connect (or any Arduino)
 * - 4 potentiometers connected to A0-A3 (sensors)
 * - 2 LEDs connected to pins 9-10 (outputs)
 * - 2 buttons connected to pins 2-3 (feedback)
 * 
 * CONNECTIONS:
 * - A0 → Potentiometer 1 (Light sensor simulation)
 * - A1 → Potentiometer 2 (Temperature simulation)
 * - A2 → Potentiometer 3 (Motion simulation)
 * - A3 → Potentiometer 4 (User preference)
 * - Pin 9 → LED 1 (Action A)
 * - Pin 10 → LED 2 (Action B)
 * - Pin 2 → GOOD button (reward)
 * - Pin 3 → BAD button (punishment)
 * 
 * HOW TO TEST:
 * 1. Upload this sketch to Arduino
 * 2. Open Serial Monitor (115200 baud)
 * 3. Adjust potentiometers to create different sensor patterns
 * 4. Watch which LED lights up (AI decision)
 * 5. Press GOOD button when you like the response
 * 6. Press BAD button when response is wrong
 * 7. Watch the AI learn your preferences!
 */

#include "arduino_model.h"

// Pin definitions
#define SENSOR1_PIN A0    // Light sensor
#define SENSOR2_PIN A1    // Temperature sensor
#define SENSOR3_PIN A2    // Motion sensor
#define SENSOR4_PIN A3    // User preference
#define LED1_PIN 9        // Action A output
#define LED2_PIN 10       // Action B output
#define GOOD_BTN 2        // Reward button
#define BAD_BTN 3         // Punishment button

// Variables
float sensor_input[4];
float model_output[2];
int feedback_count = 0;
int positive_feedback = 0;
unsigned long last_print = 0;

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000); // Wait for serial connection
    
    Serial.println("=== UbwonkoEdge AI - Simple Test ===");
    Serial.println("Adaptive AI Learning on Arduino!");
    Serial.println();
    
    // Setup pins
    pinMode(LED1_PIN, OUTPUT);
    pinMode(LED2_PIN, OUTPUT);
    pinMode(GOOD_BTN, INPUT_PULLUP);
    pinMode(BAD_BTN, INPUT_PULLUP);
    
    // Initialize AI model
    model_reset_traces();
    current_time_ms = millis();
    
    Serial.println("Hardware Setup:");
    Serial.println("- A0-A3: 4 potentiometers (sensors)");
    Serial.println("- Pin 9-10: 2 LEDs (AI actions)");
    Serial.println("- Pin 2: GOOD button (reward AI)");
    Serial.println("- Pin 3: BAD button (punish AI)");
    Serial.println();
    Serial.println("Instructions:");
    Serial.println("1. Adjust potentiometers to create patterns");
    Serial.println("2. Watch which LED lights up");
    Serial.println("3. Press GOOD when AI does what you want");
    Serial.println("4. Press BAD when AI does wrong thing");
    Serial.println("5. AI will learn your preferences!");
    Serial.println();
    Serial.println("Ready! AI is learning...");
    Serial.println();
}

void loop() {
    current_time_ms = millis();
    
    // Read sensors (normalize to 0-1 range)
    sensor_input[0] = analogRead(SENSOR1_PIN) / 1023.0f;  // Light
    sensor_input[1] = analogRead(SENSOR2_PIN) / 1023.0f;  // Temperature
    sensor_input[2] = analogRead(SENSOR3_PIN) / 1023.0f;  // Motion
    sensor_input[3] = analogRead(SENSOR4_PIN) / 1023.0f;  // User preference
    
    // Get AI decision
    model_forward(sensor_input, model_output);
    
    // Convert outputs to LED control
    float action_a = model_output[0];
    float action_b = model_output[1];
    
    // Control LEDs based on AI decision
    if (action_a > action_b) {
        digitalWrite(LED1_PIN, HIGH);   // Action A
        digitalWrite(LED2_PIN, LOW);
    } else {
        digitalWrite(LED1_PIN, LOW);
        digitalWrite(LED2_PIN, HIGH);   // Action B
    }
    
    // Check for feedback buttons
    static bool last_good = HIGH, last_bad = HIGH;
    bool current_good = digitalRead(GOOD_BTN);
    bool current_bad = digitalRead(BAD_BTN);
    
    // GOOD button pressed - reward the AI
    if (last_good == HIGH && current_good == LOW) {
        feedback_count++;
        positive_feedback++;
        
        Serial.print("✅ GOOD! ");
        print_current_state();
        Serial.print(" → Action: ");
        Serial.print(action_a > action_b ? "A" : "B");
        
        // THIS IS WHERE THE AI LEARNS!
        model_update(sensor_input, 1.0f);  // Positive reward
        
        Serial.print(" | Success Rate: ");
        Serial.print((positive_feedback * 100) / feedback_count);
        Serial.println("%");
        
        // Flash both LEDs to confirm
        flash_confirmation();
    }
    
    // BAD button pressed - punish the AI
    if (last_bad == HIGH && current_bad == LOW) {
        feedback_count++;
        
        Serial.print("❌ BAD! ");
        print_current_state();
        Serial.println(" - AI learning from mistake...");
        
        // THIS IS WHERE THE AI LEARNS!
        model_update(sensor_input, -0.5f);  // Negative reward
        
        // Flash error pattern
        flash_error();
    }
    
    last_good = current_good;
    last_bad = current_bad;
    
    // Print status every 3 seconds
    if (millis() - last_print > 3000) {
        print_current_state();
        Serial.print(" → ");
        Serial.print(action_a > action_b ? "LED1" : "LED2");
        
        if (feedback_count > 0) {
            Serial.print(" | Learning Progress: ");
            Serial.print((positive_feedback * 100) / feedback_count);
            Serial.print("% (");
            Serial.print(positive_feedback);
            Serial.print("/");
            Serial.print(feedback_count);
            Serial.print(" correct)");
        }
        Serial.println();
        
        last_print = millis();
    }
    
    delay(100);  // Update every 100ms
}

void print_current_state() {
    Serial.print("Sensors[");
    Serial.print((int)(sensor_input[0] * 100));
    Serial.print(",");
    Serial.print((int)(sensor_input[1] * 100));
    Serial.print(",");
    Serial.print((int)(sensor_input[2] * 100));
    Serial.print(",");
    Serial.print((int)(sensor_input[3] * 100));
    Serial.print("] AI[");
    Serial.print(model_output[0], 2);
    Serial.print(",");
    Serial.print(model_output[1], 2);
    Serial.print("]");
}

void flash_confirmation() {
    // Flash both LEDs to show positive feedback received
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
    // Flash alternating pattern to show negative feedback
    for (int i = 0; i < 4; i++) {
        digitalWrite(LED1_PIN, i % 2);
        digitalWrite(LED2_PIN, (i + 1) % 2);
        delay(150);
    }
    digitalWrite(LED1_PIN, LOW);
    digitalWrite(LED2_PIN, LOW);
}

/*
 * WHAT YOU'LL SEE:
 * 
 * 1. Serial Monitor Output:
 *    - Real-time sensor readings
 *    - AI decisions (which LED lights up)
 *    - Learning progress percentage
 *    - Feedback confirmations
 * 
 * 2. LED Behavior:
 *    - Initially random responses
 *    - Gradually learns your preferences
 *    - Eventually predicts what you want!
 * 
 * 3. Learning Examples:
 *    - "When light is high, I want LED1"
 *    - "When temperature is low, I want LED2"
 *    - "When motion is detected, always LED1"
 *    - Complex combinations of sensor patterns
 * 
 * TROUBLESHOOTING:
 * - No serial output? Check baud rate (115200)
 * - LEDs not working? Check pin connections
 * - Buttons not responding? Check pull-up resistors
 * - AI not learning? Make sure to give consistent feedback
 */