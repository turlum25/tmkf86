#ifndef FAT16_H
#define FAT16_H

#include <stdint.h>
#include "../../vga/print.h"
#include "../../disk/ide/ide.h"

#pragma pack(1)

struct fat16_bpb {
	uint8_t  jmp[3];
	char     oem[8];
	uint16_t bytes_per_sector;
	uint8_t  sectors_per_cluster;
	uint16_t reserved_sectors;
	uint8_t  num_fats;
	uint16_t root_entry_count;
	uint16_t total_sectors_16;
	uint8_t  media;
	uint16_t sectors_per_fat;
	uint16_t sectors_per_track;
	uint16_t heads;
	uint32_t hidden_sectors;
	uint32_t total_sectors_32;
};

struct fat16_dir {
	char     name[8];
	char     ext[3];
	uint8_t  attr;
	uint8_t  reserved[10];
	uint16_t time;
	uint16_t date;
	uint16_t first_cluster;
	uint32_t file_size;
};

#pragma pack()

typedef char assert_bpb_36[(sizeof(struct fat16_bpb) == 36) ? 1 : -1];
typedef char assert_dir_32[(sizeof(struct fat16_dir) == 32) ? 1 : -1];


struct fat16_vol {
	uint8_t  drive;
	uint8_t  spc;
	uint8_t  num_fats;
	uint16_t spf;
	uint32_t fat_lba;
	uint32_t root_lba;
	uint16_t root_sectors;
	uint32_t data_lba;
	uint32_t max_clusters;
	uint16_t cwd_cluster;
	char     cwd_path[128];
};


static inline int
mountfat16(uint8_t drive, struct fat16_vol *v) // ew, you got 16 fats? do you mean 16 fat chins or what?
{	static uint16_t sec[256];
	struct fat16_bpb *bpb;
	/*if (rsectoride(drive, 0, sec) < 0) {return -1;} // your disk is NOT mounted kind sir*/

	int result = rsectoride(drive, 0, sec);

	if (result < 0) {
    	print("IDE mount error: -");

    	static char num[16];
    	itoa((uint32_t)(-result), num);
    	print(num);
    	print("\n");

    	return result;
	}

	bpb = (struct fat16_bpb *)sec;
	if (bpb->bytes_per_sector != 512 || bpb->sectors_per_cluster == 0) {return -1; /*sorry you are NOT mounting. thank you mamacita*/}
	v->drive = drive; // remember which drive (0/1) vol lives on
	v->spc = bpb->sectors_per_cluster; // remember how many sectors make one cluster
	v->fat_lba = bpb->hidden_sectors + bpb->reserved_sectors; // fat16 obv start right after reserved bootsecs
	v->root_lba = v->fat_lba + ((uint32_t)bpb->num_fats * bpb->sectors_per_fat); // '/' starts right after all copies of the fat
	v->root_sectors = ((uint32_t)bpb->root_entry_count * 32 + 511) / 512; // each dir entry is 32B, so total entries * 32 DIVIDED by 512 shows how much sectors / has... oh my god am i actually doing math i hate math
	v->data_lba = v->root_lba + v->root_sectors; // actual file data (from cluster 2) starting right after /
	v->num_fats     = bpb->num_fats;
	v->spf          = bpb->sectors_per_fat;

	uint32_t total_sec = bpb->total_sectors_16 ? bpb->total_sectors_16 : bpb->total_sectors_32;
	uint32_t data_sec = (total_sec > (v->data_lba - bpb->hidden_sectors))
	                    ? (total_sec - (v->data_lba - bpb->hidden_sectors))
	                    : 0;
	v->max_clusters = (data_sec / v->spc) + 2;

	v->cwd_cluster  = 0;
	v->cwd_path[0]  = '/';
	v->cwd_path[1]  = '\0';	
	return 0;
}

