#!/bin/bash

# UbwonkoEdge AI Build Script
# Usage: ./build.sh [hebbian|stdp|reward_hebbian]

LEARNING_RULE=${1:-hebbian}

echo "Building UbwonkoEdge AI with $LEARNING_RULE learning..."

# Clean previous builds
rm -f ubwonko_test model.o test_learning_rules.o

# Regenerate model files first
python3 neuroedge_compiler.py

# Modify model.h to use the specified learning rule
case $LEARNING_RULE in
    "hebbian")
        sed -i 's|// #define USE_HEBBIAN|#define USE_HEBBIAN|' model.h
        sed -i 's|^#define USE_STDP|// #define USE_STDP|' model.h
        sed -i 's|^#define USE_REWARD_HEBBIAN|// #define USE_REWARD_HEBBIAN|' model.h
        ;;
    "stdp")
        sed -i 's|^#define USE_HEBBIAN|// #define USE_HEBBIAN|' model.h
        sed -i 's|// #define USE_STDP|#define USE_STDP|' model.h
        sed -i 's|^#define USE_REWARD_HEBBIAN|// #define USE_REWARD_HEBBIAN|' model.h
        ;;
    "reward_hebbian")
        sed -i 's|^#define USE_HEBBIAN|// #define USE_HEBBIAN|' model.h
        sed -i 's|^#define USE_STDP|// #define USE_STDP|' model.h
        sed -i 's|// #define USE_REWARD_HEBBIAN|#define USE_REWARD_HEBBIAN|' model.h
        ;;
    *)
        echo "Unknown learning rule: $LEARNING_RULE"
        echo "Valid options: hebbian, stdp, reward_hebbian"
        exit 1
        ;;
esac

# Compile
gcc -Wall -Wextra -O2 -o ubwonko_test model.c test_learning_rules.c -lm

if [ $? -eq 0 ]; then
    echo "Build successful! Run with: ./ubwonko_test"
    echo "Learning rule: $LEARNING_RULE"
    echo ""
    echo "Active defines in model.h:"
    grep "^#define USE_" model.h || echo "No active learning rule defines found"
else
    echo "Build failed!"
    exit 1
fi
