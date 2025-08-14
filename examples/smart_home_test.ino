/*
 * UbwonkoEdge AI - Smart Home Controller Test
 * 
 * HARDWARE NEEDED:
 * - Arduino Nano RP2040 Connect
 * - 4 sensors (potentiometers simulating temp, humidity, light, motion)
 * - 2 outputs (LEDs simulating heater and fan)
 * - 2 feedback buttons (comfortable/uncomfortable)
 * 
 * CONNECTIONS:
 * - A0 → Temperature sensor (potentiometer)
 * - A1 → Humidity sensor (potentiometer)
 * - A2 → Light sensor (potentiometer)
 * - A3 → Motion sensor (potentiometer)
 * - Pin 10 → Heater LED (Red)
 * - Pin 11 → Fan LED (Blue)
 * - Pin 12 → Comfort button (GREEN - good)
 * - Pin 13 → Discomfort button (RED - bad)
 * 
 * WHAT IT DOES:
 * - Reads environmental sensors
 * - Controls heater and fan automatically
 * - Learns your comfort preferences
 * - Adapts to your feedback over time
 * - Optimizes for comfort AND energy efficiency
 */

#include "arduino_model.h"

// Pin definitions
#define TEMP_SENSOR A0
#define HUMIDITY_SENSOR A1
#define LIGHT_SENSOR A2
#define MOTION_SENSOR A3
#define HEATER_LED 10
#define FAN_LED 11
#define COMFORT_BTN 12
#define DISCOMFORT_BTN 13

// Variables
float sensor_input[4];
float model_output[2];
float comfort_score = 0.0f;
int feedback_count = 0;
int positive_feedback = 0;
unsigned long last_print = 0;
unsigned long last_save = 0;

// Comfort tracking
struct ComfortData {
    float temp, humidity, light, motion;
    float heater_level, fan_level;
    bool was_comfortable;
} comfort_history[10];
int history_index = 0;

void setup() {
    Serial.begin(115200);
    Serial.println("=== UbwonkoEdge AI - Smart Home Controller ===");
    Serial.println("Learning your comfort preferences...");
    
    // Setup pins
    pinMode(HEATER_LED, OUTPUT);
    pinMode(FAN_LED, OUTPUT);
    pinMode(COMFORT_BTN, INPUT_PULLUP);
    pinMode(DISCOMFORT_BTN, INPUT_PULLUP);
    
    // Initialize model
    model_reset_traces();
    current_time_ms = millis();
    
    Serial.println("\nSensors:");
    Serial.println("- A0: Temperature (0-100°F simulated)");
    Serial.println("- A1: Humidity (0-100% simulated)");
    Serial.println("- A2: Light (0-100% simulated)");
    Serial.println("- A3: Motion (0-100% simulated)");
    Serial.println("\nControls:");
    Serial.println("- Pin 10: Heater (Red LED)");
    Serial.println("- Pin 11: Fan (Blue LED)");
    Serial.println("\nFeedback:");
    Serial.println("- Pin 12: COMFORTABLE (reward)");
    Serial.println("- Pin 13: UNCOMFORTABLE (punishment)");
    Serial.println("\nReady! System is learning...");
}