static inline void fat16_debug_root(const struct fat16_vol *v)
{
    static uint16_t debug_sec[256];
    char num[11];
    uint32_t n = v->root_lba;
    int i = 0;

    do {
        num[i++] = '0' + (n % 10);
        n /= 10;
    } while (n && i < 10);

    print("root lba: ");

    while (i > 0) {
        printchar(num[--i]);
    }

    print("\n");

    if (rsectoride(v->drive, v->root_lba, debug_sec) == 0) {
        uint8_t *raw = (uint8_t *)debug_sec;

        for (int i = 0; i < 11; i++) {
            printchar(
                raw[i] >= 32 && raw[i] <= 126
                    ? raw[i]
                    : '.'
            );
        }

        print("\n");
    }
}

static inline void
fat16_print_dir_sector(const struct fat16_dir *dir, int *done)
{
	for (int i = 0; i < 16; i++) {
		if ((uint8_t)dir[i].name[0] == 0x00) { *done = 1; return; } // fat guarantees all remaining entries after empty 1st byte r unused, so return NOW
		if ((uint8_t)dir[i].name[0] == 0xE5) { continue; } // deleted file slot
		if ((dir[i].attr & 0x0F) == 0x0F) { continue; } // win95 vfat long filename entry (mcopy writes one of these before actual entry so let's skip this thing to have ocd, thus keeping it clean.)
		if ((dir[i].attr & 0x08)) { continue; } // volume id label

		for (int j = 0; j < 8; j++) {
			if (dir[i].name[j] != ' ') { printchar(dir[i].name[j]); }
		}
		if (dir[i].ext[0] != ' ') {
			printchar('.');
			for (int j = 0; j < 3; j++) {
				if (dir[i].ext[j] != ' ') { printchar(dir[i].ext[j]); }
			}
		}
		if (dir[i].attr & 0x10) { printchar('/'); }
		printchar('\n');
	}
}

// i give up in commenting.
static inline void
fat16_to_83(const char *in, char out[11])
{
	int i = 0;
	int j = 0;

	for (int k = 0; k < 11; k++) {
		out[k] = ' ';
	}

	if (in[0] == '.' && in[1] == '\0') {
		out[0] = '.';
		return;
	}
	if (in[0] == '.' && in[1] == '.' && in[2] == '\0') {
		out[0] = '.';
		out[1] = '.';
		return;
	}

	while (in[i] != '\0' && in[i] != '.' && j < 8) {
		char c = in[i++];
		if (c >= 'a' && c <= 'z') c -= 32;
		out[j++] = c;
	}

	while (in[i] != '\0' && in[i] != '.') {
		i++;
	}

	if (in[i] == '.') {
		i++;
		j = 8;
		while (in[i] != '\0' && j < 11) {
			char c = in[i++];
			if (c >= 'a' && c <= 'z') c -= 32;
			out[j++] = c;
		}
	}
}


static inline int
fat16_match(const struct fat16_dir *d, const char key[11])
{
    for (int i = 0; i < 8; i++) {
        if (d->name[i] != key[i]) return 0;
    }

    for (int i = 0; i < 3; i++) {
        if (d->ext[i] != key[i + 8]) return 0;
    }

    return 1;
}

static inline int
fat16_set_fat(const struct fat16_vol *v, uint16_t cluster, uint16_t val)
{
	static uint16_t fat_sec[256];
	uint32_t offset = cluster / 256;
	uint16_t idx = cluster % 256;

	if (cluster < 2 || cluster >= v->max_clusters) return -1;
	if (rsectoride(v->drive, v->fat_lba + offset, fat_sec) < 0) return -1;
	fat_sec[idx] = val;

	for (uint8_t f = 0; f < v->num_fats; f++) {
		uint32_t lba = v->fat_lba + ((uint32_t)f * v->spf) + offset;
		if (wsectoride(v->drive, lba, fat_sec) < 0) return -1;
	}
	return 0;
}

static inline int
fat16_free_chain(const struct fat16_vol *v, uint16_t start_cluster)
{
	static uint16_t fat_sec[256];
	uint16_t curr = start_cluster;

	while (curr >= 2 && curr < 0xFFF8 && curr < v->max_clusters) {
		if (rsectoride(v->drive, v->fat_lba + (curr / 256), fat_sec) < 0) return -1;
		uint16_t next = fat_sec[curr % 256];
		if (fat16_set_fat(v, curr, 0x0000) < 0) return -1;
		if (next == curr) break;
		curr = next;
	}
	return 0;
}

