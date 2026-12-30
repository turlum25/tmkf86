/*
tmkf86
requirements
- open watcom v2
- nasm
- bash/zsh
- computer
- brain
- x86/64 cpu or gcc thing
- yes
*/

char sector_buf[512];

#include "../lib/vga/print.h"
#include "../lib/vga/keyboard.h"

#include "../lib/disk/ide/ide.h"

#include "../lib/string/string.h"


#include "../lib/fs/fat16/fat16.h"

#include "kinit.h"

struct fat16_vol vol;



void kmain(void) {
	

	init();

	print("\n");

	print("test(0):read ide(sector0) at lba1 drive0: "); rsectoride(0, 0, (uint16_t *)sector_buf);
	print((char *)sector_buf);
	print("\n");
	if (mountfat16(0, &vol) < 0) {
		print("mount fail\n");
		print("since we don't have a filesystem now, there is nothing you can do");
	} else {
		/*listfat16(&vol, "/");
		print("\n");*/

		run(&vol, "/BIN/SH", "foo bar 123");
	}

	for (;;) {
		/*print("] ");
		input(buff, 256);
		print(buff);
		print("\n");*/
	}
}
