/*
 * UbwonkoEdge AI - BCI/EEG Simulation Test
 * 
 * HARDWARE NEEDED:
 * - Arduino Nano RP2040 Connect
 * - 4 potentiometers (simulating EEG channels)
 * - 2 LEDs (action outputs)
 * - 2 buttons (mental state feedback)
 * 
 * CONNECTIONS:
 * - A0 → Alpha waves (8-12 Hz) - potentiometer
 * - A1 → Beta waves (13-30 Hz) - potentiometer
 * - A2 → Gamma waves (30-100 Hz) - potentiometer
 * - A3 → Theta waves (4-8 Hz) - potentiometer
 * - Pin 14 → Action 1 LED (e.g., move cursor left)
 * - Pin 15 → Action 2 LED (e.g., move cursor right)
 * - Pin 16 → "Thinking LEFT" button (feedback)
 * - Pin 17 → "Thinking RIGHT" button (feedback)
 * 
 * WHAT IT DOES:
 * - Simulates reading 4 EEG frequency bands
 * - Classifies mental states (thinking left vs right)
 * - Controls actions based on detected thoughts
 * - Learns your specific brainwave patterns
 * - Adapts to improve accuracy over time
 */

#include "arduino_model.h"

// Pin definitions
#define ALPHA_CHANNEL A0    // 8-12 Hz
#define BETA_CHANNEL A1     // 13-30 Hz  
#define GAMMA_CHANNEL A2    // 30-100 Hz
#define THETA_CHANNEL A3    // 4-8 Hz
#define ACTION_LEFT 14      // Left action LED
#define ACTION_RIGHT 15     // Right action LED
#define THINK_LEFT_BTN 16   // "I was thinking LEFT"
#define THINK_RIGHT_BTN 17  // "I was thinking RIGHT"

// Variables
float sensor_input[4];
float model_output[2];
int classification_count = 0;
int correct_classifications = 0;
unsigned long last_print = 0;
unsigned long last_classification = 0;

// BCI state tracking
enum MentalState {
    NEUTRAL,
    THINKING_LEFT,
    THINKING_RIGHT
};

MentalState current_state = NEUTRAL;
MentalState predicted_state = NEUTRAL;

void setup() {
    Serial.begin(115200);
    Serial.println("=== UbwonkoEdge AI - BCI/EEG Simulation ===");
    Serial.println("Brain-Computer Interface Learning System");
    
    // Setup pins
    pinMode(ACTION_LEFT, OUTPUT);
    pinMode(ACTION_RIGHT, OUTPUT);
    pinMode(THINK_LEFT_BTN, INPUT_PULLUP);
    pinMode(THINK_RIGHT_BTN, INPUT_PULLUP);
    
    // Initialize model
    model_reset_traces();
    current_time_ms = millis();
    
    Serial.println("\nEEG Channels (simulated with potentiometers):");
    Serial.println("- A0: Alpha waves (8-12 Hz) - relaxed awareness");
    Serial.println("- A1: Beta waves (13-30 Hz) - active thinking");
    Serial.println("- A2: Gamma waves (30-100 Hz) - focused attention");
    Serial.println("- A3: Theta waves (4-8 Hz) - deep meditation");
    Serial.println("\nActions:");
    Serial.println("- Pin 14: LEFT action (when thinking LEFT)");
    Serial.println("- Pin 15: RIGHT action (when thinking RIGHT)");
    Serial.println("\nFeedback (press when you were actually thinking):");
    Serial.println("- Pin 16: I was thinking LEFT");
    Serial.println("- Pin 17: I was thinking RIGHT");
    Serial.println("\nInstructions:");
    Serial.println("1. Adjust potentiometers to simulate different mental states");
    Serial.println("2. Watch which action LED lights up");
    Serial.println("3. Press feedback button to confirm your actual intention");
    Serial.println("4. System will learn your brainwave patterns!");
    Serial.println("\nReady! Start 'thinking'...");
}