static inline uint16_t
fat16_alloc_cluster(const struct fat16_vol *v)
{
	static uint16_t fat_sec[256];

	for (uint16_t s = 0; s < v->spf; s++) {
		if (rsectoride(v->drive, v->fat_lba + s, fat_sec) < 0) return 0;
		for (uint16_t i = 0; i < 256; i++) {
			uint32_t cluster = ((uint32_t)s * 256) + i;
			if (cluster < 2) continue;
			if (cluster >= v->max_clusters) return 0;
			if (fat_sec[i] == 0x0000) {
				if (fat16_set_fat(v, (uint16_t)cluster, 0xFFFF) < 0) return 0;
				return (uint16_t)cluster;
			}
		}
	}
	return 0;
}

static inline int
fat16_lookup_in_dir(const struct fat16_vol *v, uint16_t dir_cluster, const char key[11],
                    struct fat16_dir *out_entry, uint32_t *out_lba, int *out_idx)
{
	static uint16_t sec[256];
	static uint16_t fat_sec[256];
	struct fat16_dir *dir;

	if (dir_cluster == 0) {
		for (uint16_t s = 0; s < v->root_sectors; s++) {
			uint32_t lba = v->root_lba + s;
			if (rsectoride(v->drive, lba, sec) < 0) return -1;
			dir = (struct fat16_dir *)sec;
			for (int i = 0; i < 16; i++) {
				uint8_t first = (uint8_t)dir[i].name[0];
				if (first == 0x00) return -2;
				if (first == 0xE5 || (dir[i].attr & 0x0F) == 0x0F || (dir[i].attr & 0x08)) continue;
				if (fat16_match(&dir[i], key)) {
					if (out_entry) *out_entry = dir[i];
					if (out_lba)   *out_lba = lba;
					if (out_idx)   *out_idx = i;
					return 0;
				}
			}
		}
		return -2;
	}

	uint16_t clus = dir_cluster;
	while (clus >= 2 && clus < 0xFFF8) {
		uint32_t base_lba = v->data_lba + ((uint32_t)(clus - 2) * v->spc);
		for (uint8_t k = 0; k < v->spc; k++) {
			uint32_t lba = base_lba + k;
			if (rsectoride(v->drive, lba, sec) < 0) return -1;
			dir = (struct fat16_dir *)sec;
			for (int i = 0; i < 16; i++) {
				uint8_t first = (uint8_t)dir[i].name[0];
				if (first == 0x00) return -2;
				if ((dir[i].attr & 0x0F) == 0x0F || (dir[i].attr & 0x08)) continue;
				if (fat16_match(&dir[i], key)) {
					if (out_entry) *out_entry = dir[i];
					if (out_lba)   *out_lba = lba;
					if (out_idx)   *out_idx = i;
					return 0;
				}
			}
		}
		if (rsectoride(v->drive, v->fat_lba + (clus / 256), fat_sec) < 0) return -1;
		clus = fat_sec[clus % 256];
	}
	return -2;
}

static inline int
fat16_resolve_parent(const struct fat16_vol *v, const char *path,
                     uint16_t *out_parent, char out_key[11])
{
	static char seg[16];
	static char seg_key[11];
	struct fat16_dir entry;
	uint16_t curr = v->cwd_cluster;
	int p = 0;

	if (!path) return -1;

	if (path[0] == '/') {
		curr = 0;
		while (path[p] == '/') p++;
	}
	if (path[p] == '\0') return -1;

	while (1) {
		int len = 0;
		while (path[p] != '\0' && path[p] != '/') {
			if (len < 15) seg[len++] = path[p];
			p++;
		}
		seg[len] = '\0';
		while (path[p] == '/') p++;

		fat16_to_83(seg, seg_key);

		if (path[p] == '\0') {
			*out_parent = curr;
			for (int i = 0; i < 11; i++) out_key[i] = seg_key[i];
			return 0;
		}

		if (seg[0] == '.' && seg[1] == '\0') {
			continue;
		} else if (seg[0] == '.' && seg[1] == '.' && seg[2] == '\0') {
			if (curr != 0) {
				if (fat16_lookup_in_dir(v, curr, seg_key, &entry, 0, 0) < 0) return -2;
				curr = entry.first_cluster;
			}
			continue;
		}

		if (fat16_lookup_in_dir(v, curr, seg_key, &entry, 0, 0) < 0) return -2;
		if (!(entry.attr & 0x10)) return -3;
		curr = entry.first_cluster;
	}
}

