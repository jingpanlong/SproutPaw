#!/bin/sh
set -eu
mkdir -p build
gcc -O3 -fno-math-errno -ffp-contract=off film.c -o build/film
build/film >build/movie.bgra
node film.js | ffmpeg -loglevel error -y -f rawvideo -pixel_format rgba -video_size 960x540 -framerate 50 -i - -an -c:v libx264 -crf 14 -pix_fmt yuv420p -preset veryfast -threads 4 -movflags +faststart SproutPaw-4.3.mp4
