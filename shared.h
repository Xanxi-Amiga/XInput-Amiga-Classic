/* SPDX-License-Identifier: GPL-2.0-or-later
 * XInput Classic contributions: Copyright (c) 2026 Xanxi.
 * See LICENSE and CREDITS.md; upstream MIT notice in LICENSE-MIT. */
#ifndef XI_SHARED_H
#define XI_SHARED_H
#include <exec/types.h>
#include <exec/semaphores.h>
#include "decode.h"
#define XI_SEM "XInputClassic.1.status"
#define XI_MAGIC 0x58494331UL
#define XI_SLOTS 4
#define XI_EVENTS 32
/* Only access the public snapshot under Forbid/Permit; never retain its address. */
enum { EV_BIND=1, EV_PIPE, EV_MAGIC, EV_INPUT, EV_STALL, EV_CLEAR, EV_LED, EV_TIMEOUT, EV_BADREPORT, EV_STOP, EV_CONFIG, EV_STATUS, EV_ALT, EV_FAIL, EV_UNBIND, EV_PATCH, EV_PIPEREAD, EV_GUARD };
enum { XI_FREE, XI_STARTING, XI_WAITING, XI_ACTIVE, XI_FAILED, XI_STOPPED };
struct XIEvent { ULONG seq,slot,code; LONG result; ULONG a,b; };
struct XISlot { ULONG stage,vid,pid,port,epin,epout,maxpkt,interval,alt,config,packets,invalid,joy,rawlen; LONG last_error; struct XIReport report; UBYTE raw[64]; };
struct XIShared { struct SignalSemaphore sem; ULONG magic,version,seq,patched; ULONG attempts[XI_SLOTS]; struct XISlot slots[XI_SLOTS]; struct XIEvent events[XI_EVENTS]; };
#endif