static inline int
fat16_find_slot(const struct fat16_vol *v, uint16_t parent_clus, const char key[11],
                int32_t *out_lba, int *out_idx, uint16_t *out_old_cluster, uint8_t *out_old_attr)
{
	static uint16_t sec[256];
	static uint16_t fat_sec[256];
	struct fat16_dir *dir;

	*out_lba = -1;
	*out_idx = -1;
	*out_old_cluster = 0;
	*out_old_attr = 0;

	if (parent_clus == 0) {
		for (uint16_t s = 0; s < v->root_sectors; s++) {
			uint32_t lba = v->root_lba + s;
			if (rsectoride(v->drive, lba, sec) < 0) return -2;
			dir = (struct fat16_dir *)sec;

			for (int i = 0; i < 16; i++) {
				uint8_t first = (uint8_t)dir[i].name[0];
				if (first == 0x00 || first == 0xE5) {
					if (*out_lba == -1) { *out_lba = lba; *out_idx = i; }
					if (first == 0x00) return 0;
					continue;
				}
				if ((dir[i].attr & 0x0F) == 0x0F || (dir[i].attr & 0x08)) continue;
				if (fat16_match(&dir[i], key)) {
					*out_lba = lba;
					*out_idx = i;
					*out_old_cluster = dir[i].first_cluster;
					*out_old_attr = dir[i].attr;
					return 1;
				}
			}
		}
		return (*out_lba == -1) ? -4 : 0;
	}

	uint16_t clus = parent_clus;
	uint16_t last_clus = parent_clus;

	while (clus >= 2 && clus < 0xFFF8) {
		last_clus = clus;
		uint32_t base_lba = v->data_lba + ((uint32_t)(clus - 2) * v->spc);
		for (uint8_t k = 0; k < v->spc; k++) {
			uint32_t lba = base_lba + k;
			if (rsectoride(v->drive, lba, sec) < 0) return -2;
			dir = (struct fat16_dir *)sec;

			for (int i = 0; i < 16; i++) {
				uint8_t first = (uint8_t)dir[i].name[0];
				if (first == 0x00 || first == 0xE5) {
					if (*out_lba == -1) { *out_lba = lba; *out_idx = i; }
					if (first == 0x00) return 0;
					continue;
				}
				if ((dir[i].attr & 0x0F) == 0x0F || (dir[i].attr & 0x08)) continue;
				if (fat16_match(&dir[i], key)) {
					*out_lba = lba;
					*out_idx = i;
					*out_old_cluster = dir[i].first_cluster;
					*out_old_attr = dir[i].attr;
					return 1;
				}
			}
		}
		if (rsectoride(v->drive, v->fat_lba + (clus / 256), fat_sec) < 0) return -2;
		clus = fat_sec[clus % 256];
	}

	if (*out_lba == -1) {
		uint16_t new_dir_clus = fat16_alloc_cluster(v);
		if (new_dir_clus == 0) return -4;
		if (fat16_set_fat(v, last_clus, new_dir_clus) < 0) {
			fat16_set_fat(v, new_dir_clus, 0x0000);
			return -4;
		}

		uint32_t new_base = v->data_lba + ((uint32_t)(new_dir_clus - 2) * v->spc);
		for (int b = 0; b < 256; b++) sec[b] = 0;
		for (uint8_t k = 0; k < v->spc; k++) {
			if (wsectoride(v->drive, new_base + k, sec) < 0) return -4;
		}
		*out_lba = new_base;
		*out_idx = 0;
	}
	return 0;
}


