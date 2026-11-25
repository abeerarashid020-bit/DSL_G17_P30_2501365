#!/bin/sh
# Builds the program and the dataset generator with g++ (C++17).
g++ -std=c++17 -Wall src/*.cpp -o warehouse && \
g++ -std=c++17 -Wall data/generator.cpp -o data/generator && \
echo "Build finished. Run: ./warehouse"
