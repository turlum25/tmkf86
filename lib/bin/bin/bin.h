#ifndef BIN_H
#define BIN_H

#include <stdint.h>
#include "../../fs/fat16/fat16.h"
#include "../../mem/mem.h"

#define BIN_ENTRY_OFF 0x100

static inline uint16_t
first_user_seg(void)
{
	uint16_t ds_seg = 0;
	_asm {
		mov ds_seg, ds
	}
	// Reserve the full 64 KB (0x1000 paragraphs) starting at kernel DS,
	// rounded up to a clean 0x1000 boundary (typically 0x2000)
	uint16_t next = ds_seg + 0x1000;
	return (next + 0x0FFF) & 0xF000;
}

static inline uint16_t
alloc_user_seg(int slot)
{
	if (slot < 1) return 0;

	uint16_t base   = first_user_seg();
	uint16_t seg    = base + ((uint16_t)(slot - 1) * 0x1000);
	uint16_t maxseg = usablemem() * 64; // 639 KB * 64 = 0x9FC0

	// Ensure the full 64 KB segment (seg .. seg + 0x0FFF) fits below EBDA
	if ((uint32_t)seg + 0x1000UL > (uint32_t)maxseg) {
		return 0; // out of conventional RAM
	}

	return seg;
}

static inline int32_t
loadbin(const struct fat16_vol *v, const char *path, uint16_t target_seg, uint16_t entry_off)
{
	static uint16_t sec[256];
	static uint16_t fat_sec[256];
	static char key[11];
	struct fat16_dir entry;
	uint16_t parent = 0;

	if (fat16_resolve_parent(v, path, &parent, key) < 0) return -1;
	if (fat16_lookup_in_dir(v, parent, key, &entry, (uint32_t *)0, (int *)0) < 0) return -2;
	if (entry.attr & 0x10) return -3; // it's a directory, not a binary
	if (entry.file_size == 0) return -4; // empty file
	if ((uint32_t)entry_off + entry.file_size > 0xFF00UL) return -5; // too big for 64 KB segment

	uint16_t cluster = entry.first_cluster;
	uint32_t rem = entry.file_size;
	uint32_t total = 0;

	while (cluster >= 2 && cluster < 0xFFF8 && rem > 0) {
		uint32_t lba = v->data_lba + ((uint32_t)(cluster - 2) * v->spc);

		for (uint8_t k = 0; k < v->spc && rem > 0; k++) {
			uint16_t n = (rem < 512) ? (uint16_t)rem : 512;
			if (rsectoride(v->drive, lba + k, sec) < 0) return -6;
			fmemcpy(target_seg, entry_off + (uint16_t)total, sec, n);
			total += n;
			rem -= n;
		}

		if (rsectoride(v->drive, v->fat_lba + (cluster / 256), fat_sec) < 0) return -7;
		cluster = fat_sec[cluster % 256];
	}

	return (int32_t)total;
}


#endif