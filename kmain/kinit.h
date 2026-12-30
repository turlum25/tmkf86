#ifndef KINIT_H
#define KINIT_H

#include "../lib/vga/print.h"
#include "../lib/version.h"
#include "../lib/string/string.h"
#include "../lib/bin/proc/ivt/ivt.h"
#include "../lib/mem/mem.h"
#include "../lib/bin/proc/proc.h"
#include "../lib/bin/proc/sysc/sysc.h"

void ok(void) {
	static char file_buf[256];
	int len = readfat16(&vol, "HELLO.TXT", (uint8_t *)file_buf, 255);
	if (len >= 0) {
		file_buf[len] = '\0';
		print(file_buf);
	} else {
		static char num_buf[16];
		print("read fail: returned -");
		itoa((uint32_t)(-len), num_buf);
		print(num_buf);
		print("\n");
	}

}

static inline void
fatass_debugging(struct fat16_vol *vol)
{
	static char buf[64];

	print("such skinny! eat some food for god's sake\n");

	mkdirfat16(vol, "/etc");
	wfat16(vol, "/etc/hostname", (const uint8_t *)"tmkf86\n", 7);

	cdfat16(vol, "/etc");
	print("pwd: ");
	print(pwdfat16(vol));
	print("\n");

	listfat16(vol, "");

	int32_t n = readfat16(vol, "hostname", (uint8_t *)buf, sizeof(buf) - 1);
	if (n > 0) {
		buf[n] = '\0';
		print("read: ");
		print(buf);
	}

	rmfat16(vol, "hostname");
	cdfat16(vol, "..");

	print("back at: ");
	print(pwdfat16(vol));
	print("\n");
	listfat16(vol, "");

	print("STOP YOURE GONNA BREAK THE FLOOR YOU'RE TOO FAT\n");
}

static inline int16_t
run(struct fat16_vol *v, const char *path, const char *args)
{
	int pid = exec_task(v, path, args, EXEC_SPAWN);
	if (pid <= 0) {
		static char ebuf[16];
		print("exec err: -");
		itoa((uint32_t)(-pid), ebuf);
		print(ebuf);
		print("\n");
		return -1;
	}

	int16_t code = 0;
	while (reap(pid, &code) == 0) {
		_asm { hlt }
	}

	static char cbuf[16];
	print("exit code: ");
	itoa((uint32_t)code, cbuf);
	print(cbuf);
	print("\n");
	return code;
}


void
init()
{
	static char ram_buf[16];

	print(sysname);
	print(":");
	print(sysver);
	print("\ninitialising ivt...");
	if (!ivtinit()) { print("fail\n"); }
	else { print("ok\n"); }

	print("initialising syscalls...");
	if (!sysinit()) { print("fail\n"); }
	else { print("ok\n"); }

	_asm {
		in al, 0x60
		mov al, 0xAE
		out 0x64, al
	}

	print("initialising scheduler...");
	if (!tinit()) { print("fail\n"); }
	else { print("ok\n"); }

	print("ram: ");
	itoa((uint32_t)usedmem(), ram_buf);
	print(ram_buf);
	print("KB/");
	itoa((uint32_t)usablemem(), ram_buf);
	print(ram_buf);
	print("KB (usable)\n");

	print("waiting for kernel to do something\n");
	return;
}


#endif
