#!/bin/sh
# Needs Zig (pip install ziglang). Makes CalmSea.asi.
python3 -m ziglang c++ -target x86_64-windows-gnu -O2 -std=c++17 -fms-extensions -Wno-cast-function-type -Wall -s -shared -o CalmSea.asi src/calmsea.cpp -luser32
