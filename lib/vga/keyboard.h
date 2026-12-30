#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>
#include "print.h"
#include "../inoutb.h"

static const char scancode_ascii[128] = {
	0,   27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
	'\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\r',
	0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
	0,   '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
	'*', 0,   ' ', 0
};

static const char scancode_shift[128] = {
	0,   27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
	'\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\r',
	0,   'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
	0,   '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
	'*', 0,   ' ', 0
};

static inline char 
readkey(void) // the regular stuff.
{
	static uint8_t shift = 0;

	while (1) {
		uint8_t status = inp(0x64);
		if ((status & 0x01) && !(status & 0x20)) {
			uint8_t sc = inp(0x60);

			if (sc == 0x2A || sc == 0x36) {
				shift = 1;
				continue;
			}
			if (sc == 0xAA || sc == 0xB6) {
				shift = 0;
				continue;
			}
			if (sc & 0x80) {
				continue;
			}

			char c = shift ? scancode_shift[sc] : scancode_ascii[sc];
			if (c != 0) {
				return c;
			}
		}
	}
}

static inline uint16_t 
input(char *buf, uint16_t len)
{ // you get what this is
	uint16_t idx = 0;
	if (len == 0) return 0;

	if (len == 1) {
		while (1) {
			char c = readkey();
			if (c == 0) continue;
			if (c == '\r') c = '\n';
			if (c == '\n' || c == '\b' || (c >= ' ' && c <= '~')) {
				printchar(c);
				buf[0] = c;
				return 1;
			}
		}
	}

	buf[0] = '\0';

	while (1) {
		char c = readkey();
		if (c == 0) {
			continue;
		}
		if (c == '\r') {
			printchar('\n');
			if (idx < len) buf[idx++] = '\n';
			if (idx < len) buf[idx] = '\0';
			else buf[len - 1] = '\0';
			return idx;
		}
		if (c == '\b') {
			if (idx > 0) {
				idx--;
				buf[idx] = '\0';
				printchar('\b');
			}
			continue;
		}
		if (c >= ' ' && c <= '~' && idx + 1 < len) {
			buf[idx++] = c;
			buf[idx] = '\0';
			printchar(c);
		}
	}
}

#endif
