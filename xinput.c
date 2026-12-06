/* SPDX-License-Identifier: GPL-2.0-or-later
 * XInput Classic contributions: Copyright (c) 2026 Xanxi.
 * See LICENSE and CREDITS.md; upstream MIT notice in LICENSE-MIT. */
/* Resident class and lowlevel.library hook adapted from x360w-class
 * (Serkan, mariuszk911); original MIT notice in LICENSE-MIT. */
#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/resident.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <exec/tasks.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <libraries/lowlevel.h>
#include <proto/exec.h>
int start(void) { return -1; }
#include "poseidon44.h"
#include "shared.h"

#define NAME "xinput.class"
#define VSTRING NAME " 1.0 (06.12.2026)"
#define STALL 4
#define RUNT 9
#define NAK 2
#define NAKTIME 10
#define LOCAL_TIMEOUT (-100L)
#define LOCAL_STOP (-101L)
#define NOTRUN (-102L)
struct ExecBase *SysBase;
static const char name[]=NAME, ident[]=VSTRING "\r\n";
static const char ver[] __attribute__((used))="$VER: " VSTRING;
static BPTR segment;
static ULONG bindings;
static struct Library *LowLevelBase;
APTR xi_oldreadport;
volatile ULONG xi_readers;
static struct XIShared shared;
struct Ctx {
 struct Library *ps;
 APTR dev,iface,epin,epout,in,ctl,out;
 struct MsgPort *inmp,*ctlmp,*outmp,*tmp;
 struct timerequest *timer;
 UBYTE *ibuf,*cbuf,*obuf;
 ULONG slot,size,inaddr,outaddr,bad_run;
 struct Task *volatile task;
 struct Task *parent;
 BYTE sig;
 volatile BOOL stop;
 BOOL timeropen,pending;
};
static const ULONG defaultports[4]={1,2,3,0};
static void zero(void *p,ULONG n) { UBYTE *b=p; while(n--) *b++=0; }
void *memset(void *p,int c,unsigned long n) { UBYTE *b=p; while(n--) *b++=(UBYTE)c; return p; }
void *memcpy(void *p,const void *q,unsigned long n) { UBYTE *d=p; const UBYTE *s=q; while(n--) *d++=*s++; return p; }
static void event(ULONG slot,ULONG code,LONG result,ULONG a,ULONG b) {
 struct XIEvent *e; ULONG seq;
 Forbid(); seq=++shared.seq; e=&shared.events[(seq-1)%XI_EVENTS];
 e->seq=seq;e->slot=slot;e->code=code;e->result=result;e->a=a;e->b=b; Permit();
}
static void stage(struct Ctx *c,ULONG s,LONG err) {
 Forbid(); shared.slots[c->slot].stage=s;shared.slots[c->slot].last_error=err;
 if(s!=XI_ACTIVE) shared.slots[c->slot].joy=0;
 Permit();
}
static ULONG joybits(unsigned long s) {
 ULONG j=JP_TYPE_GAMECTLR;
 if(s&XI_UP)j|=JPF_JOY_UP; if(s&XI_DOWN)j|=JPF_JOY_DOWN;
 if(s&XI_LEFT)j|=JPF_JOY_LEFT; if(s&XI_RIGHT)j|=JPF_JOY_RIGHT;
 if(s&XI_PLAY)j|=JPF_BUTTON_PLAY; if(s&XI_RED)j|=JPF_BUTTON_RED;
 if(s&XI_BLUE)j|=JPF_BUTTON_BLUE; if(s&XI_GREEN)j|=JPF_BUTTON_GREEN;
 if(s&XI_YELLOW)j|=JPF_BUTTON_YELLOW; if(s&XI_FORWARD)j|=JPF_BUTTON_FORWARD;
 if(s&XI_REVERSE)j|=JPF_BUTTON_REVERSE; return j;
}
/* No calls into Exec or the USB stack from the lowlevel.library hook. */
ULONG xi_readport(ULONG port) {
 ULONG i; volatile struct XISlot *s;
 if(port>3)return 0;
 for(i=0;i<XI_SLOTS;i++) { s=&shared.slots[i]; if(s->port==port && s->stage==XI_ACTIVE && s->joy) return s->joy; }
 return 0;
}
__asm(".text\n.even\n_xi_newreadport:\n"
 "addq.l #1,_xi_readers\nmovem.l %d0-%d1/%a0-%a1/%a6,-(%sp)\n"
 "move.l %d0,-(%sp)\njsr _xi_readport\naddq.l #4,%sp\n"
 "tst.l %d0\nbeq.s 1f\naddq.l #4,%sp\nmovem.l (%sp)+,%d1/%a0-%a1/%a6\nsubq.l #1,_xi_readers\nrts\n"
 "1: movem.l (%sp)+,%d0-%d1/%a0-%a1/%a6\nmove.l _xi_oldreadport,-(%sp)\nsubq.l #1,_xi_readers\nrts\n");
