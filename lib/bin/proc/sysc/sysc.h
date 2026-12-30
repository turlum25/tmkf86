#ifndef SYSC_H
#define SYSC_H

#include <stdint.h>
#include "../../../mem/mem.h"
#include "../../../vga/print.h"
#include "../../../vga/keyboard.h"
#include "../../../fs/fat16/fat16.h"
#include "../../../version.h"
#include "../ivt/ivt.h"
#include "../proc.h"

extern struct fat16_vol vol;

#define SYS_EXIT         1
#define SYS_READ         3
#define SYS_WRITE        4
#define SYS_OPEN         5
#define SYS_CLOSE        6
#define SYS_WAIT         7
#define SYS_UNLINK      10
#define SYS_EXEC        11
#define SYS_CHDIR       12
#define SYS_GETPID      20
#define SYS_SETUID      23
#define SYS_GETUID      24
#define SYS_MKDIR       39
#define SYS_SETGID      46
#define SYS_GETGID      47
#define SYS_UNAME       57
#define SYS_SETHOSTNAME 74
#define SYS_UPTIME      99
#define SYS_GETDENTS   141
#define SYS_GETCWD     183

int whoopsyoursyscallisnonexistentsoenjoythisunusuallylongintegerwithaoneplusonesimplelevelnumber = -1;

#define O_RDONLY 0x00
#define O_WRONLY 0x01
#define O_RDWR   0x02
#define O_CREAT  0x40

struct utsname {
	char osname[16];
	char nodename[16];
	char release[16];
	char version[16];
	char machine[16];
};

static inline int16_t
sys_open(const char *path, uint16_t flags)
{
	static char key[11];
	struct fat16_dir entry;
	uint16_t parent = 0;

	if (!path || path[0] == '\0') return -1;
	if (fat16_resolve_parent(&vol, path, &parent, key) < 0) return -1;
	if (key[0] == '.') return -1;

	int found = fat16_lookup_in_dir(&vol, parent, key, &entry, (uint32_t *)0, (int *)0);
	if (found == 0) {
		if (entry.attr & 0x10) return -1;
	} else {
		if (!(flags & O_CREAT)) return -1;
		if (wfat16(&vol, path, (const uint8_t *)"", 0) < 0) return -1;
	}

	struct fdesc *tfds = tasks[curtask].fds;
	for (int i = 0; i < MAXFD; i++) {
		if (!tfds[i].used) {
			tfds[i].used = 1;
			tfds[i].off  = 0;
			int j = 0;
			for (; path[j] != '\0' && j < 63; j++) {
				tfds[i].path[j] = path[j];
			}
			tfds[i].path[j] = '\0';
			return (int16_t)(i + 3);
		}
	}
	return -1;
}

static inline int16_t
sys_close(uint16_t fd)
{
	if (fd < 3 || fd >= 3 + MAXFD) return -1;
	int idx = (int)fd - 3;
	struct fdesc *tfds = tasks[curtask].fds;
	if (!tfds[idx].used) return -1;
	tfds[idx].used = 0;
	tfds[idx].off  = 0;
	return 0;
}

static inline int16_t
sys_read(uint16_t fd, uint16_t uds, uint16_t buf, uint16_t len)
{
	static char kbuf[512];

	if (fd == 0) {
		if (len == 0) return 0;
		uint16_t max = (len < sizeof(kbuf)) ? len : (uint16_t)sizeof(kbuf);
		uint16_t n = input(kbuf, max);
		if (n > 0) fmemcpy(uds, buf, kbuf, n);
		return (int16_t)n;
	}


	if (fd < 3 || fd >= 3 + MAXFD) return -1;
	int idx = (int)fd - 3;
	struct fdesc *tfds = tasks[curtask].fds;
	if (!tfds[idx].used) return -1;

	uint32_t need = tfds[idx].off + (uint32_t)len;
	if (need > sizeof(kbuf)) need = sizeof(kbuf);

	int32_t total = readfat16(&vol, tfds[idx].path, (uint8_t *)kbuf, need);
	if (total < 0) return -1;
	if ((uint32_t)total <= tfds[idx].off) return 0;

	uint16_t avail = (uint16_t)((uint32_t)total - tfds[idx].off);
	if (avail > len) avail = len;

	fmemcpy(uds, buf, kbuf + tfds[idx].off, avail);
	tfds[idx].off += avail;
	return (int16_t)avail;
}

