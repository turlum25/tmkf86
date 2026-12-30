#ifndef IVT_H
#define IVT_H

#include <stdint.h>

static inline int
ivtinit(void)
{
	uint16_t kds = 0;
	_asm {
		mov ax, ds
		mov kds, ax
	}
	uint16_t __far *bda = (uint16_t __far *)0x000003FCUL;

    *bda = kds;
	return 1;
}

static inline void
ivtset(uint8_t vec, uint16_t off, uint16_t seg)
{
	uint16_t __far *ivt = (uint16_t __far *)0x00000000UL;
	uint16_t idx = (uint16_t)vec * 2;
	_asm { cli }
	ivt[idx]     = off;
	ivt[idx + 1] = seg;
	_asm { sti }
}

static inline void
ivthook(uint8_t vec, void (*isr)(void))
{
	union {
		void (__far *fp)(void);
		uint16_t w[2];
	} u;
	u.fp = (void (__far *)(void))isr;
	ivtset(vec, u.w[0], u.w[1]);
}

#endif
