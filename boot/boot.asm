; boot.asm
; This starts on the boot sector in 0x7C00 (in RAM).
; It can only be started in 16 bit real mode.

cpu 8086
bits 16
org 0x7c00

start:
	cli
	xor ax, ax ; Set these cool stuff to 0.
	mov ds, ax
	mov es, ax
	mov ss, ax

	mov sp, 0x7c00 ; yes. stack

	sti
	cld ; Clear d flag
	mov [drive], dl
	mov si, message ; point to message
	call print

	mov cx, 3 ; retry up to 3 times 
read_retry:
	push cx

	xor ah, ah ; AH = 0x00 reset disk control
	mov dl, [drive]
	int 0x13

	xor ax, ax
	mov es, ax
	mov bx, 0x7e00
	mov ah, 0x02 ; yeah, bios, of course we're reading rthe sectors
	mov al, 64   ; read 32 sectors (16 KB)
	mov ch, 0    ; cylinder, aka soda can, 0
	mov cl, 2    ; read from sector 2 (0x7e00)
	mov dh, 0    ; head 0
	mov dl, [drive]
	int 0x13

	pop cx
	jnc read_ok
	loop read_retry
	jmp yeahNo

read_ok:
	jmp 0x07E0:0x0000 ; far-jump to sector 2, 0x7e00.

print:
	lodsb
	or al, al
	jz _hang
	mov ah, 0x0e
	int 0x10
	jmp print

yeahNo:
	mov si, whoops
	call print
	jmp hang

_hang: ret
hang: jmp hang

drive db 0
message db "this is 0x7c00", 13, 10, 0
whoops db "disk read error :<<", 13, 10, 0

times 510-($-$$) db 0
dw 0xaa55
