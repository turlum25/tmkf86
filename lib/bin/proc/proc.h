#ifndef PROC_H
#define PROC_H

#include <stdint.h>
#include "../../mem/mem.h"
#include "../../fs/fat16/fat16.h"
#include "../bin/bin.h"
#include "ivt/ivt.h"

#define MAXTASK 8
#define TUNUSED 0
#define TREADY  1
#define TWAIT   2
#define TZOMBIE 3
#define MAXFD   4

#define EXEC_SPAWN   0
#define EXEC_REPLACE 1

struct fdesc {
    uint8_t  used;
    char     path[64];
    uint32_t off;
};

struct task {
    uint8_t      kstack[2048];
    uint8_t      state;
    int          parent;
    int16_t      code;
    uint16_t     seg, ss, sp;
    uint16_t     user_ss, user_sp;
    struct fdesc fds[MAXFD];
    uint16_t     uid;
    uint16_t     gid;
};



static struct task tasks[MAXTASK];
static int curtask = 0;
static uint16_t sch_ss = 0, sch_sp = 0;

void __cdecl
sched(uint16_t old_ss, uint16_t old_sp)
{
	tasks[curtask].ss = old_ss;
	tasks[curtask].sp = old_sp;

	for (int i = 1; i <= MAXTASK; i++) {
		int next = (curtask + i) % MAXTASK;
		if (tasks[next].state == TREADY) {
			curtask = next;
			break;
		}
	}

	sch_ss = tasks[curtask].ss;
	sch_sp = tasks[curtask].sp;
}


void __declspec(naked)
isrtmr(void) { // shit is painfully long and i like it
    _asm {
        push ax
        push bx
        push cx
        push dx
        push si
        push di
        push bp
        push ds
        push es

        xor ax, ax
        mov es, ax
        mov bx, 0x03FC
        mov ax, [es:bx]
        mov ds, ax
        mov es, ax

        mov ax, ss
        mov bx, sp
        push bx
        push ax
        call sched
        add sp, 4

        mov ss, sch_ss
        mov sp, sch_sp

        pop es
        pop ds
        pop bp
        pop di
        pop si
        pop dx
        pop cx
        pop bx
        pop ax
        iret
    }
}

static inline int
tinit(void)
{
	tasks[0].state = TREADY;
	ivthook(0x1C, isrtmr);
	return 1;
}

static inline void
write_psp_args(uint16_t seg, const char *args)
{
	uint8_t len = 0;
	if (args) {
		while (args[len] != '\0' && len < 125) {
			fpoke8(seg, (uint16_t)(0x0081 + len), (uint8_t)args[len]);
			len++;
		}
	}
	fpoke8(seg, 0x0080, len);
	fpoke8(seg, (uint16_t)(0x0081 + len), 0x0D);
	fpoke8(seg, (uint16_t)(0x0082 + len), 0x00);
}

static inline int
exec_task(const struct fat16_vol *v, const char *path, const char *args, uint16_t mode)
{
	int slot = -1;
	uint16_t seg = 0;

	if (mode == EXEC_REPLACE && curtask > 0) {
		slot = curtask;
		seg  = tasks[slot].seg;
	} else {
		for (int i = 1; i < MAXTASK; i++) {
			if (tasks[i].state == TUNUSED) {
				slot = i;
				break;
			}
		}
		if (slot < 0) return -1;
		seg = aseg(slot);
		if (seg == 0) return -2;
	}

	if (loadbin(v, path, seg, 0x0100) <= 0) return -3;

	write_psp_args(seg, args);

	fpoke(seg, 0xFFFA, 0x0202);
	fpoke(seg, 0xFFF8, seg);
	fpoke(seg, 0xFFF6, 0x0100);
	for (uint16_t off = 0xFFE8; off <= 0xFFF4; off += 2) {
		fpoke(seg, off, 0x0000);
	}
	fpoke(seg, 0xFFE6, seg);
	fpoke(seg, 0xFFE4, seg);

	_asm { cli }
	if (mode != EXEC_REPLACE || curtask == 0) {
		tasks[slot].parent = curtask;
		for (int f = 0; f < MAXFD; f++) {
			tasks[slot].fds[f] = tasks[curtask].fds[f];
		}
	}
	tasks[slot].state = TREADY;
	tasks[slot].code  = 0;
	tasks[slot].seg   = seg;
	tasks[slot].ss    = seg;
	tasks[slot].sp    = 0xFFE4;
	_asm { sti }

	return slot;
}

static inline int
spawn(const struct fat16_vol *v, const char *path)
{
	return exec_task(v, path, (const char *)0, EXEC_SPAWN);
}

static inline int
reap(int pid, int16_t *out_code)
{
	if (pid < 1 || pid >= MAXTASK) return -1;
	if (tasks[pid].state != TZOMBIE) return 0; // still running
	if (out_code) *out_code = tasks[pid].code;
	tasks[pid].state = TUNUSED;
	return 1; // reaped
}

#endif
