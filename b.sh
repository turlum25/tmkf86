#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

if [ -f /opt/watcom/owsetenv.sh ]; then
    source /opt/watcom/owsetenv.sh
fi

mkdir -p build

nasm -f bin boot/boot.asm -o build/boot.bin
nasm -f obj boot/entry.asm -o build/entry.o

wcc -0 -bt=dos -ms -zp1 -zastd=c99 -I/opt/watcom/h -fo=build/kmain.o kmain/kmain.c

wlink system dos output raw \
    order clname CODE clname DATA clname BSS \
    name build/stage2.bin \
    file build/entry.o, build/kmain.o \
    library /opt/watcom/lib286/dos/clibs.lib

wcc -0 -ms -zp1 -s -zl -zls -zq user/hello.c -fo=build/sh.o
wlink format raw bin option nodefaultlibs,start=_entry_,offset=0x100 \
    order clname CODE clname DATA clname BSS \
    name build/sh.bin file build/sh.o

if [ -f build/ide.img ]; then
    mcopy -o -i build/ide.img build/sh.bin ::/BIN/SH
fi

stage2_size=$(wc -c < build/stage2.bin)

if [ "$stage2_size" -gt $((2879 * 512)) ]; then
    echo "stage2 is too large for the floppy image"
    exit 1
fi

dd if=/dev/zero of=build/os.img bs=512 count=2880 status=none
dd if=build/boot.bin of=build/os.img conv=notrunc status=none
dd if=build/stage2.bin of=build/os.img bs=512 seek=1 conv=notrunc status=none

qemu_args=(
    -boot a
    -drive file=build/os.img,format=raw,if=floppy
)

if [ -f build/ide.img ]; then
    qemu_args+=(-drive file=build/ide.img,format=raw,if=ide,index=0)
fi

qemu-system-i386 "${qemu_args[@]}"
