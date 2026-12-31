#!/bin/sh
set -eu
python3 cross.py
gcc -mabi=ms -maccumulate-outgoing-args -mno-red-zone -fshort-wchar -fno-builtin -O1 -no-pie simulation.c build/app.s -o build/simulation
./build/simulation
./build/simulation english
./build/simulation english signin
./build/simulation polling
gcc -O2 -fno-math-errno -fno-strict-aliasing tests.c -o build/tests
./build/tests
