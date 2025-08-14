# UbwonkoEdge AI - Project Summary

## What This Is
A lightweight adaptive machine learning framework for microcontrollers (ESP32, Arduino) that enables real-time neural network inference and learning on embedded devices.

## Key Features
- **On-device learning** with 3 neuroplasticity algorithms (Hebbian, STDP, Reward-modulated)
- **Memory efficient** - Static allocation only, ~2KB RAM usage
- **Fast performance** - Microsecond inference and learning
- **Arduino compatible** - Works with standard Arduino IDE
- **No dependencies** - Pure C implementation

## Quick Start
```bash
# Test the framework
./build.sh reward_hebbian
./ubwonko_test

# Train a custom model
python3 train_simple_model.py
python3 neuroedge_compiler.py trained_model.json

# Deploy to Arduino
# Copy model.h and model.c to Arduino IDE
# Use examples/*.ino as starting points
```

## Applications
- Brain-Computer Interfaces (BCI)
- Adaptive IoT sensors
- Smart home controllers
- Gesture recognition
- Real-time pattern learning

## Performance
- **Inference**: 0-2μs on Arduino Nano RP2040
- **Learning**: 1-2μs per update
- **Memory**: <2% RAM usage on typical microcontrollers
- **Power**: ~50mA operation

## File Organization
- **Core**: `neuroedge_compiler.py`, `model.h/c`, `build.sh`
- **Training**: `train_simple_model.py`, `test_learning_rules.c`
- **Examples**: `examples/*.ino` - Ready-to-use Arduino sketches
- **Models**: `models/*.json` - Pre-configured network architectures

## Status
✅ **Production Ready** - Tested and verified on real hardware