void loop() {
    current_time_ms = millis();
    
    // Read environmental sensors
    float temp = analogRead(TEMP_SENSOR) / 1023.0f;      // 0-1 (simulating 60-80°F)
    float humidity = analogRead(HUMIDITY_SENSOR) / 1023.0f; // 0-1 (simulating 30-70%)
    float light = analogRead(LIGHT_SENSOR) / 1023.0f;    // 0-1 (simulating 0-100%)
    float motion = analogRead(MOTION_SENSOR) / 1023.0f;  // 0-1 (simulating activity)
    
    // Create input vector
    sensor_input[0] = temp;
    sensor_input[1] = humidity;
    sensor_input[2] = light;
    sensor_input[3] = motion;
    
    // Get neural network decision
    model_forward(sensor_input, model_output);
    
    // Convert outputs to control signals (0-1 range)
    float heater_level = fmax(0.0f, fmin(1.0f, model_output[0]));
    float fan_level = fmax(0.0f, fmin(1.0f, model_output[1]));
    
    // Control heater and fan (PWM simulation with LEDs)
    analogWrite(HEATER_LED, (int)(heater_level * 255));
    analogWrite(FAN_LED, (int)(fan_level * 255));
    
    // Store current state in history
    comfort_history[history_index].temp = temp;
    comfort_history[history_index].humidity = humidity;
    comfort_history[history_index].light = light;
    comfort_history[history_index].motion = motion;
    comfort_history[history_index].heater_level = heater_level;
    comfort_history[history_index].fan_level = fan_level;
    
    // Check for feedback buttons
    static bool last_comfort = HIGH, last_discomfort = HIGH;
    bool current_comfort = digitalRead(COMFORT_BTN);
    bool current_discomfort = digitalRead(DISCOMFORT_BTN);
    
    // Comfortable button pressed
    if (last_comfort == HIGH && current_comfort == LOW) {
        feedback_count++;
        positive_feedback++;
        comfort_history[history_index].was_comfortable = true;
        
        Serial.print("😊 COMFORTABLE! ");
        print_current_state(temp, humidity, light, motion, heater_level, fan_level);
        Serial.print(" (Satisfaction: ");
        Serial.print((positive_feedback * 100) / feedback_count);
        Serial.println("%)");
        
        // Apply positive reward
        model_update(sensor_input, 1.0f);
        
        // Flash both LEDs to confirm
        digitalWrite(HEATER_LED, HIGH);
        digitalWrite(FAN_LED, HIGH);
        delay(100);
        analogWrite(HEATER_LED, (int)(heater_level * 255));
        analogWrite(FAN_LED, (int)(fan_level * 255));
    }
    
    // Uncomfortable button pressed
    if (last_discomfort == HIGH && current_discomfort == LOW) {
        feedback_count++;
        comfort_history[history_index].was_comfortable = false;
        
        Serial.print("😞 UNCOMFORTABLE! ");
        print_current_state(temp, humidity, light, motion, heater_level, fan_level);
        Serial.println(" - Adjusting...");
        
        // Apply negative reward
        model_update(sensor_input, -0.5f);
        
        // Flash pattern to show learning
        for (int i = 0; i < 2; i++) {
            digitalWrite(HEATER_LED, LOW);
            digitalWrite(FAN_LED, LOW);
            delay(100);
            analogWrite(HEATER_LED, (int)(heater_level * 255));
            analogWrite(FAN_LED, (int)(fan_level * 255));
            delay(100);
        }
    }
    
    last_comfort = current_comfort;
    last_discomfort = current_discomfort;
    
    // Update history index
    history_index = (history_index + 1) % 10;
    
    // Print status every 5 seconds
    if (millis() - last_print > 5000) {
        print_current_state(temp, humidity, light, motion, heater_level, fan_level);
        
        if (feedback_count > 0) {
            Serial.print(" | Satisfaction: ");
            Serial.print((positive_feedback * 100) / feedback_count);
            Serial.print("% (");
            Serial.print(positive_feedback);
            Serial.print("/");
            Serial.print(feedback_count);
            Serial.print(")");
        }
        Serial.println();
        
        last_print = millis();
    }
    
    delay(200);  // Update every 200ms
}

void print_current_state(float temp, float humidity, float light, float motion, 
                        float heater, float fan) {
    Serial.print("T:");
    Serial.print((int)(temp * 40 + 60));  // Convert to 60-100°F
    Serial.print("°F H:");
    Serial.print((int)(humidity * 40 + 30));  // Convert to 30-70%
    Serial.print("% L:");
    Serial.print((int)(light * 100));  // Convert to 0-100%
    Serial.print("% M:");
    Serial.print((int)(motion * 100));  // Convert to 0-100%
    Serial.print("% → Heat:");
    Serial.print((int)(heater * 100));
    Serial.print("% Fan:");
    Serial.print((int)(fan * 100));
    Serial.print("%");
}

/*
 * HOW TO TEST:
 * 
 * 1. Upload code to Arduino
 * 2. Connect 4 potentiometers to A0-A3 (sensors)
 * 3. Connect 2 LEDs to pins 10-11 (heater/fan)
 * 4. Connect 2 buttons to pins 12-13 (feedback)
 * 5. Adjust potentiometers to simulate different conditions:
 *    - High temp → should increase fan, decrease heater
 *    - Low temp → should increase heater, decrease fan
 *    - High humidity → should increase fan
 *    - Motion detected → should adjust for occupancy
 * 6. Press COMFORTABLE when you like the response
 * 7. Press UNCOMFORTABLE when response is wrong
 * 8. Watch system learn your preferences!
 * 
 * LEARNING EXAMPLES:
 * - "I like it cooler when it's bright outside"
 * - "I want more heating when there's motion (people present)"
 * - "I prefer less fan noise at night (low light)"
 * - "I like it warmer when humidity is low"
 * 
 * REAL-WORLD VERSION:
 * Replace potentiometers with:
 * - DHT22 (temperature/humidity)
 * - BH1750 (light sensor)
 * - PIR sensor (motion)
 * - Real relay controls for HVAC
 */
