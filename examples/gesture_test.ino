/*
 * UbwonkoEdge AI - Gesture Recognition Test
 * 
 * HARDWARE NEEDED:
 * - Arduino Nano RP2040 Connect
 * - 3 potentiometers (simulating accelerometer X,Y,Z)
 * - 3 LEDs (Red, Green, Blue)
 * - 2 buttons (Confirm, Reject)
 * 
 * CONNECTIONS:
 * - A0, A1, A2 → Potentiometers (X, Y, Z axes)
 * - Pin 5 → Red LED (Gesture 1: WAVE)
 * - Pin 6 → Green LED (Gesture 2: POINT)  
 * - Pin 7 → Blue LED (Gesture 3: CIRCLE)
 * - Pin 8 → Confirm button (reward)
 * - Pin 9 → Reject button (punishment)
 * 
 * WHAT IT DOES:
 * - Reads 3 "accelerometer" values (potentiometers)
 * - Classifies into 3 gestures: WAVE, POINT, CIRCLE
 * - You confirm/reject the classification
 * - Network learns to recognize YOUR specific gestures!
 */

#include "arduino_model.h"

// Pin definitions
#define ACCEL_X A0
#define ACCEL_Y A1  
#define ACCEL_Z A2
#define LED_WAVE 5      // Red - Gesture 1
#define LED_POINT 6     // Green - Gesture 2
#define LED_CIRCLE 7    // Blue - Gesture 3
#define BTN_CONFIRM 8   // Positive reward
#define BTN_REJECT 9    // Negative reward

// Variables
float sensor_input[4];
float model_output[2];
int gesture_counts[3] = {0, 0, 0};
int correct_gestures[3] = {0, 0, 0};
unsigned long last_print = 0;

void setup() {
    Serial.begin(115200);
    Serial.println("=== UbwonkoEdge AI - Gesture Recognition Test ===");
    Serial.println("Move 'accelerometer' (potentiometers) to make gestures!");
    Serial.println("Press CONFIRM when classification is correct");
    Serial.println("Press REJECT when classification is wrong");
    
    // Setup pins
    pinMode(LED_WAVE, OUTPUT);
    pinMode(LED_POINT, OUTPUT);
    pinMode(LED_CIRCLE, OUTPUT);
    pinMode(BTN_CONFIRM, INPUT_PULLUP);
    pinMode(BTN_REJECT, INPUT_PULLUP);
    
    // Initialize model
    model_reset_traces();
    current_time_ms = millis();
    
    Serial.println("\nGestures:");
    Serial.println("- WAVE: Red LED");
    Serial.println("- POINT: Green LED");  
    Serial.println("- CIRCLE: Blue LED");
    Serial.println("\nReady! Make gestures...");
}

