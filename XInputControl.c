/* SPDX-License-Identifier: GPL-2.0-or-later
 * XInput Classic contributions: Copyright (c) 2026 Xanxi.
 * See LICENSE and CREDITS.md; upstream MIT notice in LICENSE-MIT. */
#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shared.h"
static int eq(const char *a,const char *b){while(*a&&*b){char x=*a++,y=*b++;if(x>='a'&&x<='z')x-=32;if(y>='a'&&y<='z')y-=32;if(x!=y)return 0;}return *a==*b;}
static const char ver[] __attribute__((used))="$VER: XInputControl 1.0 (06.12.2026)";
static struct XIShared snap;
static const char *stages[]={"free","starting","waiting","active","failed","stopped"};
static const char *events[]={"?","bind","pipes","magic","first input","stall","clear halt","LED","timeout","bad report","stop","get configuration","endpoint status","get interface","failure","unbind","patch failure","pipe readback","startup guard"};
static const char *sname(ULONG s){return s<sizeof(stages)/sizeof(stages[0])?stages[s]:"?";}
static int snapshot(void){
 struct XIShared *p;int ok=0;
 Forbid();p=(struct XIShared *)FindSemaphore(XI_SEM);
 if(p && p->magic==XI_MAGIC && p->version==1){CopyMem(p,&snap,sizeof(snap));ok=1;}
 Permit();return ok;
}
static ULONG joyread(struct Library *ll,ULONG port){
 register struct Library *a6 __asm("a6")=ll;register ULONG d0 __asm("d0")=port;
 __asm volatile("jsr -30(%%a6)":"+r"(d0):"r"(a6):"d1","a0","a1","cc","memory");return d0;
}
static void report(unsigned i,struct Library *ll){
 struct XISlot *s=&snap.slots[i];unsigned k;
 printf("slot %u port %ld state=%s USB=%04lx:%04lx packets=%lu invalid=%lu error=%ld\n",i+1,(LONG)s->port,sname(s->stage),s->vid,s->pid,s->packets,s->invalid,s->last_error);
 printf("  cfg=%lu alt=%lu IN=%02lx OUT=%02lx max=%lu interval=%lu starts_without_input=%lu\n",s->config,s->alt,s->epin,s->epout,s->maxpkt,s->interval,snap.attempts[i]);
 printf("  buttons=%04x LT=%u RT=%u LX=%d LY=%d RX=%d RY=%d CD32=%08lx",(unsigned)s->report.buttons,(unsigned)s->report.lt,(unsigned)s->report.rt,(int)s->report.lx,(int)s->report.ly,(int)s->report.rx,(int)s->report.ry,s->joy);
 if(ll && s->port<4)printf(" ReadJoyPort=%08lx",joyread(ll,s->port));
 puts("");printf("  raw(%lu):",s->rawlen);for(k=0;k<s->rawlen&&k<64;k++)printf(" %02x",(unsigned)s->raw[k]);puts("");
}
static void dump_events(void){
 ULONG n=snap.seq<XI_EVENTS?snap.seq:XI_EVENTS,k;
 printf("Events (%lu of %lu):\n",n,snap.seq);
 for(k=snap.seq-n;k<snap.seq;k++){
  struct XIEvent *e=&snap.events[k%XI_EVENTS];
  printf("  #%lu slot=%lu %s result=%ld a=0x%08lx b=0x%08lx\n",e->seq,e->slot+1,e->code<sizeof(events)/sizeof(events[0])?events[e->code]:"?",e->result,e->a,e->b);
 }
}
static int resetguard(void){
 struct XIShared *p;unsigned i;int ok=0;
 Forbid();p=(struct XIShared *)FindSemaphore(XI_SEM);
 if(p&&p->magic==XI_MAGIC&&p->version==1){for(i=0;i<XI_SLOTS;i++)p->attempts[i]=0;ok=1;}
 Permit();return ok;
}
static int setport(const char *a,const char *b){
 struct XIShared *p;ULONG slot,port,j,old;int ok=0;
 if(a[0]<'1'||a[0]>'4'||a[1])return 0;
 slot=(ULONG)(a[0]-'1');
 if(eq(b,"OFF"))port=255;
 else if(b[0]>='0'&&b[0]<='3'&&!b[1])port=(ULONG)(b[0]-'0');else return 0;
 Forbid();p=(struct XIShared *)FindSemaphore(XI_SEM);
 if(p&&p->magic==XI_MAGIC&&p->version==1){
  old=p->slots[slot].port;
  if(port<4)for(j=0;j<XI_SLOTS;j++)if(j!=slot&&p->slots[j].port==port)p->slots[j].port=old;
  p->slots[slot].port=port;ok=1;
 }
 Permit();return ok;
}
int main(int argc,char **argv){
 struct Library *ll=NULL;struct XISlot last[XI_SLOTS];ULONG i,k,seconds=35;BOOL watch=FALSE;
 if(argc==2&&eq(argv[1],"RETRY")){if(!resetguard())return 10;puts("Startup guard reset; unplug and reconnect the controller");return 0;}
 if(argc==4&&eq(argv[1],"PORT")){
  if(!setport(argv[2],argv[3])){puts("Invalid port or xinput.class not loaded");return 10;}puts("Port changed in RAM only");return 0;
 }
 if(argc>=2&&eq(argv[1],"WATCH")){
  char *end;watch=TRUE;if(argc==3){long n=strtol(argv[2],&end,10);if(*end||n<1||n>300)return 20;seconds=(ULONG)n;}else if(argc!=2)return 20;
 }else if(argc!=1 && !(argc==2&&eq(argv[1],"STATUS"))){puts("Usage: XInputControl [STATUS | WATCH [seconds] | PORT slot 0..3|OFF | RETRY]");return 20;}
 if(!snapshot()){puts("xinput.class not loaded or incompatible; check the class in Trident");return 10;}
 ll=OpenLibrary("lowlevel.library",40);memset(last,0xff,sizeof(last));
 printf("XInput Classic 1.0; patch=%lu lowlevel=%s\n",snap.patched,ll?"open":"unavailable");
 if(watch){
  puts("Move all directions and press/release buttons; Ctrl-C stops the watch.");fflush(stdout);
  for(k=0;k<seconds*10;k++){
   if(!snapshot()){puts("Class unloaded");break;}
   for(i=0;i<XI_SLOTS;i++){
    struct XISlot *s=&snap.slots[i],*l=&last[i];
    if(s->stage!=l->stage||s->port!=l->port||s->joy!=l->joy||s->last_error!=l->last_error||memcmp(&s->report,&l->report,sizeof(s->report))||s->invalid!=l->invalid){if(s->stage||l->stage!=XI_FREE)report(i,ll);}
    *l=*s;
   }
   fflush(stdout);if(SetSignal(0,0)&SIGBREAKF_CTRL_C)break;Delay(5);
  }
  snapshot();puts("Final snapshot:");
 }
 for(i=0;i<XI_SLOTS;i++)report(i,ll);dump_events();if(ll)CloseLibrary(ll);return 0;
}