static inline int
listfat16(const struct fat16_vol *v, const char *path) // for once in a lifetime, micro ide, this is NOT GCC STOP GIVING ME ERRORS
{
	static uint16_t sec[256];
	static uint16_t fat_sec[256];
	uint16_t target_clus = v->cwd_cluster;
	int done = 0;

	if (path && path[0] != '\0') {
		if (path[0] == '/' && path[1] == '\0') {
			target_clus = 0;
		} else {
			uint16_t parent;
			static char key[11];
			struct fat16_dir entry;

			if (fat16_resolve_parent(v, path, &parent, key) < 0) return -1;
			if (key[0] == '.' && key[1] == ' ') {
				target_clus = parent;
			} else if (key[0] == '.' && key[1] == '.' && key[2] == ' ') {
				if (parent == 0) {
					target_clus = 0;
				} else {
					if (fat16_lookup_in_dir(v, parent, key, &entry, 0, 0) < 0) return -2;
					target_clus = entry.first_cluster;
				}
			} else {
				if (fat16_lookup_in_dir(v, parent, key, &entry, 0, 0) < 0) return -2;
				if (!(entry.attr & 0x10)) return -3;
				target_clus = entry.first_cluster;
			}
		}
	}

	if (target_clus == 0) {
		for (uint16_t s = 0; s < v->root_sectors && !done; s++) {
			if (rsectoride(v->drive, v->root_lba + s, sec) < 0) { return -4; }
			fat16_print_dir_sector((struct fat16_dir *)sec, &done);
		}
		return 0;
	}

	uint16_t clus = target_clus;
	while (clus >= 2 && clus < 0xFFF8 && !done) {
		uint32_t base_lba = v->data_lba + ((uint32_t)(clus - 2) * v->spc);
		for (uint8_t k = 0; k < v->spc && !done; k++) {
			if (rsectoride(v->drive, base_lba + k, sec) < 0) { return -4; }
			fat16_print_dir_sector((struct fat16_dir *)sec, &done);
		}
		if (rsectoride(v->drive, v->fat_lba + (clus / 256), fat_sec) < 0) { return -4; }
		clus = fat_sec[clus % 256];
	}
	return 0;
}


static inline int32_t
readfat16(const struct fat16_vol *v, const char *path, uint8_t *dst, uint32_t max_bytes)
{
	static uint16_t sec[256];
	static uint16_t fat_sec[256];
	static char key[11];
	struct fat16_dir entry;
	uint16_t parent = 0;

	if (fat16_resolve_parent(v, path, &parent, key) < 0) return -2;
	if (key[0] == '.') return -4;
	if (fat16_lookup_in_dir(v, parent, key, &entry, 0, 0) < 0) return -3;
	if (entry.attr & 0x10) return -4;

	uint16_t cluster = entry.first_cluster;
	uint32_t rem = entry.file_size;
	uint32_t total = 0;

	if (rem == 0 || max_bytes == 0) return 0;
	if (rem > max_bytes) rem = max_bytes;

	while (cluster >= 2 && cluster < 0xFFF8 && rem > 0) {
		uint32_t lba = v->data_lba + ((uint32_t)(cluster - 2) * v->spc);

		for (uint8_t k = 0; k < v->spc && rem > 0; k++) {
			uint16_t n = (rem < 512) ? (uint16_t)rem : 512;
			if (rsectoride(v->drive, lba + k, sec) < 0) return -5;
			uint8_t *src = (uint8_t *)sec;
			for (uint16_t b = 0; b < n; b++) dst[total + b] = src[b];
			total += n;
			rem -= n;
		}

		if (rsectoride(v->drive, v->fat_lba + (cluster / 256), fat_sec) < 0) return -6;
		cluster = fat_sec[cluster % 256];
	}

	return (int32_t)total;
}


static inline const char *
pwdfat16(const struct fat16_vol *v)
{
    return v->cwd_path;
}

