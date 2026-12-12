#!/usr/bin/env bash
set -euo pipefail
# Generate the two large textures from code, then build the movie renderer.
if [ ! -s globe.dat ]; then
  g++ -std=c++17 -O3 -ffast-math -march=native -fopenmp world.cpp -o world
  ./world
fi
if [ ! -s sky.bin ]; then
  g++ -std=c++17 -ffast-math -march=native -O3 -fopenmp makesky.cpp -o makesky
  ./makesky
fi
if [ ! -x movie ]; then bash compile.sh; fi