void loop() {
    current_time_ms = millis();
    
    // Read "accelerometer" values (potentiometers)
    float x = (analogRead(ACCEL_X) - 512) / 512.0f;  // -1 to +1
    float y = (analogRead(ACCEL_Y) - 512) / 512.0f;  // -1 to +1
    float z = (analogRead(ACCEL_Z) - 512) / 512.0f;  // -1 to +1
    
    // Create feature vector
    sensor_input[0] = x;
    sensor_input[1] = y;
    sensor_input[2] = z;
    sensor_input[3] = sqrt(x*x + y*y + z*z);  // Magnitude
    
    // Get neural network classification
    model_forward(sensor_input, model_output);
    
    // Classify gesture (3 classes from 2 outputs)
    int predicted_gesture;
    if (model_output[0] > 0.3f && model_output[1] > 0.3f) {
        predicted_gesture = 2;  // CIRCLE (both high)
    } else if (model_output[0] > model_output[1]) {
        predicted_gesture = 0;  // WAVE (first output higher)
    } else {
        predicted_gesture = 1;  // POINT (second output higher)
    }
    
    // Control LEDs
    digitalWrite(LED_WAVE, predicted_gesture == 0 ? HIGH : LOW);
    digitalWrite(LED_POINT, predicted_gesture == 1 ? HIGH : LOW);
    digitalWrite(LED_CIRCLE, predicted_gesture == 2 ? HIGH : LOW);
    
    // Check for feedback buttons
    static bool last_confirm = HIGH, last_reject = HIGH;
    bool current_confirm = digitalRead(BTN_CONFIRM);
    bool current_reject = digitalRead(BTN_REJECT);
    
    // Confirm button pressed
    if (last_confirm == HIGH && current_confirm == LOW) {
        gesture_counts[predicted_gesture]++;
        correct_gestures[predicted_gesture]++;
        
        Serial.print("✓ CONFIRMED: ");
        print_gesture_name(predicted_gesture);
        Serial.print(" (Accuracy: ");
        if (gesture_counts[predicted_gesture] > 0) {
            Serial.print((correct_gestures[predicted_gesture] * 100) / gesture_counts[predicted_gesture]);
        } else {
            Serial.print("0");
        }
        Serial.println("%)");
        
        // Apply positive reward
        model_update(sensor_input, 1.0f);
        
        // Flash confirmation
        flash_all_leds();
    }
    
    // Reject button pressed  
    if (last_reject == HIGH && current_reject == LOW) {
        gesture_counts[predicted_gesture]++;
        
        Serial.print("✗ REJECTED: ");
        print_gesture_name(predicted_gesture);
        Serial.println(" - Learning from mistake...");
        
        // Apply negative reward
        model_update(sensor_input, -0.5f);
        
        // Flash rejection pattern
        for (int i = 0; i < 3; i++) {
            digitalWrite(LED_WAVE, HIGH);
            digitalWrite(LED_POINT, HIGH);
            digitalWrite(LED_CIRCLE, HIGH);
            delay(50);
            digitalWrite(LED_WAVE, LOW);
            digitalWrite(LED_POINT, LOW);
            digitalWrite(LED_CIRCLE, LOW);
            delay(50);
        }
    }
    
    last_confirm = current_confirm;
    last_reject = current_reject;
    
    // Print status every 3 seconds
    if (millis() - last_print > 3000) {
        Serial.print("Accel: [");
        Serial.print(x, 2);
        Serial.print(", ");
        Serial.print(y, 2);
        Serial.print(", ");
        Serial.print(z, 2);
        Serial.print("] -> ");
        print_gesture_name(predicted_gesture);
        Serial.print(" (conf: ");
        Serial.print(model_output[0], 3);
        Serial.print(", ");
        Serial.print(model_output[1], 3);
        Serial.println(")");
        
        last_print = millis();
    }
    
    delay(100);
}

void print_gesture_name(int gesture) {
    switch (gesture) {
        case 0: Serial.print("WAVE"); break;
        case 1: Serial.print("POINT"); break;
        case 2: Serial.print("CIRCLE"); break;
        default: Serial.print("UNKNOWN"); break;
    }
}

void flash_all_leds() {
    digitalWrite(LED_WAVE, HIGH);
    digitalWrite(LED_POINT, HIGH);
    digitalWrite(LED_CIRCLE, HIGH);
    delay(200);
    digitalWrite(LED_WAVE, LOW);
    digitalWrite(LED_POINT, LOW);
    digitalWrite(LED_CIRCLE, LOW);
}

/*
 * HOW TO TEST:
 * 
 * 1. Upload code to Arduino
 * 2. Connect 3 potentiometers to A0, A1, A2
 * 3. Connect 3 LEDs and 2 buttons as described
 * 4. Move potentiometers to simulate gestures:
 *    - WAVE: Move X pot left-right quickly
 *    - POINT: Set Y pot high, others low
 *    - CIRCLE: Move all pots in circular pattern
 * 5. Press CONFIRM when LED matches your gesture
 * 6. Press REJECT when LED is wrong
 * 7. Watch accuracy improve over time!
 * 
 * LEARNING PROCESS:
 * - Initially: Random classifications
 * - After feedback: Network learns your gesture patterns
 * - Eventually: High accuracy gesture recognition
 * 
 * REAL-WORLD VERSION:
 * Replace potentiometers with actual accelerometer/gyroscope
 * (MPU6050, LSM6DS3, etc.)
 */
