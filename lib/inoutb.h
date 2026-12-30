#ifndef INOUTB_H
#define INOUTB_H

#include <stdint.h>

static inline uint8_t inp(uint16_t port) {
	uint8_t val;
	_asm {
		mov dx, port
		in al, dx
		mov val, al
	}
	return val;
}

static inline void outp(uint16_t port, uint8_t val) {
	_asm {
		mov dx, port
		mov al, val
		out dx, al
	}
}

static inline uint16_t inpw(uint16_t port) {
	uint16_t val;
	_asm {
		mov dx, port
		in ax, dx
		mov val, ax
	}
	return val;
}

static inline void outpw(uint16_t port, uint16_t val) {
	_asm {
		mov dx, port
		mov ax, val
		out dx, ax
	}
}

#endif
