#!/usr/bin/env python3
"""
UbwonkoEdge AI - Simple Training Example
Shows how to create and train a basic neural network model
"""

import json
import numpy as np

def create_training_data():
    """Create simple training data for demonstration"""
    # Example: Light sensor -> LED brightness control
    # Input: [light_level, time_of_day, motion_detected, user_preference]
    # Output: [led_brightness, auto_mode]
    
    training_data = []
    
    # Generate 100 training examples
    for i in range(100):
        # Random inputs
        light_level = np.random.random()      # 0-1 (dark to bright)
        time_of_day = np.random.random()      # 0-1 (morning to night)
        motion = np.random.choice([0, 1])     # 0 or 1 (no motion / motion)
        user_pref = np.random.random()        # 0-1 (dim to bright preference)
        
        # Simple rules for "ideal" behavior (this is what we want AI to learn)
        if light_level < 0.3:  # Dark environment
            led_brightness = 0.8 - (time_of_day * 0.3)  # Bright LED, dimmer at night
        else:  # Bright environment
            led_brightness = 0.2 + (user_pref * 0.3)    # Dim LED, adjust for preference
            
        auto_mode = 1.0 if motion > 0.5 else 0.3  # Auto mode when motion detected
        
        # Add some noise to make it realistic
        led_brightness += np.random.normal(0, 0.1)
        auto_mode += np.random.normal(0, 0.05)
        
        # Clip to valid range
        led_brightness = np.clip(led_brightness, 0, 1)
        auto_mode = np.clip(auto_mode, 0, 1)
        
        training_data.append({
            'input': [light_level, time_of_day, motion, user_pref],
            'output': [led_brightness, auto_mode]
        })
    
    return training_data

def simple_neural_network_training(training_data, epochs=50):
    """Simple neural network training simulation"""
    print("🧠 Training Neural Network...")
    print(f"Training data: {len(training_data)} examples")
    print(f"Network: 4 inputs → 6 hidden → 2 outputs")
    
    # Initialize random weights (this is what gets "trained")
    np.random.seed(42)  # For reproducible results
    
    # Layer 1: 4 inputs → 6 hidden neurons
    weights1 = np.random.randn(4, 6) * 0.5
    bias1 = np.random.randn(6) * 0.1
    
    # Layer 2: 6 hidden → 2 outputs  
    weights2 = np.random.randn(6, 2) * 0.5
    bias2 = np.random.randn(2) * 0.1
    
    learning_rate = 0.01
    losses = []
    
    print("\nTraining progress:")
    for epoch in range(epochs):
        total_loss = 0
        
        for example in training_data:
            # Forward pass
            input_data = np.array(example['input'])
            target = np.array(example['output'])
            
            # Layer 1
            hidden = np.maximum(0, np.dot(input_data, weights1) + bias1)  # ReLU activation
            
            # Layer 2  
            output = np.tanh(np.dot(hidden, weights2) + bias2)  # Tanh activation
            
            # Calculate error
            error = target - output
            loss = np.mean(error ** 2)
            total_loss += loss
            
            # Backward pass (simplified gradient descent)
            # This is where the "learning" happens - weights get updated!
            
            # Output layer gradients
            output_grad = -2 * error * (1 - output**2)  # Tanh derivative
            weights2_grad = np.outer(hidden, output_grad)
            bias2_grad = output_grad
            
            # Hidden layer gradients
            hidden_error = np.dot(output_grad, weights2.T)
            hidden_grad = hidden_error * (hidden > 0)  # ReLU derivative
            weights1_grad = np.outer(input_data, hidden_grad)
            bias1_grad = hidden_grad
            
            # Update weights (this is the learning!)
            weights1 -= learning_rate * weights1_grad
            bias1 -= learning_rate * bias1_grad
            weights2 -= learning_rate * weights2_grad
            bias2 -= learning_rate * bias2_grad
        
        avg_loss = total_loss / len(training_data)
        losses.append(avg_loss)
        
        if epoch % 10 == 0:
            print(f"Epoch {epoch:2d}: Loss = {avg_loss:.4f}")
    
    print(f"✅ Training complete! Final loss: {losses[-1]:.4f}")
    
    return weights1, bias1, weights2, bias2, losses

def test_trained_model(weights1, bias1, weights2, bias2):
    """Test the trained model with some examples"""
    print("\n🧪 Testing Trained Model:")
    
    test_cases = [
        ([0.1, 0.2, 1, 0.5], "Dark, morning, motion, medium preference"),
        ([0.9, 0.8, 0, 0.3], "Bright, evening, no motion, low preference"),
        ([0.5, 0.5, 1, 0.8], "Medium light, midday, motion, high preference"),
        ([0.2, 0.9, 0, 0.2], "Dark, night, no motion, low preference")
    ]
    
    for inputs, description in test_cases:
        # Forward pass
        input_data = np.array(inputs)
        hidden = np.maximum(0, np.dot(input_data, weights1) + bias1)
        output = np.tanh(np.dot(hidden, weights2) + bias2)
        
        print(f"Input: {description}")
        print(f"  Light={inputs[0]:.1f}, Time={inputs[1]:.1f}, Motion={inputs[2]}, Pref={inputs[3]:.1f}")
        print(f"  → LED Brightness: {output[0]:.2f}, Auto Mode: {output[1]:.2f}")
        print()

def save_model_for_arduino(weights1, bias1, weights2, bias2):
    """Save the trained model in format for Arduino"""
    model = {
        "layers": [
            {
                "type": "dense",
                "input_dim": 4,
                "output_dim": 6,
                "activation": "relu",
                "weights": weights1.tolist(),
                "bias": bias1.tolist()
            },
            {
                "type": "dense", 
                "input_dim": 6,
                "output_dim": 2,
                "activation": "tanh",
                "weights": weights2.tolist(),
                "bias": bias2.tolist()
            }
        ],
        "learning_rule": "reward_hebbian",
        "learning_rate": 0.01,
        "description": "Trained LED controller: light sensor → LED brightness control"
    }
    
    with open("trained_model.json", "w") as f:
        json.dump(model, f, indent=2)
    
    print("💾 Model saved as 'trained_model.json'")
    print("   Ready to convert to Arduino C code!")

def main():
    print("=" * 60)
    print("🚀 UbwonkoEdge AI - Training Demonstration")
    print("=" * 60)
    
    # Step 1: Create training data
    print("\n📊 Step 1: Creating Training Data")
    training_data = create_training_data()
    print(f"Generated {len(training_data)} training examples")
    
    # Show a few examples
    print("\nExample training data:")
    for i in range(3):
        example = training_data[i]
        print(f"  Input: {[f'{x:.2f}' for x in example['input']]} → Output: {[f'{x:.2f}' for x in example['output']]}")
    
    # Step 2: Train the neural network
    print(f"\n🧠 Step 2: Training Neural Network")
    weights1, bias1, weights2, bias2, losses = simple_neural_network_training(training_data)
    
    # Step 3: Test the trained model
    test_trained_model(weights1, bias1, weights2, bias2)
    
    # Step 4: Save for Arduino
    print("💾 Step 4: Saving Model for Arduino")
    save_model_for_arduino(weights1, bias1, weights2, bias2)
    
    print("\n" + "=" * 60)
    print("✅ TRAINING COMPLETE!")
    print("Next steps:")
    print("1. Run: python3 neuroedge_compiler.py trained_model.json")
    print("2. Copy generated model.c and model.h to Arduino IDE")
    print("3. Upload to Arduino - it will continue learning in real-time!")
    print("=" * 60)

if __name__ == "__main__":
    main()