static inline int32_t
wfat16(const struct fat16_vol *v, const char *path, const uint8_t *src, uint32_t len)
{
	static uint16_t sec[256];
	static char key[11];
	struct fat16_dir *dir;
	uint16_t parent_clus = 0;
	int32_t target_lba = -1;
	int target_idx = -1;
	uint16_t old_cluster = 0;
	uint8_t old_attr = 0;

	if (fat16_resolve_parent(v, path, &parent_clus, key) < 0) return -1;
	if (key[0] == '.') return -1;

	int found = fat16_find_slot(v, parent_clus, key, &target_lba, &target_idx, &old_cluster, &old_attr);
	if (found < 0) return found;
	if (found == 1 && (old_attr & 0x10)) return -3;

	uint16_t first_cluster = 0;
	uint16_t prev_cluster = 0;
	uint32_t written = 0;

	while (written < len) {
		uint16_t clus = fat16_alloc_cluster(v);
		if (clus == 0) {
			if (first_cluster >= 2) fat16_free_chain(v, first_cluster);
			return -6;
		}

		if (first_cluster == 0) first_cluster = clus;
		if (prev_cluster != 0) {
			if (fat16_set_fat(v, prev_cluster, clus) < 0) {
				fat16_free_chain(v, first_cluster);
				return -7;
			}
		}
		prev_cluster = clus;

		uint32_t data_lba = v->data_lba + ((uint32_t)(clus - 2) * v->spc);
		for (uint8_t k = 0; k < v->spc; k++) {
			uint8_t *buf = (uint8_t *)sec;
			for (uint16_t b = 0; b < 512; b++) {
				buf[b] = (written < len) ? src[written++] : 0;
			}
			if (wsectoride(v->drive, data_lba + k, sec) < 0) {
				fat16_free_chain(v, first_cluster);
				return -8;
			}
		}
	}

	if (rsectoride(v->drive, target_lba, sec) < 0) {
		if (first_cluster >= 2) fat16_free_chain(v, first_cluster);
		return -9;
	}
	dir = (struct fat16_dir *)sec;

	for (int k = 0; k < 8; k++) dir[target_idx].name[k] = key[k];
	for (int k = 0; k < 3; k++) dir[target_idx].ext[k] = key[k + 8];
	dir[target_idx].attr = 0x20;
	for (int k = 0; k < 10; k++) dir[target_idx].reserved[k] = 0;
	dir[target_idx].time = 0;
	dir[target_idx].date = 0x0021;
	dir[target_idx].first_cluster = first_cluster;
	dir[target_idx].file_size = len;

	if (wsectoride(v->drive, target_lba, sec) < 0) {
		if (first_cluster >= 2) fat16_free_chain(v, first_cluster);
		return -10;
	}

	if (old_cluster >= 2) {
		if (fat16_free_chain(v, old_cluster) < 0) return -5;
	}

	return (int32_t)written;
}

static inline int
rmfat16(const struct fat16_vol *v, const char *path)
{
	static uint16_t sec[256];
	static char key[11];
	struct fat16_dir entry;
	uint16_t parent = 0;
	uint32_t lba = 0;
	int idx = 0;

	if (fat16_resolve_parent(v, path, &parent, key) < 0) return -1;
	if (key[0] == '.') return -1;
	if (fat16_lookup_in_dir(v, parent, key, &entry, &lba, &idx) < 0) return -2;
	if (entry.attr & 0x10) return -3;

	if (entry.first_cluster >= 2) {
		if (fat16_free_chain(v, entry.first_cluster) < 0) return -4;
	}

	if (rsectoride(v->drive, lba, sec) < 0) return -5;
	struct fat16_dir *dir = (struct fat16_dir *)sec;
	dir[idx].name[0] = (char)0xE5;
	if (wsectoride(v->drive, lba, sec) < 0) return -6;

	return 0;
}

