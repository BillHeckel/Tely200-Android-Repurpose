#!/bin/sh
set -eu
arm-eabi-gcc -std=gnu99 -marm -march=armv7-a -mfloat-abi=soft \
    -O2 -Wall -Wextra -fomit-frame-pointer -ffreestanding -fno-builtin \
    -nostdlib -static -Wl,-e,_start,-z,noexecstack,-Ttext=0x11000,-z,max-page-size=4096 \
    -s -o tely-sound tely-sound.c -lgcc