void loop() {
    current_time_ms = millis();
    
    // Read "EEG" channels (potentiometers simulating brainwaves)
    float alpha = analogRead(ALPHA_CHANNEL) / 1023.0f;    // Relaxed awareness
    float beta = analogRead(BETA_CHANNEL) / 1023.0f;      // Active thinking
    float gamma = analogRead(GAMMA_CHANNEL) / 1023.0f;    // Focused attention
    float theta = analogRead(THETA_CHANNEL) / 1023.0f;    // Deep meditation
    
    // Create EEG feature vector
    sensor_input[0] = alpha;
    sensor_input[1] = beta;
    sensor_input[2] = gamma;
    sensor_input[3] = theta;
    
    // Get neural network classification
    model_forward(sensor_input, model_output);
    
    // Classify mental state
    float left_confidence = model_output[0];
    float right_confidence = model_output[1];
    
    // Determine predicted action (with threshold to avoid noise)
    if (left_confidence > 0.3f && left_confidence > right_confidence + 0.1f) {
        predicted_state = THINKING_LEFT;
        digitalWrite(ACTION_LEFT, HIGH);
        digitalWrite(ACTION_RIGHT, LOW);
    } else if (right_confidence > 0.3f && right_confidence > left_confidence + 0.1f) {
        predicted_state = THINKING_RIGHT;
        digitalWrite(ACTION_LEFT, LOW);
        digitalWrite(ACTION_RIGHT, HIGH);
    } else {
        predicted_state = NEUTRAL;
        digitalWrite(ACTION_LEFT, LOW);
        digitalWrite(ACTION_RIGHT, LOW);
    }
    
    // Check for feedback buttons
    static bool last_left_btn = HIGH, last_right_btn = HIGH;
    bool current_left_btn = digitalRead(THINK_LEFT_BTN);
    bool current_right_btn = digitalRead(THINK_RIGHT_BTN);
    
    // "I was thinking LEFT" button pressed
    if (last_left_btn == HIGH && current_left_btn == LOW) {
        classification_count++;
        current_state = THINKING_LEFT;
        
        if (predicted_state == THINKING_LEFT) {
            correct_classifications++;
            Serial.print("✓ CORRECT! Detected LEFT thinking. ");
            model_update(sensor_input, 1.0f);  // Positive reward
        } else {
            Serial.print("✗ MISSED! Should have detected LEFT thinking. ");
            model_update(sensor_input, -0.5f);  // Negative reward
        }
        
        print_eeg_state(alpha, beta, gamma, theta, left_confidence, right_confidence);
        print_accuracy();
        
        // Flash confirmation
        flash_feedback_leds();
    }
    
    // "I was thinking RIGHT" button pressed
    if (last_right_btn == HIGH && current_right_btn == LOW) {
        classification_count++;
        current_state = THINKING_RIGHT;
        
        if (predicted_state == THINKING_RIGHT) {
            correct_classifications++;
            Serial.print("✓ CORRECT! Detected RIGHT thinking. ");
            model_update(sensor_input, 1.0f);  // Positive reward
        } else {
            Serial.print("✗ MISSED! Should have detected RIGHT thinking. ");
            model_update(sensor_input, -0.5f);  // Negative reward
        }
        
        print_eeg_state(alpha, beta, gamma, theta, left_confidence, right_confidence);
        print_accuracy();
        
        // Flash confirmation
        flash_feedback_leds();
    }
    
    last_left_btn = current_left_btn;
    last_right_btn = current_right_btn;
    
    // Print status every 3 seconds
    if (millis() - last_print > 3000) {
        print_eeg_state(alpha, beta, gamma, theta, left_confidence, right_confidence);
        
        Serial.print(" → ");
        switch (predicted_state) {
            case THINKING_LEFT: Serial.print("LEFT"); break;
            case THINKING_RIGHT: Serial.print("RIGHT"); break;
            case NEUTRAL: Serial.print("NEUTRAL"); break;
        }
        
        if (classification_count > 0) {
            Serial.print(" | Accuracy: ");
            Serial.print((correct_classifications * 100) / classification_count);
            Serial.print("%");
        }
        Serial.println();
        
        last_print = millis();
    }
    
    delay(100);  // 10Hz update rate (typical for BCI)
}

void print_eeg_state(float alpha, float beta, float gamma, float theta, 
                    float left_conf, float right_conf) {
    Serial.print("EEG[α:");
    Serial.print((int)(alpha * 100));
    Serial.print(" β:");
    Serial.print((int)(beta * 100));
    Serial.print(" γ:");
    Serial.print((int)(gamma * 100));
    Serial.print(" θ:");
    Serial.print((int)(theta * 100));
    Serial.print("] Conf[L:");
    Serial.print(left_conf, 2);
    Serial.print(" R:");
    Serial.print(right_conf, 2);
    Serial.print("]");
}

void print_accuracy() {
    if (classification_count > 0) {
        Serial.print("Accuracy: ");
        Serial.print((correct_classifications * 100) / classification_count);
        Serial.print("% (");
        Serial.print(correct_classifications);
        Serial.print("/");
        Serial.print(classification_count);
        Serial.println(")");
    }
}

void flash_feedback_leds() {
    // Flash both action LEDs to confirm feedback received
    digitalWrite(ACTION_LEFT, HIGH);
    digitalWrite(ACTION_RIGHT, HIGH);
    delay(150);
    digitalWrite(ACTION_LEFT, LOW);
    digitalWrite(ACTION_RIGHT, LOW);
    delay(100);
    digitalWrite(ACTION_LEFT, HIGH);
    digitalWrite(ACTION_RIGHT, HIGH);
    delay(150);
    digitalWrite(ACTION_LEFT, LOW);
    digitalWrite(ACTION_RIGHT, LOW);
}

/*
 * HOW TO TEST:
 * 
 * 1. Upload code to Arduino
 * 2. Connect 4 potentiometers to A0-A3 (EEG channels)
 * 3. Connect 2 LEDs to pins 14-15 (actions)
 * 4. Connect 2 buttons to pins 16-17 (feedback)
 * 5. Simulate different "mental states":
 *    - LEFT thinking: High beta, low alpha (active left-brain)
 *    - RIGHT thinking: High alpha, low beta (relaxed right-brain)
 *    - Focused: High gamma
 *    - Relaxed: High theta
 * 6. Watch which action LED lights up
 * 7. Press feedback button to confirm your actual intention
 * 8. Watch accuracy improve as system learns your patterns!
 * 
 * LEARNING SCENARIOS:
 * - "When I think LEFT, my beta waves increase"
 * - "When I think RIGHT, my alpha waves dominate"
 * - "My gamma spikes when I'm really focused"
 * - "I have unique theta patterns during meditation"
 * 
 * REAL BCI VERSION:
 * Replace potentiometers with:
 * - OpenBCI board (8+ EEG channels)
 * - EEG electrodes on scalp
 * - Real-time signal processing
 * - Control wheelchair, computer cursor, robotic arm, etc.
 * 
 * APPLICATIONS:
 * - Paralyzed patients controlling devices with thoughts
 * - Hands-free computer control
 * - Mental state monitoring
 * - Neurofeedback training
 * - Brain-controlled gaming
 */