static inline int
mkdirfat16(const struct fat16_vol *v, const char *path)
{
	static uint16_t sec[256];
	static char key[11];
	struct fat16_dir *dir;
	uint16_t parent_clus = 0;
	int32_t target_lba = -1;
	int target_idx = -1;
	uint16_t old_cluster = 0;
	uint8_t old_attr = 0;

	if (fat16_resolve_parent(v, path, &parent_clus, key) < 0) return -1;
	if (key[0] == '.') return -1;

	int found = fat16_find_slot(v, parent_clus, key, &target_lba, &target_idx, &old_cluster, &old_attr);
	if (found < 0) return found;
	if (found == 1) return -3;

	uint16_t clus = fat16_alloc_cluster(v);
	if (clus == 0) return -5;

	uint32_t data_lba = v->data_lba + ((uint32_t)(clus - 2) * v->spc);
	for (uint8_t k = 0; k < v->spc; k++) {
		for (int b = 0; b < 256; b++) sec[b] = 0;

		if (k == 0) {
			dir = (struct fat16_dir *)sec;

			for (int m = 0; m < 8; m++) dir[0].name[m] = (m == 0) ? '.' : ' ';
			for (int m = 0; m < 3; m++) dir[0].ext[m] = ' ';
			dir[0].attr = 0x10;
			dir[0].date = 0x0021;
			dir[0].first_cluster = clus;

			for (int m = 0; m < 8; m++) dir[1].name[m] = (m < 2) ? '.' : ' ';
			for (int m = 0; m < 3; m++) dir[1].ext[m] = ' ';
			dir[1].attr = 0x10;
			dir[1].date = 0x0021;
			dir[1].first_cluster = parent_clus;
		}

		if (wsectoride(v->drive, data_lba + k, sec) < 0) {
			fat16_free_chain(v, clus);
			return -6;
		}
	}

	if (rsectoride(v->drive, target_lba, sec) < 0) {
		fat16_free_chain(v, clus);
		return -7;
	}
	dir = (struct fat16_dir *)sec;

	for (int k = 0; k < 8; k++) dir[target_idx].name[k] = key[k];
	for (int k = 0; k < 3; k++) dir[target_idx].ext[k] = key[k + 8];
	dir[target_idx].attr = 0x10;
	for (int k = 0; k < 10; k++) dir[target_idx].reserved[k] = 0;
	dir[target_idx].time = 0;
	dir[target_idx].date = 0x0021;
	dir[target_idx].first_cluster = clus;
	dir[target_idx].file_size = 0;

	if (wsectoride(v->drive, target_lba, sec) < 0) {
		fat16_free_chain(v, clus);
		return -8;
	}
	return 0;
}

static inline int
cdfat16(struct fat16_vol *v, const char *path)
{
	static char seg[16];
	static char key[11];
	struct fat16_dir entry;
	uint16_t curr = v->cwd_cluster;
	char new_path[128];
	int p = 0;

	if (!path || path[0] == '\0') return 0;

	for (int i = 0; i < 128; i++) {
		new_path[i] = v->cwd_path[i];
		if (v->cwd_path[i] == '\0') break;
	}

	if (path[0] == '/') {
		curr = 0;
		new_path[0] = '/';
		new_path[1] = '\0';
		while (path[p] == '/') p++;
	}

	while (path[p] != '\0') {
		int len = 0;
		while (path[p] != '\0' && path[p] != '/') {
			if (len < 15) seg[len++] = path[p];
			p++;
		}
		seg[len] = '\0';
		while (path[p] == '/') p++;

		fat16_to_83(seg, key);

		if (seg[0] == '.' && seg[1] == '\0') {
			continue;
		} else if (seg[0] == '.' && seg[1] == '.' && seg[2] == '\0') {
			if (curr != 0) {
				if (fat16_lookup_in_dir(v, curr, key, &entry, 0, 0) < 0) return -1;
				curr = entry.first_cluster;

				int end = 0;
				while (new_path[end] != '\0') end++;
				while (end > 1 && new_path[end - 1] != '/') end--;
				if (end > 1) end--;
				new_path[end] = '\0';
			}
		} else {
			if (fat16_lookup_in_dir(v, curr, key, &entry, 0, 0) < 0) return -2;
			if (!(entry.attr & 0x10)) return -3;
			curr = entry.first_cluster;

			int end = 0;
			while (new_path[end] != '\0') end++;
			if (end > 1 && end < 126) new_path[end++] = '/';
			for (int k = 0; seg[k] != '\0' && end < 127; k++) {
				char c = seg[k];
				if (c >= 'a' && c <= 'z') c -= 32;
				new_path[end++] = c;
			}
			new_path[end] = '\0';
		}
	}

	v->cwd_cluster = curr;
	for (int i = 0; i < 128; i++) {
		v->cwd_path[i] = new_path[i];
		if (new_path[i] == '\0') break;
	}
	return 0;
}

