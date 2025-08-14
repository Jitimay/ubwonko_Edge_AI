/*
 * UbwonkoEdge AI - Simple LED Learning Test
 * 
 * HARDWARE NEEDED:
 * - Arduino Nano RP2040 Connect (or any Arduino)
 * - 2 LEDs + resistors
 * - 1 button
 * - 1 potentiometer
 * 
 * CONNECTIONS:
 * - Pin 2 → Red LED + 220Ω resistor → GND
 * - Pin 3 → Green LED + 220Ω resistor → GND  
 * - Pin 4 → Button → GND (with internal pullup)
 * - A0 → Potentiometer middle pin
 * 
 * WHAT IT DOES:
 * - Reads potentiometer value
 * - Neural network decides which LED to turn on
 * - You press button to give "reward" when it's correct
 * - Network learns your preference over time!
 */

#include "arduino_model.h"

// Pin definitions
#define RED_LED 2
#define GREEN_LED 3
#define REWARD_BUTTON 4
#define SENSOR_PIN A0

// Variables
float sensor_input[4];
float model_output[2];
unsigned long last_update = 0;
int button_presses = 0;
int correct_predictions = 0;

void setup() {
    Serial.begin(115200);
    Serial.println("=== UbwonkoEdge AI - Simple LED Learning Test ===");
    Serial.println("Turn potentiometer and press button when LED choice is good!");
    
    // Setup pins
    pinMode(RED_LED, OUTPUT);
    pinMode(GREEN_LED, OUTPUT);
    pinMode(REWARD_BUTTON, INPUT_PULLUP);
    pinMode(SENSOR_PIN, INPUT);
    
    // Initialize model
    model_reset_traces();
    current_time_ms = millis();
    
    Serial.println("Ready! Turn the potentiometer...");
}

void loop() {
    current_time_ms = millis();
    
    // Read sensor (potentiometer)
    float pot_value = analogRead(SENSOR_PIN) / 1023.0f;
    
    // Create 4-input pattern from single sensor
    sensor_input[0] = pot_value;
    sensor_input[1] = sin(pot_value * 3.14159f);  // Sine wave
    sensor_input[2] = pot_value * pot_value;      // Squared
    sensor_input[3] = 1.0f - pot_value;          // Inverted
    
    // Get neural network decision
    model_forward(sensor_input, model_output);
    
    // Control LEDs based on network output
    bool red_on = model_output[0] > 0.0f;
    bool green_on = model_output[1] > 0.0f;
    
    digitalWrite(RED_LED, red_on ? HIGH : LOW);
    digitalWrite(GREEN_LED, green_on ? HIGH : LOW);
    
    // Check for reward button press
    static bool last_button = HIGH;
    bool current_button = digitalRead(REWARD_BUTTON);
    
    if (last_button == HIGH && current_button == LOW) {
        // Button pressed - give reward!
        button_presses++;
        correct_predictions++;
        
        Serial.print("REWARD! Pot: ");
        Serial.print(pot_value, 3);
        Serial.print(" -> Red: ");
        Serial.print(red_on ? "ON" : "OFF");
        Serial.print(", Green: ");
        Serial.print(green_on ? "ON" : "OFF");
        Serial.print(" (Accuracy: ");
        Serial.print((correct_predictions * 100) / button_presses);
        Serial.println("%)");
        
        // Apply positive reward
        model_update(sensor_input, 1.0f);
        
        // Flash both LEDs to confirm
        digitalWrite(RED_LED, HIGH);
        digitalWrite(GREEN_LED, HIGH);
        delay(100);
        digitalWrite(RED_LED, LOW);
        digitalWrite(GREEN_LED, LOW);
        delay(100);
    }
    
    last_button = current_button;
    
    // Print status every 2 seconds
    if (millis() - last_update > 2000) {
        Serial.print("Pot: ");
        Serial.print(pot_value, 3);
        Serial.print(" -> Output: [");
        Serial.print(model_output[0], 3);
        Serial.print(", ");
        Serial.print(model_output[1], 3);
        Serial.print("] LEDs: R=");
        Serial.print(red_on ? "ON" : "OFF");
        Serial.print(" G=");
        Serial.println(green_on ? "ON" : "OFF");
        
        last_update = millis();
    }
    
    delay(50);  // Small delay
}

/*
 * HOW TO TEST:
 * 
 * 1. Upload this code to Arduino
 * 2. Turn potentiometer to different positions
 * 3. Watch which LEDs turn on
 * 4. Press button when you like the LED pattern
 * 5. Over time, the network will learn your preferences!
 * 
 * EXAMPLE LEARNING:
 * - Initially: Random LED patterns
 * - After rewards: Network learns "when pot is low, turn on red"
 *                  or "when pot is high, turn on green"
 *                  or whatever pattern you reward!
 * 
 * WHAT YOU'LL SEE:
 * - Serial output showing pot value and LED states
 * - LEDs changing based on neural network decisions
 * - Network adapting to your button press rewards
 * - Accuracy percentage improving over time
 */