static inline int16_t
sys_write(uint16_t fd, uint16_t uds, uint16_t buf, uint16_t len)
{
	static uint8_t kbuf[512];

	if (fd == 1 || fd == 2) {
		for (uint16_t i = 0; i < len; i++) {
			char c;
			_asm {
				push es
				mov ax, uds
				mov es, ax
				mov si, buf
				add si, i
				mov al, [es:si]
				mov c, al
				pop es
			}
			printchar(c);
		}
		return (int16_t)len;
	}

	if (fd < 3 || fd >= 3 + MAXFD) return -1;
	int idx = (int)fd - 3;
	struct fdesc *tfds = tasks[curtask].fds;
	if (!tfds[idx].used) return -1;

	uint16_t n = (len < sizeof(kbuf)) ? len : (uint16_t)sizeof(kbuf);
	fcpin(kbuf, uds, buf, n);

	int32_t w = wfat16(&vol, tfds[idx].path, kbuf, n);
	if (w < 0) return -1;
	tfds[idx].off += (uint32_t)w;
	return (int16_t)w;
}

int16_t
syshdl(uint16_t num, uint16_t a1, uint16_t a2, uint16_t a3)
{
	uint16_t uds = tasks[curtask].seg;
	static char kpath[64];

	switch (num) {
        case SYS_EXIT:
			tasks[curtask].code  = (int16_t)a1;
			tasks[curtask].state = TZOMBIE;
			if (tasks[tasks[curtask].parent].state == TWAIT) {
				tasks[tasks[curtask].parent].state = TREADY;
			}
			_asm { int 0x1C }
			return 0;

		case SYS_READ:
			return sys_read(a1, uds, a2, a3);

		case SYS_WRITE:
			return sys_write(a1, uds, a2, a3);

		case SYS_OPEN:
			fstrin(kpath, uds, a1, sizeof(kpath));
			return sys_open(kpath, a2);

		case SYS_CLOSE:
			return sys_close(a1);

		case SYS_WAIT:
			while (1) {
				int has_child = 0;
				for (int i = 1; i < MAXTASK; i++) {
					if (tasks[i].parent == curtask && tasks[i].state != TUNUSED) {
						has_child = 1;
						if (tasks[i].state == TZOMBIE) {
							if (a1 != 0) fpoke(uds, a1, (uint16_t)tasks[i].code);
							tasks[i].state = TUNUSED;
							return (int16_t)i;
						}
					}
				}
				if (!has_child) return -1;
				tasks[curtask].state = TWAIT;
				_asm { int 0x1C }
			}

		case SYS_UNLINK:
			fstrin(kpath, uds, a1, sizeof(kpath));
			return (int16_t)rmfat16(&vol, kpath);

		case SYS_EXEC: {
			static char kargs[126];
			fstrin(kpath, uds, a1, sizeof(kpath));
			if (a2 != 0) fstrin(kargs, uds, a2, sizeof(kargs));
			else kargs[0] = '\0';

			int rc = exec_task(&vol, kpath, kargs, a3);
			if (rc < 0) return -1;

			if (a3 == EXEC_REPLACE && curtask > 0) {
				_asm {
					cli
				}
				sch_ss = tasks[curtask].ss;
				sch_sp = tasks[curtask].sp;
				_asm {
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
			return (int16_t)rc;
		}

		case SYS_CHDIR:
			fstrin(kpath, uds, a1, sizeof(kpath));
			return (int16_t)cdfat16(&vol, kpath);

		case SYS_GETPID:
			return (int16_t)curtask;

		case SYS_MKDIR:
			fstrin(kpath, uds, a1, sizeof(kpath));
			return (int16_t)mkdirfat16(&vol, kpath);

		case SYS_GETDENTS: {
			static char klist[512];
			if (a1 != 0) fstrin(kpath, uds, a1, sizeof(kpath));
			else kpath[0] = '\0';

			uint16_t lim = (a3 < sizeof(klist)) ? a3 : (uint16_t)sizeof(klist);
			int32_t n = syslistfat16(&vol, kpath, klist, lim);
			if (n < 0) return -1;
			if (a3 > 0) fmemcpy(uds, a2, klist, (uint16_t)n + 1);
			return (int16_t)n;
		}

		case SYS_GETCWD: {
			const char *p = pwdfat16(&vol);
			uint16_t len = 0;
			while (p[len] != '\0' && len + 1 < a2) len++;
			if (a2 > 0) fmemcpy(uds, a1, p, len + 1);
			return (int16_t)len;
		}

        case SYS_SETUID:
			if (tasks[curtask].uid != 0 && tasks[curtask].uid != a1) return -1;
			tasks[curtask].uid = a1;
			return 0;

		case SYS_GETUID:
			return (int16_t)tasks[curtask].uid;

		case SYS_SETGID:
			if (tasks[curtask].uid != 0 && tasks[curtask].gid != a1) return -1;
			tasks[curtask].gid = a1;
			return 0;

		case SYS_GETGID:
			return (int16_t)tasks[curtask].gid;

		case SYS_UNAME: {
			static struct utsname u;
			static char hbuf[16];
			const char *sn = sysname;
			const char *sv = sysver;
			int32_t n;
			int i;

			if (a1 == 0) return -1;

			for (i = 0; i < 15 && sn[i]; i++) u.osname[i] = sn[i];
			u.osname[i] = '\0';

			for (i = 0; i < 15 && sn[i]; i++) u.nodename[i] = sn[i];
			u.nodename[i] = '\0';

			for (i = 0; i < 15 && sv[i]; i++) u.release[i] = sv[i];
			u.release[i] = '\0';

			u.version[0] = '#'; u.version[1] = '1'; u.version[2] = '\0';
			u.machine[0] = 'i'; u.machine[1] = '8'; u.machine[2] = '0';
			u.machine[3] = '8'; u.machine[4] = '6'; u.machine[5] = '\0';

			n = readfat16(&vol, "/etc/hostname", (uint8_t *)hbuf, sizeof(hbuf) - 1);
			if (n > 0) {
				for (i = 0; i < n && hbuf[i] != '\r' && hbuf[i] != '\n' && hbuf[i] != '\0'; i++) {
					u.nodename[i] = hbuf[i];
				}
				u.nodename[i] = '\0';
			}

			fmemcpy(uds, a1, &u, sizeof(u));
			return 0;
		}

		case SYS_SETHOSTNAME: {
			static char hbuf[17];
			uint16_t len = (a2 < 15) ? a2 : 15;
			if (a1 == 0) return -1;
			fcpin((uint8_t *)hbuf, uds, a1, len);
			hbuf[len] = '\n';
			if (wfat16(&vol, "/etc/hostname", (const uint8_t *)hbuf, len + 1) < 0) return -1;
			return 0;
		}

		case SYS_UPTIME: {
			uint32_t __far *bda_ticks = (uint32_t __far *)0x0040006CUL;
			uint32_t secs = (*bda_ticks * 10UL) / 182UL;
			return (int16_t)(secs & 0x7FFF);
		}

		default:
			return whoopsyoursyscallisnonexistentsoenjoythisunusuallylongintegerwithaoneplusonesimplelevelnumber;
	}
}

static uint8_t boot_tmp_stack[64];
static uint16_t tmp_ss = 0;
static uint16_t tmp_sp = 0;
static uint16_t tmp_ax = 0;
static uint16_t tmp_dx = 0;
static uint16_t tmp_bx = 0;
static uint16_t tmp_cx = 0;

static uint16_t __cdecl
sys_enter_kstack(uint16_t uss, uint16_t usp)
{
	tasks[curtask].user_ss = uss;
	tasks[curtask].user_sp = usp;
	return (uint16_t)(uintptr_t)(tasks[curtask].kstack + sizeof(tasks[curtask].kstack));
}

static void __cdecl
sys_leave_kstack(void)
{
	tmp_ss = tasks[curtask].user_ss;
	tmp_sp = tasks[curtask].user_sp;
}

void __declspec(naked)
isrsys(void)
{
	_asm {
		push bx
		push bp
		push di
		push si
		push es
		push ds

		xor di, di
		mov es, di
		mov di, 0x03FC
		mov di, [es:di]
		mov ds, di
		mov es, di

		mov tmp_ss, ss
		mov tmp_sp, sp
		mov tmp_ax, ax
		mov tmp_dx, dx
		mov tmp_bx, bx
		mov tmp_cx, cx

		mov ss, di
		lea sp, boot_tmp_stack + 64

		push tmp_sp
		push tmp_ss
		call sys_enter_kstack
		add sp, 4

		mov ss, di
		mov sp, ax

		mov ax, tmp_ax
		mov dx, tmp_bx
		mov bx, tmp_cx
		mov cx, tmp_dx
		sti

		call syshdl

		cli
		mov tmp_ax, ax

		call sys_leave_kstack

		mov ss, tmp_ss
		mov sp, tmp_sp
		mov ax, tmp_ax

		pop ds
		pop es
		pop si
		pop di
		pop bp
		pop bx
		iret
	}
}

static inline int
sysinit(void)
{
	ivthook(0x80, isrsys);
    return 1;
}

#endif
