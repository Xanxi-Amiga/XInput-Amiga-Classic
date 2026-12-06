/* SPDX-License-Identifier: GPL-2.0-or-later
 * XInput Classic contributions: Copyright (c) 2026 Xanxi.
 * See LICENSE and CREDITS.md; upstream MIT notice in LICENSE-MIT. */
#ifndef XINPUT_DECODE_H
#define XINPUT_DECODE_H
/* Standard Xbox 360 wired input report, little endian on the wire. */
struct XIReport { unsigned short buttons; unsigned char lt,rt; short lx,ly,rx,ry; };
static inline short xi_s16(const unsigned char *p) {
 unsigned int u=(unsigned int)p[0] | ((unsigned int)p[1]<<8);
 return (short)(u>=32768U ? (int)u-65536 : (int)u);
}
static inline int xi_decode(const unsigned char *p,unsigned long n,struct XIReport *r) {
 if(n<20 || p[0]!=0 || p[1]!=20) return 0;
 r->buttons=(unsigned short)(p[2]|((unsigned int)p[3]<<8)); r->lt=p[4];r->rt=p[5];
 r->lx=xi_s16(p+6);r->ly=xi_s16(p+8);r->rx=xi_s16(p+10);r->ry=xi_s16(p+12);return 1;
}
/* Logical bits, converted to Amiga NDK constants by class. */
enum { XI_UP=1,XI_DOWN=2,XI_LEFT=4,XI_RIGHT=8,XI_PLAY=16,XI_RED=32,XI_BLUE=64,XI_GREEN=128,XI_YELLOW=256,XI_FORWARD=512,XI_REVERSE=1024 };
static inline unsigned long xi_map(const struct XIReport *r,unsigned int deadzone,unsigned int trigger) {
 unsigned long s=0; unsigned short b=r->buttons;
 if((b&1)||r->ly>(int)deadzone) s|=XI_UP;
 if((b&2)||r->ly<-(int)deadzone) s|=XI_DOWN;
 if((b&4)||r->lx<-(int)deadzone) s|=XI_LEFT;
 if((b&8)||r->lx>(int)deadzone) s|=XI_RIGHT;
 if(b&0x10)s|=XI_PLAY;
 if(b&0x1000)s|=XI_RED;
 if(b&0x2000)s|=XI_BLUE;
 if(b&0x4000)s|=XI_GREEN;
 if(b&0x8000)s|=XI_YELLOW;
 if((b&0x0200)||r->rt>trigger)s|=XI_FORWARD;
 if((b&0x0100)||r->lt>trigger)s|=XI_REVERSE;
 return s;
}
#endif
