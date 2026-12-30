/*please dont use this in 32 bit+gcc shit or be turned to shit*/
#ifndef IDE_H
#define IDE_H

#include "../../inoutb.h"
#include <stdint.h>

// r is read
// w is write

// 0x1f0 r/w sector w/ inpw(0x1f0) OR outpw(0x1f0, something)
// 0x1f1 err regist if bit 0 of status is set
// 0x1f2 num of sector to r/w (1-255; 0=256)
// 0x1f3 LBA low  (bits 0..7)
// 0x1f4 LBA mid  (bits 8..15)
// 0x1f5 LBA high (bits 16..23)
// 0x1f6 drive/head: 0xE0 | (drive << 4) | ((lba >> 24) & 0x0F)
// 0x1f7 status (r): 0x80=bsy, 0x40=drdy, 0x08=drq, 0x20=df, 0x01=err | cmd (w): 0x20=read, 0x30=write, 0xE7=flush
// 0x3f6 alt status (r x4 = 400ns delay)
// FUCKING
// this took me way too long to type. its 2 am


#define IDE_POLL_LIMIT 1000000UL

static inline int
rsectoride(uint8_t drive, uint32_t lba, uint16_t *buf)
{
    uint8_t status;
    unsigned long timeout = 1000000UL;

    if (!buf || drive > 1 || lba > 0x0FFFFFFFUL) {return -3;}

    outp(0x1F6, 0xE0 | ((drive & 1) << 4) | ((lba >> 24) & 0x0F));
    inp(0x3F6); inp(0x3F6); inp(0x3F6); inp(0x3F6); // more! more! more! stability!

    for (;;) {
        status = inp(0x3F6);

        if (status == 0xff) {return -99;}    /*whoops! not mounted*/

        if (!(status & 0x80)) {
            if (status & 0x21) {return -1;}
            break;
        }

        if (timeout == 0) {return -20;}
        timeout--;
    }

    outp(0x1F2, 1);
    outp(0x1F3, (uint8_t)(lba & 0xFF));
    outp(0x1F4, (uint8_t)((lba >> 8) & 0xFF));
    outp(0x1F5, (uint8_t)((lba >> 16) & 0xFF));

    outp(0x1F7, 0x20); // dear ide: i want to touch you to get those words outta you... hehehehe
    inp(0x3F6); inp(0x3F6); inp(0x3F6); inp(0x3F6);

    timeout = 1000000UL;

    for (;;) {
        status = inp(0x1F7);

        if (status & 0x80) { /*bsy still set*/
            if (timeout == 0) {return -21;}
            timeout--;
            continue;
        }

        if (status & 0x21) { /*err bit 0/df bit 5*/
            return -1; /*something definitely wrong with your drive sir! hope it didnt have your baby photos*/
        }

        if (status & 0x08) {break;} // YES you are mounted. the drive is ready for molestation

        if (timeout == 0) {return -21;}
        timeout--;
    }

    for (int i = 0; i < 256; i++) {
        buf[i] = inpw(0x1F0);
    }

    inp(0x3F6); inp(0x3F6); inp(0x3F6); inp(0x3F6);

    timeout = 1000000UL;

    for (;;) {
        status = inp(0x1F7);

        if (status == 0xff) {return -99;}

        if (status & 0x80) {
            if (timeout == 0) {
                print("ata stuck busy: ");
                printhex(status);
                print("\n");
                return -21;
            }
            timeout--;
            continue;
        }

        if (status & 0x21) {
            print("ata error status: ");
            printhex(status);
            print("\n");
            return -1;
        }

        if (!(status & 0x08)) {break;}

        if (timeout == 0) {
            print("ata waiting for drq to clear: ");
            printhex(status);
            print("\n");
            return -22;
        }
        timeout--;
    }

    return 0;
    //status = inp(0x1F7);

    //if (status & 0x21) {return -1;}

    return 0;
}

// dec 29 2026

static inline int
wsectoride(uint8_t drive, uint32_t lba, const uint16_t *buf)
// a lot of stuff is also pasted from rsectoride here, beware
{
    uint8_t status;
    unsigned long timeout = IDE_POLL_LIMIT;

    if (!buf || drive > 1 || lba > 0x0FFFFFFFUL) {return -3;}

    outp(0x1F6, 0xE0 | ((drive & 1) << 4) | ((lba >> 24) & 0x0F));
    inp(0x3F6); inp(0x3F6); inp(0x3F6); inp(0x3F6); // more! more! more! stability!

    status = inp(0x1F7);
    if (status == 0xff) {return -99;}    /*whoops! not mounted*/

    while (status & 0x80 /*no idea if i should write it as 0x8 or no*/) {
        if (timeout == 0) {return -2;}
        timeout--;
        status = inp(0x1F7);
        if (status == 0xff) {return -99;}
    }

    if (status & 0x21) {return -1;}

    outp(0x1F2, 1);
    outp(0x1F3, (uint8_t)(lba & 0xFF));
    outp(0x1F4, (uint8_t)((lba >> 8) & 0xFF));
    outp(0x1F5, (uint8_t)((lba >> 16) & 0xFF));

    outp(0x1F7, 0x30); // unlike r's 0x20 READ, 0x30 is WRITE
    inp(0x3F6); inp(0x3F6); inp(0x3F6); inp(0x3F6);

    timeout = IDE_POLL_LIMIT;

    for (;;) {
        status = inp(0x1F7);

        if (status == 0xff) {return -99;}

        if (status & 0x80) {
            if (timeout == 0) {return -2;}
            timeout--;
            continue;
        }

        if (status & 0x21) {return -1;}    /*something definitely wrong with your drive sir! hope it didnt have your baby photos*/
        if (status & 0x08) {break;} // YES you are mounted. the drive is ready for molestation

        if (timeout == 0) {return -2;}
        timeout--;
    }

    for (int i = 0; i < 256; i++) {
        outpw(0x1F0, buf[i]);
    }

    inp(0x3F6); inp(0x3F6); inp(0x3F6); inp(0x3F6);

    timeout = IDE_POLL_LIMIT;

    for (;;) {
        status = inp(0x1F7);

        if (status == 0xff) {return -99;}

        if (status & 0x80) {
            if (timeout == 0) {return -2;}
            timeout--;
            continue;
        }

        if (status & 0x21) {return -1;}
        if (!(status & 0x08)) {break;}

        if (timeout == 0) {return -2;}
        timeout--;
    }

    outp(0x1F7, 0xE7); // cacje flush
    inp(0x3F6); inp(0x3F6); inp(0x3F6); inp(0x3F6);

    timeout = IDE_POLL_LIMIT;

    for (;;) {
        status = inp(0x1F7);

        if (status == 0xff) {return -99;}

        if (status & 0x80) {
            if (timeout == 0) {return -2;}
            timeout--;
            continue;
        }

        if (status & 0x21) {return -1;}
        break;
    }

    return 0; // then return success, aka 0
}

#endif