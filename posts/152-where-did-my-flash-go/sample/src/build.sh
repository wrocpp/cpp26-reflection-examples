#!/bin/sh
# Rebuild the sample outputs in ../ from the sources here. Needs arm-none-eabi GCC (16.2 was used).
# The committed outputs let you run the tools without this toolchain.
set -eu
cd "$(dirname "$0")"
CXX=arm-none-eabi-g++
FLAGS="-std=c++26 -mcpu=cortex-m4 -mthumb -Os -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns"
out=..
work=build
mkdir -p "$work"
$CXX $FLAGS -c widget.cpp -o "$work/widget.o"
$CXX $FLAGS -c apply.cpp -o "$work/apply.o"
arm-none-eabi-ar rcs "$work/libwidget.a" "$work/widget.o" "$work/apply.o"
for program in before after; do
  $CXX $FLAGS -c $program.cpp -o "$work/$program.o"
  $CXX $FLAGS -c reset.cpp -o "$work/reset.o"
  $CXX $FLAGS -nostdlib -T sample.ld -Wl,--gc-sections -Wl,-Map="$work/$program.map" \
    "$work/reset.o" "$work/$program.o" "$work/libwidget.a" -o "$work/$program.elf"
  (cd "$work" && arm-none-eabi-size "$program.elf") > "$out/$program.size"
  arm-none-eabi-nm -S "$work/$program.elf" > "$out/$program.nm"
  arm-none-eabi-objdump -d "$work/$program.elf" | sed "s#$work/##" > "$out/$program.dis"
  arm-none-eabi-objdump -s -j .text -j .data "$work/$program.elf" | sed "s#$work/##" > "$out/$program.hex"
  cp "$work/$program.map" "$out/$program.map"
done
rm -r "$work"
