#!/bin/sh
# build.sh test1 "MIKA test 1 for the RT-900 BT" MIKA_v0.1_RT-900-BT-test.bin
# Compiles a test program and packs it for the radio's update mode. Needs JieLi's compiler in /opt/jieli: docs/hardware.md, Tools
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; O="${TMPDIR:-/tmp}/mika-rt900"; B=/opt/jieli/pi32v2/bin; mkdir -p "$O"; cd "$HERE/test"
F="-target pi32v2 -mcpu=r3 -integrated-as -Os -fno-builtin -Wall -Wno-empty-body -Wno-unused-value -fms-extensions"
for f in "$1" board font; do $B/clang $F -c $f.c -o "$O/$f.o"; done
$B/clang -target pi32v2 -mcpu=r3 -integrated-as -c start.s -o "$O/start.o"
$B/ld -T link.ld -o "$O/$1.elf" "$O/start.o" "$O/$1.o" "$O/board.o" "$O/font.o"
$B/objcopy -O binary -j .text "$O/$1.elf" "$O/$1.bin"
python3 "$HERE/pack.py" "$O/$1.bin" "$2" "${3:-$O/$1.packed}"
