# Getting Started with UbwonkoEdge AI

## Prerequisites
- Python 3.x with numpy
- GCC compiler (Linux/macOS) or MinGW (Windows)
- Arduino IDE (for microcontroller deployment)

## 1. Test the Framework (2 minutes)

```bash
# Build and test with different learning rules
./build.sh hebbian && ./ubwonko_test
./build.sh stdp && ./ubwonko_test  
./build.sh reward_hebbian && ./ubwonko_test
```

## 2. Train Your Own Model (5 minutes)

```bash
# Train a custom neural network
python3 train_simple_model.py

# Compile to optimized C code
python3 neuroedge_compiler.py trained_model.json

# Test the trained model
./build.sh reward_hebbian && ./ubwonko_test
```

## 3. Deploy to Arduino (10 minutes)

1. **Copy generated files** to Arduino IDE:
   - `model.h`
   - `model.c`

2. **Choose an example**:
   - `examples/simple_led_test.ino` - Basic LED controller
   - `examples/smart_home_test.ino` - Environmental sensors
   - `examples/bci_simulation_test.ino` - Brain-computer interface

3. **Upload to your microcontroller**:
   - Arduino Nano RP2040 Connect (recommended)
   - ESP32 DevKit
   - Arduino Uno (limited memory)

## 4. Customize for Your Application

### Create Custom Model
Edit `model.json` or create new JSON files in `models/` folder:

```json
{
    "layers": [
        {
            "input_dim": 4,
            "output_dim": 8,
            "activation": "relu",
            "weights": [...],
            "bias": [...]
        }
    ],
    "learning_rule": "reward_hebbian",
    "learning_rate": 0.01
}
```

### Modify Learning Parameters
In generated `model.h`:
```c
#define LEARNING_RATE 0.010000f
#define USE_REWARD_HEBBIAN  // or USE_HEBBIAN, USE_STDP
```

## Hardware Setup Examples

### Smart LED Controller
```
Arduino Nano RP2040:
- A0: Light sensor
- A1: Motion sensor  
- A2: Time input (potentiometer)
- A3: User preference (potentiometer)
- Pin 9: LED output (PWM)
- Pin 2: Reward button
```

### BCI EEG Interface
```
ESP32:
- A0-A3: EEG channels (alpha, beta, gamma, theta)
- Pin 22: LED indicator
- Pin 23: Motor control
- Pin 2: User feedback button
```

## Troubleshooting

**Build fails**: Ensure GCC is installed and in PATH
**Arduino upload fails**: Check board selection and USB port
**Memory issues**: Reduce network size in JSON model
**Learning not working**: Verify reward signals and learning rate

## Next Steps
- Explore `examples/` folder for more applications
- Modify `models/` for different network architectures  
- Check `README.md` for detailed API reference
- Experiment with different learning rules and parameters