static inline uint16_t
sysfat16_buf_dir_sector(const struct fat16_dir *dir, char *dst, uint16_t max, uint16_t pos, int *done)
{
	for (int i = 0; i < 16; i++) {
		if ((uint8_t)dir[i].name[0] == 0x00) { *done = 1; break; }
		if ((uint8_t)dir[i].name[0] == 0xE5) continue;
		if ((dir[i].attr & 0x0F) == 0x0F || (dir[i].attr & 0x08)) continue;

		for (int j = 0; j < 8; j++) {
			if (dir[i].name[j] != ' ' && pos + 1 < max) dst[pos++] = dir[i].name[j];
		}
		if (dir[i].ext[0] != ' ') {
			if (pos + 1 < max) dst[pos++] = '.';
			for (int j = 0; j < 3; j++) {
				if (dir[i].ext[j] != ' ' && pos + 1 < max) dst[pos++] = dir[i].ext[j];
			}
		}
		if ((dir[i].attr & 0x10) && pos + 1 < max) dst[pos++] = '/';
		if (pos + 1 < max) dst[pos++] = '\n';
	}
	return pos;
}

static inline int32_t
syslistfat16(const struct fat16_vol *v, const char *path, char *dst, uint16_t max)
{
	static uint16_t sec[256];
	static uint16_t fat_sec[256];
	uint16_t target_clus = v->cwd_cluster;
	uint16_t pos = 0;
	int done = 0;

	if (max == 0) return 0;

	if (path && path[0] != '\0') {
		if (path[0] == '/' && path[1] == '\0') {
			target_clus = 0;
		} else {
			uint16_t parent;
			static char key[11];
			struct fat16_dir entry;

			if (fat16_resolve_parent(v, path, &parent, key) < 0) return -1;
			if (key[0] == '.' && key[1] == ' ') {
				target_clus = parent;
			} else if (key[0] == '.' && key[1] == '.' && key[2] == ' ') {
				if (parent == 0) {
					target_clus = 0;
				} else {
					if (fat16_lookup_in_dir(v, parent, key, &entry, (uint32_t *)0, (int *)0) < 0) return -2;
					target_clus = entry.first_cluster;
				}
			} else {
				if (fat16_lookup_in_dir(v, parent, key, &entry, (uint32_t *)0, (int *)0) < 0) return -2;
				if (!(entry.attr & 0x10)) return -3;
				target_clus = entry.first_cluster;
			}
		}
	}

	if (target_clus == 0) {
		for (uint16_t s = 0; s < v->root_sectors && !done; s++) {
			if (rsectoride(v->drive, v->root_lba + s, sec) < 0) return -4;
			pos = sysfat16_buf_dir_sector((struct fat16_dir *)sec, dst, max, pos, &done);
		}
		dst[pos] = '\0';
		return (int32_t)pos;
	}

	uint16_t clus = target_clus;
	while (clus >= 2 && clus < 0xFFF8 && !done) {
		uint32_t base_lba = v->data_lba + ((uint32_t)(clus - 2) * v->spc);
		for (uint8_t k = 0; k < v->spc && !done; k++) {
			if (rsectoride(v->drive, base_lba + k, sec) < 0) return -4;
			pos = sysfat16_buf_dir_sector((struct fat16_dir *)sec, dst, max, pos, &done);
		}
		if (rsectoride(v->drive, v->fat_lba + (clus / 256), fat_sec) < 0) return -4;
		clus = fat_sec[clus % 256];
	}
	dst[pos] = '\0';
	return (int32_t)pos;
}

#endif
