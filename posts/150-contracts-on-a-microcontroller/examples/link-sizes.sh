#!/bin/bash
# Links records_per_template.cpp for a Cortex-M4 four ways and prints the size of each ELF and the number of
# exception run-time symbols in it (__gxx_personality_v0, __cxa_throw, _Unwind_*).
#
# Usage: ./link-sizes.sh <sysroot>
#   <sysroot> holds newlib and libstdc++ built for arm-none-eabi with -fcontracts support
#   (lvgl26 builds one with tools/arm-toolchain.sh). The compiler is arm-none-eabi-g++ 16.2.
# The ELFs are linked, not run. They go to the current directory.
set -eu
sysroot=$1
src=$(dirname "$0")/records_per_template.cpp
cxx=(arm-none-eabi-g++ -mcpu=cortex-m4 -mthumb
     -isystem "$sysroot/include/c++/16.2.0" -isystem "$sysroot/include/c++/16.2.0/arm-none-eabi"
     -isystem "$sysroot/include" -B"$sysroot/lib/"
     -std=c++26 -Os -fcontracts -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections)
link=(-L"$sysroot/lib" --specs=rdimon.specs -Wl,--gc-sections)

build() {
  local name=$1
  shift
  "${cxx[@]}" "$@" "$src" "${link[@]}" -o "contracts-$name.elf"
  printf '%-12s %s  exception-runtime-symbols=%s\n' "$name" \
    "$(arm-none-eabi-size "contracts-$name.elf" | tail -1 | awk '{print "text", $1, "data", $2, "bss", $3}')" \
    "$(arm-none-eabi-nm "contracts-$name.elf" | grep -cE '__gxx_personality_v0|__cxa_throw|_Unwind_' || true)"
}

build ignore -fcontract-evaluation-semantic=ignore
build enforce
build quick -fcontract-evaluation-semantic=quick_enforce
build quick-abort -fcontract-evaluation-semantic=quick_enforce -Wl,--defsym=_ZSt9terminatev=abort
