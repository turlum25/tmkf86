cpu 8086
bits 16

segment _DATA class=DATA
segment _TEXT class=CODE

extern kmain_
global _small_code_
global __STK

jmp _start

_small_code_:
    nop

__STK:
    ret

wylongfunction:
    nop

_start:
    mov bx, cs
    mov ax, _DATA
    add ax, bx
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0xFFFE

    xor dh, dh
    push dx
    int 0x12
    push ax

    call kmain_
    add sp, 4

.hang:
    cli
    hlt
    jmp .hang
