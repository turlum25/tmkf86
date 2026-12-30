#ifndef PRINT_H
#define PRINT_H 

#include "../inoutb.h"
static inline 
void 
printstuffinbios(char c) 
{ // literally boot and entry .asm's print (without the lodsb)
    _asm {
        mov ah, 0x0e
        mov al, c
        xor bx, bx
        push bp
        int 0x10
        pop bp
    } // OH MY GOD! OPEN WATCOM IS MY FUCKING DREAM
    return;
}
static inline 
void 
printchar(char c) 
{ 
    if (c == '\b') {
       	printstuffinbios('\b');
        printstuffinbios(' ');
        printstuffinbios('\b');
        return;
    }	
    else if (c == '\n') {
    	printstuffinbios('\r');
    	printstuffinbios('\n'); // not even pasting my purposefully long functions... what is wrong with me? whatever, i gotta live with it.	
								// and somehow we're both \r and then suddenly doing what i told it to do. peak

		return;                 // finally								 
    }
    printstuffinbios(c);
}



// static inline vgaptr = 0; shit, gotta get used to 16 bit stuff.

static inline
void
print(const char *t)
{
	for(int i=0; t[i] != '\0'; i++) {
		printchar(t[i]);
	}
	return;
}

static inline
void
printhex(unsigned int val)
{
    const char hex_chars[] = "0123456789ABCDEF";
    print("0x");

    for (int i = 12; i >= 0; i -= 4) {
        printchar(hex_chars[(val >> i) & 0x0F]);
    }
}


#endif