extern void xi_newreadport(void);
static BOOL patch(void) {
 if(shared.patched)return TRUE;
 if(!(LowLevelBase=OpenLibrary("lowlevel.library",40)))return FALSE;
 Forbid(); xi_oldreadport=SetFunction(LowLevelBase,-30,(APTR)xi_newreadport);shared.patched=1; Permit();
 return TRUE;
}
static BOOL unpatch(void) {
 APTR old;
 if(!shared.patched)return TRUE;
 Forbid();if(xi_readers){Permit();return FALSE;}old=SetFunction(LowLevelBase,-30,xi_oldreadport);
 if(old!=(APTR)xi_newreadport) { SetFunction(LowLevelBase,-30,old);Permit();return FALSE; }
 shared.patched=0; Permit();CloseLibrary(LowLevelBase);LowLevelBase=NULL;return TRUE;
}
static ULONG mask(struct MsgPort *p) { return 1UL<<p->mp_SigBit; }
/* Wait for this pipe only; each pipe owns a separate reply port. Never GetMsg
 * from a Poseidon pipe port: psdWaitPipe() removes the completion itself. */
static LONG timed(struct Ctx *c,APTR pipe,struct MsgPort *mp,ULONG millis,BOOL cancel_on_timeout,BOOL *pending) {
 LONG result; ULONG sigs; BOOL expired=FALSE;
 c->timer->tr_node.io_Command=TR_ADDREQUEST;
 c->timer->tr_time.tv_secs=millis/1000; c->timer->tr_time.tv_micro=(millis%1000)*1000;
 SendIO((struct IORequest *)c->timer);
 for(;;) {
  if(c->stop) { result=LOCAL_STOP;break; }
  if(pcheck(c->ps,pipe)) { result=pwait(c->ps,pipe);*pending=FALSE;break; }
  if(CheckIO((struct IORequest *)c->timer)) { expired=TRUE;result=LOCAL_TIMEOUT;break; }
  sigs=Wait(mask(mp)|mask(c->tmp)|SIGBREAKF_CTRL_C);
  if(sigs&SIGBREAKF_CTRL_C)c->stop=TRUE;
 }
 if(!CheckIO((struct IORequest *)c->timer))AbortIO((struct IORequest *)c->timer);
 WaitIO((struct IORequest *)c->timer);
 if(*pending && (c->stop || (expired && cancel_on_timeout))) { pabort(c->ps,pipe);pwait(c->ps,pipe);*pending=FALSE; }
 return result;
}
static LONG control(struct Ctx *c,ULONG rt,ULONG req,ULONG val,ULONG idx,ULONG len) {
 BOOL pending=TRUE;
 if(c->stop)return LOCAL_STOP;
 zero(c->cbuf,64);psetup(c->ps,c->ctl,rt,req,val,idx);
 psend(c->ps,c->ctl,len?c->cbuf:NULL,len);
 return timed(c,c->ctl,c->ctlmp,500,TRUE,&pending);
}
static LONG led(struct Ctx *c) {
 BOOL pending=TRUE;
 if(c->stop||!c->out)return NOTRUN;
 c->obuf[0]=1;c->obuf[1]=3;c->obuf[2]=(UBYTE)(6+c->slot);
 psend(c->ps,c->out,c->obuf,3);
 return timed(c,c->out,c->outmp,400,TRUE,&pending);
}
static BOOL fatal(LONG e) { return e==LOCAL_STOP || e==LOCAL_TIMEOUT || e==1 || e==6 || e==3; }
static void arm(struct Ctx *c) { if(!c->stop) { psend(c->ps,c->in,c->ibuf,c->size);c->pending=TRUE; } }
static void capture(struct Ctx *c,ULONG n) {
 struct XIReport r; struct XISlot *s=&shared.slots[c->slot]; BOOL valid;
 if(n>c->size||n>64)n=0;
 valid=xi_decode(c->ibuf,n,&r);
 Forbid();s->rawlen=n;memcpy(s->raw,c->ibuf,n);
 if(valid) { c->bad_run=0;shared.attempts[c->slot]=0;s->report=r;s->packets++;s->joy=joybits(xi_map(&r,11468,127));s->stage=XI_ACTIVE;s->last_error=0; }
 else { s->invalid++;if(++c->bad_run>=8) {s->joy=0;s->stage=XI_WAITING;} }
 Permit();
 if(valid && s->packets==1)event(c->slot,EV_INPUT,0,n,0);
 if(!valid && s->invalid<=2)event(c->slot,EV_BADREPORT,0,n,n?c->ibuf[0]:0);
}
/* Recover once per binding, without resetting or reconfiguring the device. */
static BOOL recover(struct Ctx *c) {
 LONG e; ULONG n;
 e=control(c,0x80,8,0,0,1);n=e==0||e==RUNT?pactual(c->ps,c->ctl):0;
 event(c->slot,EV_CONFIG,e,n,n?c->cbuf[0]:0);
 if(fatal(e)||(n==1 && c->cbuf[0]!=shared.slots[c->slot].config))return FALSE;
 e=control(c,0x81,10,0,0,1);n=e==0||e==RUNT?pactual(c->ps,c->ctl):0;
 event(c->slot,EV_ALT,e,n,n?c->cbuf[0]:0);
 if(fatal(e)||(n==1 && c->cbuf[0]!=shared.slots[c->slot].alt))return FALSE;
 e=control(c,0x82,0,0,c->inaddr,2);n=e==0||e==RUNT?pactual(c->ps,c->ctl):0;
 event(c->slot,EV_STATUS,e,c->inaddr,n>=2?(ULONG)c->cbuf[0]|((ULONG)c->cbuf[1]<<8):~0UL);
 if(fatal(e))return FALSE;
 e=control(c,0x02,1,0,c->inaddr,0);event(c->slot,EV_CLEAR,e,c->inaddr,0);
 return e==0;
}
static BOOL setup(struct Ctx *c) {
 struct TagItem it[]={T(PPA+8,FALSE),T(PPA+10,TRUE),END};
 struct TagItem ct[]={T(PPA+8,TRUE),T(PPA+9,300),T(PPA+10,TRUE),END};
 struct TagItem ot[]={T(PPA+8,TRUE),T(PPA+9,250),END};
 c->inmp=CreateMsgPort();c->ctlmp=CreateMsgPort();c->outmp=CreateMsgPort();c->tmp=CreateMsgPort();
 if(!c->inmp||!c->ctlmp||!c->outmp||!c->tmp)return FALSE;
 c->timer=(struct timerequest *)CreateIORequest(c->tmp,sizeof(*c->timer));
 if(!c->timer||OpenDevice("timer.device",UNIT_VBLANK,(struct IORequest *)c->timer,0))return FALSE;
 c->timeropen=TRUE;
 c->ibuf=pallocvec(c->ps,64);c->cbuf=pallocvec(c->ps,64);c->obuf=pallocvec(c->ps,64);
 if(!c->ibuf||!c->cbuf||!c->obuf)return FALSE;
 zero(c->ibuf,64);zero(c->cbuf,64);zero(c->obuf,64);
 c->in=pallocpipe(c->ps,c->dev,c->inmp,c->epin);c->ctl=pallocpipe(c->ps,c->dev,c->ctlmp,NULL);
 if(!c->in||!c->ctl)return FALSE;
 if(pset(c->ps,PGA_PIPE,c->in,it)!=2 || pset(c->ps,PGA_PIPE,c->ctl,ct)!=3)return FALSE;
 if(c->epout) { c->out=pallocpipe(c->ps,c->dev,c->outmp,c->epout);
  if(c->out && pset(c->ps,PGA_PIPE,c->out,ot)!=2) { pfreepipe(c->ps,c->out);c->out=NULL; } }
 event(c->slot,EV_PIPE,0,c->inaddr,c->out?c->outaddr:0);
 { ULONG ep=0,addr=0,max=0,nak=0;LONG count;
   struct TagItem check[]={T(PPA+4,&ep),T(PPA+5,&addr),T(PPA+0x0b,&max),T(PPA+8,&nak),END};
   count=pget(c->ps,PGA_PIPE,c->in,check);
   event(c->slot,EV_PIPEREAD,count,(addr<<16)|(ep&0xffff),(max<<16)|(nak&0xffff));
 }
 return TRUE;
}
static void cleanup(struct Ctx *c) {
 if(c->pending) { pabort(c->ps,c->in);pwait(c->ps,c->in);c->pending=FALSE; }
 if(c->in)pfreepipe(c->ps,c->in);if(c->out)pfreepipe(c->ps,c->out);if(c->ctl)pfreepipe(c->ps,c->ctl);
 if(c->ibuf)pfreevec(c->ps,c->ibuf);if(c->obuf)pfreevec(c->ps,c->obuf);if(c->cbuf)pfreevec(c->ps,c->cbuf);
 if(c->timeropen)CloseDevice((struct IORequest *)c->timer);
 if(c->timer)DeleteIORequest((struct IORequest *)c->timer);
 if(c->inmp)DeleteMsgPort(c->inmp);if(c->outmp)DeleteMsgPort(c->outmp);if(c->ctlmp)DeleteMsgPort(c->ctlmp);if(c->tmp)DeleteMsgPort(c->tmp);
}
static void worker(void) {
 struct Ctx *c=FindTask(NULL)->tc_UserData;
 LONG e=NOTRUN,m; BOOL recovered=FALSE,ledtried=FALSE; ULONG soft=0;
 /* Signal the binder before USB I/O: Poseidon may hold class-scan locks. */
 Forbid();c->task=FindTask(NULL);Signal(c->parent,1UL<<c->sig);Permit();
 if(shared.attempts[c->slot]>3) { event(c->slot,EV_GUARD,-103,shared.attempts[c->slot],0);stage(c,XI_FAILED,-103);goto idle; }
 if(!setup(c)) { event(c->slot,EV_FAIL,-1,0,0);stage(c,XI_FAILED,-1);goto idle; }
 stage(c,XI_WAITING,0);
 arm(c);
 /* Xbox 360 vendor-interface initialization used by Linux xpad for clones.
  * IN is already armed. A rejected optional request does not stop reading. */
 m=control(c,0xc1,1,0x0100,0,20);
 event(c->slot,EV_MAGIC,m,(m==0||m==RUNT)?pactual(c->ps,c->ctl):0,((ULONG)c->cbuf[0]<<24)|((ULONG)c->cbuf[1]<<16)|((ULONG)c->cbuf[2]<<8)|c->cbuf[3]);
 if(c->stop)goto idle;
 while(!c->stop && c->pending) {
  if(!ledtried && !shared.slots[c->slot].packets) {
   e=timed(c,c->in,c->inmp,1800,FALSE,&c->pending);
   if(e==LOCAL_TIMEOUT) {
    event(c->slot,EV_TIMEOUT,e,1,0);ledtried=TRUE;
    if(!fatal(m)) { LONG le=led(c);event(c->slot,EV_LED,le,c->outaddr,0); }
    /* Leave IN armed: idle controllers may report only changes. */
    continue;
   }
  } else {
   while(!c->stop && !pcheck(c->ps,c->in)) {
    if(Wait(mask(c->inmp)|SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C)c->stop=TRUE;
   }
   if(c->stop)break;
   e=pwait(c->ps,c->in);c->pending=FALSE;
  }
  if(c->stop)break;
  if(e==0||e==RUNT) { soft=0;capture(c,pactual(c->ps,c->in));arm(c);continue; }
  if(e==STALL) {
   stage(c,XI_WAITING,e);event(c->slot,EV_STALL,e,c->inaddr,recovered);
   if(!recovered) { recovered=TRUE;if(recover(c)) {arm(c);continue;} }
  } else if((e==NAK||e==NAKTIME) && ++soft<=2) { event(c->slot,EV_TIMEOUT,e,soft,0);arm(c);continue; }
  event(c->slot,EV_FAIL,e,0,0);stage(c,XI_FAILED,e);break;
 }
 idle:
 if(c->pending) { pabort(c->ps,c->in);pwait(c->ps,c->in);c->pending=FALSE; }
 while(!c->stop) { if(Wait(SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C)c->stop=TRUE; }
 stage(c,XI_STOPPED,0);cleanup(c);event(c->slot,EV_STOP,0,0,0);
 Forbid();c->task=NULL;if(c->parent && c->sig>=0)Signal(c->parent,1UL<<c->sig);
 /* Poseidon's spawned task wrapper removes the task after our return,
  * as in the historical SDK example. No Permit before returning. */
}
static APTR bind(APTR pif) {
 struct Library *ps; struct Ctx *c=NULL; APTR pc=NULL,pd=NULL,ei=NULL,eo=NULL;
 ULONG num=~0UL,cls=0,sub=0,pro=0,alt=0,vid=0,pid=0,conf=0,size=0,in=0,out=0,iv=0,i;
 struct TagItem it[]={T(IFA+0x10,&num),T(IFA+0x12,&cls),T(IFA+0x13,&sub),T(IFA+0x14,&pro),T(IFA+0x11,&alt),T(IFA+0x16,&pc),END};
 struct TagItem ct[]={T(CA+0x14,&pd),T(CA+0x10,&conf),END};
 struct TagItem dt[]={T(DA+0x19,&vid),T(DA+0x1a,&pid),END};
 struct TagItem et[]={T(EA+1,TRUE),T(EA+0x11,3),END},ot[]={T(EA+1,FALSE),T(EA+0x11,3),END};
 struct TagItem at[]={T(EA+0x10,&in),T(EA+0x12,&size),T(EA+0x13,&iv),END},oa[]={T(EA+0x10,&out),END};
 if(!pif||!(ps=OpenLibrary("poseidon.library",0)))return NULL;
 if(ps->lib_NegSize<426)goto fail;
 if(pget(ps,PGA_INTERFACE,pif,it)!=6||num!=0||cls!=255||sub!=93||pro!=1||!pc)goto fail;
 if(pget(ps,PGA_CONFIG,pc,ct)!=2||!pd||pget(ps,PGA_DEVICE,pd,dt)!=2)goto fail;
 ei=pfindep(ps,pif,et);eo=pfindep(ps,pif,ot);
 if(!ei||!eo||pget(ps,PGA_ENDPOINT,ei,at)!=3||pget(ps,PGA_ENDPOINT,eo,oa)!=1||size<20||size>64||in<1||in>15||out<1||out>15)goto fail;
 if(!(c=AllocVec(sizeof(*c),MEMF_PUBLIC|MEMF_CLEAR)))goto fail;
 c->ps=ps;c->dev=pd;c->iface=pif;c->epin=ei;c->epout=eo;c->size=size;c->inaddr=in|0x80;c->outaddr=out;
 c->sig=AllocSignal(-1);if(c->sig<0)goto fail;
 Forbid();
 for(i=0;i<XI_SLOTS;i++)if(shared.slots[i].stage==XI_FREE)break;
 if(i<XI_SLOTS) { ULONG port=shared.slots[i].port;zero(&shared.slots[i],sizeof(shared.slots[i]));shared.slots[i].port=port;shared.attempts[i]++;
  shared.slots[i].stage=XI_STARTING;shared.slots[i].vid=vid;shared.slots[i].pid=pid;shared.slots[i].epin=c->inaddr;shared.slots[i].epout=out;shared.slots[i].maxpkt=size;shared.slots[i].interval=iv;shared.slots[i].alt=alt;shared.slots[i].config=conf; }
 Permit();
 if(i==XI_SLOTS)goto fail;
 c->slot=i;c->parent=FindTask(NULL);
 if(!patch()) { event(i,EV_PATCH,-1,0,0);goto slotfail; }
 event(i,EV_BIND,0,vid,pid);
 if(!pspawn(ps,(STRPTR)name,(APTR)worker,c))goto slotfail;
 Wait(1UL<<c->sig);FreeSignal(c->sig);c->sig=-1;c->parent=NULL;
 Forbid();bindings++;Permit();return c;
 slotfail:
 stage(c,XI_FREE,0);
 fail:
 if(c) {if(c->sig>=0)FreeSignal(c->sig);FreeVec(c);}CloseLibrary(ps);return NULL;
}
static void release(APTR token) {
 struct Ctx *c=token; BYTE sig;
 if(!c)return;
 sig=AllocSignal(-1);
 Forbid();c->parent=FindTask(NULL);c->sig=sig;c->stop=TRUE;
 if(c->task)Signal(c->task,SIGBREAKF_CTRL_C);Permit();
 /* Yield through Poseidon if no signal is available. */
 while(c->task) { if(sig>=0)Wait(1UL<<sig);else pdelay(c->ps,10); }
 if(sig>=0)FreeSignal(sig);
 event(c->slot,EV_UNBIND,0,0,0);stage(c,XI_FREE,0);CloseLibrary(c->ps);FreeVec(c);
 Forbid();if(bindings)bindings--;Permit();
}
static APTR attemptIF(REG(a0,APTR pif)){return bind(pif);}
static APTR forceIF(REG(a0,APTR pif)){return bind(pif);}
static void releaseIF(REG(a0,APTR c)){release(c);}
static APTR noDEV(REG(a0,APTR p)){(void)p;return NULL;}
static void noRelease(REG(a0,APTR p)){(void)p;}
static LONG attrs(REG(d0,ULONG type),REG(a0,APTR obj),REG(a1,struct TagItem *tags)) {
 LONG n=0;(void)obj;
 if(type!=1)return 0;
 while(tags) { ULONG t=tags->ti_Tag,v=0; if(t==TAG_DONE)break;
  if(t==TAG_MORE){tags=(struct TagItem *)tags->ti_Data;continue;}if(t==TAG_SKIP){tags+=tags->ti_Data+1;continue;}
  switch(t) {case TAG_USER+4490: v=0;break;case TAG_USER+4491:v=(ULONG)"XInput Classic 1.0 - Xbox 360 compatible pads";break;
   case TAG_USER+4489+0x10:case TAG_USER+4489+0x11:case TAG_USER+4489+0x20:v=FALSE;break;case TAG_USER+4489+0x30:v=TRUE;break;default:tags++;continue;}
  if(tags->ti_Data){*(ULONG *)tags->ti_Data=v;n++;}tags++;
 }return n;
}
static LONG setattrs(REG(d0,ULONG type),REG(a0,APTR obj),REG(a1,struct TagItem *tags)){(void)type;(void)obj;(void)tags;return 0;}
static LONG method(REG(d0,ULONG id),REG(a1,ULONG *md)) {
 switch(id){case 1:case 2:return md?(LONG)bind((APTR)md[0]):0;case 3:if(md)release((APTR)md[0]);return TRUE;case 4:case 5:return 0;case 6:return TRUE;default:return 0;}
}
static struct Library *libinit(REG(d0,struct Library *base),REG(a0,BPTR seg),REG(a6,struct ExecBase *sb)) {
 ULONG i;SysBase=sb;segment=seg;
 zero(&shared,sizeof(shared));shared.magic=XI_MAGIC;shared.version=1;
 for(i=0;i<XI_SLOTS;i++)shared.slots[i].port=defaultports[i];
 shared.sem.ss_Link.ln_Name=(STRPTR)XI_SEM;AddSemaphore(&shared.sem);
 base->lib_Node.ln_Type=NT_LIBRARY;base->lib_Node.ln_Name=(STRPTR)name;base->lib_Flags=LIBF_SUMUSED|LIBF_CHANGED;
 base->lib_Version=1;base->lib_Revision=0;base->lib_IdString=(APTR)ident;return base;
}
static struct Library *libopen(REG(a6,struct Library *base)){++base->lib_OpenCnt;base->lib_Flags&=~LIBF_DELEXP;return base;}
static BPTR libexpunge(REG(a6,struct Library *base)) {
 BPTR seg;if(base->lib_OpenCnt||bindings||!unpatch()){base->lib_Flags|=LIBF_DELEXP;return 0;}
 RemSemaphore(&shared.sem);shared.magic=0;seg=segment;Remove(&base->lib_Node);
 FreeMem((UBYTE *)base-base->lib_NegSize,base->lib_NegSize+base->lib_PosSize);return seg;
}
static BPTR libclose(REG(a6,struct Library *base)){--base->lib_OpenCnt;if(!base->lib_OpenCnt&&(base->lib_Flags&LIBF_DELEXP))return libexpunge(base);return 0;}
static ULONG libnull(void){return 0;}
static const APTR vectors[]={ (APTR)libopen,(APTR)libclose,(APTR)libexpunge,(APTR)libnull,
 (APTR)attemptIF,(APTR)releaseIF,(APTR)noDEV,(APTR)noRelease,(APTR)forceIF,(APTR)noDEV,(APTR)attrs,(APTR)setattrs,(APTR)method,(APTR)-1 };
static const ULONG init[4]={sizeof(struct Library),(ULONG)vectors,0,(ULONG)libinit};
static const struct Resident romtag __attribute__((used))={RTC_MATCHWORD,(struct Resident *)&romtag,(struct Resident *)&romtag+1,RTF_AUTOINIT,1,NT_LIBRARY,0,(STRPTR)name,(STRPTR)ident,(APTR)init};
