#!/bin/bash

echo ""

if [ ! -f "../bin/generate_image" ]; then
    # compile
    gcc-15 -Wall -O3 -o ../bin/generate_image generate_image_variable.c
fi

sizes=(512 1024 2048 4096)

for size in "${sizes[@]}"; do
    ../bin/generate_image_variable $size
    echo " image created"
done

echo "test images generated"
