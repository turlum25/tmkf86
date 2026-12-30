#ifndef MEM_H
#define MEM_H

#include <stdint.h>

static inline uint16_t
usablemem(void)
{
	uint16_t kb = 0;
	_asm {
		int 0x12
		mov kb, ax
	}
	return kb;
}

static inline uint16_t
usedmem(void)
{
	uint16_t ss_seg = 0;
	uint16_t sp_off = 0;
	uint32_t phys_top;

	_asm {
		mov ss_seg, ss
		mov sp_off, sp
	}
	phys_top = ((uint32_t)ss_seg << 4) + (uint32_t)sp_off;
	return (uint16_t)((phys_top + 1023) >> 10);
}

static inline uint16_t
freemem(void)
{
	uint16_t total = usablemem();
	uint16_t used  = usedmem();
	return (total > used) ? (total - used) : 0;
}

static inline void
fmemcpy(uint16_t dst_seg, uint16_t dst_off, const void *src, uint16_t len)
{
	_asm {
		push es
		push si
		push di
		mov ax, dst_seg
		mov es, ax
		mov di, dst_off
		mov si, src
		mov cx, len
		cld
		rep movsb
		pop di
		pop si
		pop es
	}
}

static inline uint16_t
fseg(void)
{
	uint16_t ds_seg = 0;
	_asm { mov ds_seg, ds }
	uint16_t next = ds_seg + 0x1000;
	return (next + 0x0FFF) & 0xF000;
}

static inline uint16_t
aseg(int slot)
{
	if (slot < 1) return 0;
	uint16_t seg    = fseg() + ((uint16_t)(slot - 1) * 0x1000);
	uint16_t maxseg = usablemem() * 64;
	if ((uint32_t)seg + 0x1000UL > (uint32_t)maxseg) return 0;
	return seg;
}

static inline void
fpoke(uint16_t dst_seg, uint16_t dst_off, uint16_t val)
{
	_asm {
		push es
		mov ax, dst_seg
		mov es, ax
		mov di, dst_off
		mov ax, val
		mov [es:di], ax
		pop es
	}
}

#include <i86.h>

static inline void
fstrin(char *dst, uint16_t src_seg, uint16_t src_off, uint16_t max)
{
	if (max == 0) return;
	const char __far *src = (const char __far *)MK_FP(src_seg, src_off);
	uint16_t i = 0;
	for (; i + 1 < max; i++) {
		char c = src[i];
		dst[i] = c;
		if (c == '\0') return;
	}
	dst[i] = '\0';
}



static inline void
fcpin(void *dst, uint16_t src_seg, uint16_t src_off, uint16_t len)
{
	const uint8_t __far *src = (const uint8_t __far *)MK_FP(src_seg, src_off);
	uint8_t *d = (uint8_t *)dst;
	for (uint16_t i = 0; i < len; i++) {
		d[i] = src[i];
	}
}

static inline void
fpoke8(uint16_t dst_seg, uint16_t dst_off, uint8_t val)
{
	uint8_t __far *p = (uint8_t __far *)MK_FP(dst_seg, dst_off);
	*p = val;
}


#endif
