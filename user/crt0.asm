bits 16
cpu 8086

extern main_
extern _end

section _TEXT class=CODE

global _start
_start:
    mov ax, cs
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0xFFFE

    mov word [brk_ptr], _end

    xor cx, cx
    mov si, 0x0081
    mov di, argv_buf
    mov word [di], prog_name
    add di, 2
    inc cx

.skip_spaces:
    mov al, [si]
    cmp al, 0
    je .done_args
    cmp al, 0x0D
    je .done_args
    cmp al, ' '
    jne .got_arg
    inc si
    jmp .skip_spaces

.got_arg:
    cmp cx, 15
    jge .done_args
    mov [di], si
    add di, 2
    inc cx

.scan_end:
    mov al, [si]
    cmp al, 0
    je .done_args
    cmp al, 0x0D
    je .term_last
    cmp al, ' '
    je .term_arg
    inc si
    jmp .scan_end

.term_arg:
    mov byte [si], 0
    inc si
    jmp .skip_spaces

.term_last:
    mov byte [si], 0

.done_args:
    mov word [di], 0
    mov ax, cx
    mov dx, argv_buf
    call main_

    mov bx, ax
    mov ax, 1
    int 0x80

.hang:
    hlt
    jmp .hang

global syscall3_
syscall3_:
    push bp
    mov bp, sp
    push si
    push di
    mov si, bx
    mov di, cx
    mov bx, dx
    mov cx, si
    mov dx, di
    int 0x80
    pop di
    pop si
    pop bp
    ret

global sbrk_
sbrk_:
    mov bx, [brk_ptr]
    add ax, bx
    cmp ax, 0xF000
    ja .fail
    mov [brk_ptr], ax
    mov ax, bx
    ret
.fail:
    mov ax, -1
    ret

section _DATA class=DATA
prog_name: db "app", 0
argv_buf:  times 16 dw 0
brk_ptr:   dw 0
