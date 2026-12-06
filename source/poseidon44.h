/* SPDX-License-Identifier: GPL-2.0-or-later
 * XInput Classic contributions: Copyright (c) 2026 Xanxi.
 * See LICENSE and CREDITS.md; upstream MIT notice in LICENSE-MIT. */
/* Public Poseidon 4.4 vectors and tags. */
#ifndef P44_H
#define P44_H
#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/tasks.h>
#include <exec/ports.h>
#include <utility/tagitem.h>
#define REG(r,a) a __asm(#r)
#define T(t,v) {(t),(ULONG)(v)}
#define END {TAG_DONE,0}
#define PGA_DEVICE 4UL
#define PGA_CONFIG 5UL
#define PGA_INTERFACE 6UL
#define PGA_ENDPOINT 7UL
#define PGA_PIPE 9UL
#define DA (TAG_USER+42UL)
#define CA (TAG_USER+23UL)
#define IFA (TAG_USER+4711UL)
#define EA (TAG_USER+1138UL)
#define PPA (TAG_USER+1234UL)
#define BASE register struct Library *a6 __asm("a6")=ps
#define S(x) #x
#define V(x) S(x)
#define CALL(lvo) "jsr " V(lvo) "(%%a6)"
#define ONE(name,lvo,typ,ret,reg) static inline ret name(struct Library *ps,typ p) { BASE; \
 register typ x __asm(#reg)=p; register ULONG d0 __asm("d0"); \
 __asm volatile(CALL(lvo):"=r"(d0),"+r"(x):"r"(a6):"d1","a0","cc","memory"); return (ret)d0; }
ONE(pfreevec,-36,APTR,ULONG,a1)
ONE(pfreepipe,-150,APTR,ULONG,a1)
ONE(pabort,-174,APTR,ULONG,a1)
ONE(pwait,-180,APTR,LONG,a1)
ONE(pactual,-186,APTR,ULONG,a1)
ONE(pcheck,-426,APTR,APTR,a1)
#undef ONE
static inline APTR pallocvec(struct Library *ps,ULONG n) { BASE; register ULONG d0 __asm("d0")=n;
 __asm volatile(CALL(-30):"+r"(d0):"r"(a6):"d1","a0","a1","cc","memory"); return (APTR)d0; }
#define ATTR(name,lvo) static inline LONG name(struct Library *ps,ULONG type,APTR obj,struct TagItem *tags) { BASE; \
 register APTR a0 __asm("a0")=obj; register struct TagItem *a1 __asm("a1")=tags; register ULONG d0 __asm("d0")=type; \
 __asm volatile(CALL(lvo):"+r"(d0),"+r"(a0),"+r"(a1):"r"(a6):"d1","cc","memory"); return (LONG)d0; }
ATTR(pget,-132)
ATTR(pset,-138)
#undef ATTR
static inline APTR pfindep(struct Library *ps,APTR iface,struct TagItem *tags) { BASE;
 register APTR a0 __asm("a0")=iface; register struct TagItem *a1 __asm("a1")=tags; register APTR a2 __asm("a2")=NULL; register ULONG d0 __asm("d0");
 __asm volatile(CALL(-402):"=r"(d0),"+r"(a0),"+r"(a1),"+r"(a2):"r"(a6):"d1","cc","memory"); return (APTR)d0; }
static inline APTR pallocpipe(struct Library *ps,APTR dev,struct MsgPort *mp,APTR ep) { BASE;
 register APTR a0 __asm("a0")=dev; register struct MsgPort *a1 __asm("a1")=mp; register APTR a2 __asm("a2")=ep; register ULONG d0 __asm("d0");
 __asm volatile(CALL(-144):"=r"(d0),"+r"(a0),"+r"(a1),"+r"(a2):"r"(a6):"d1","cc","memory"); return (APTR)d0; }
static inline void psend(struct Library *ps,APTR pipe,APTR data,ULONG len) { BASE;
 register APTR a0 __asm("a0")=data; register APTR a1 __asm("a1")=pipe; register ULONG d0 __asm("d0")=len;
 __asm volatile(CALL(-168):"+r"(d0),"+r"(a0),"+r"(a1):"r"(a6):"d1","cc","memory"); }
static inline void psetup(struct Library *ps,APTR pipe,ULONG rt,ULONG rq,ULONG val,ULONG idx) { BASE;
 register APTR a1 __asm("a1")=pipe; register ULONG d0 __asm("d0")=rt,d1 __asm("d1")=rq,d2 __asm("d2")=val,d3 __asm("d3")=idx;
 __asm volatile(CALL(-156):"+r"(a1),"+r"(d0),"+r"(d1),"+r"(d2),"+r"(d3):"r"(a6):"a0","cc","memory"); }
static inline struct Task *pspawn(struct Library *ps,STRPTR name,APTR pc,APTR data) { BASE;
 register STRPTR a0 __asm("a0")=name; register APTR a1 __asm("a1")=pc,a2 __asm("a2")=data; register ULONG d0 __asm("d0");
 __asm volatile(CALL(-234):"=r"(d0),"+r"(a0),"+r"(a1),"+r"(a2):"r"(a6):"d1","cc","memory"); return (struct Task *)d0; }
static inline void pdelay(struct Library *ps,ULONG ms) { BASE; register ULONG d0 __asm("d0")=ms;
 __asm volatile(CALL(-66):"+r"(d0):"r"(a6):"d1","a0","a1","cc","memory"); }
#undef BASE
#endif
