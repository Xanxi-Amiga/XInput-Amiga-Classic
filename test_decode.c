/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "decode.h"
int main(void){
 unsigned char p[32]={0,20};struct XIReport r;unsigned int i;
 assert(!xi_decode(p,19,&r));assert(xi_decode(p,20,&r));assert(!xi_map(&r,11468,127));
 for(i=0;i<4;i++){p[2]=1<<i;assert(xi_decode(p,20,&r));assert(xi_map(&r,11468,127)==(1UL<<i));}
 p[2]=0;p[3]=0xf3;p[4]=p[5]=255;assert(xi_decode(p,32,&r));assert(xi_map(&r,11468,127)==(XI_RED|XI_BLUE|XI_GREEN|XI_YELLOW|XI_FORWARD|XI_REVERSE));
 p[3]=0;p[4]=p[5]=0;p[2]=0x10;assert(xi_decode(p,20,&r));assert(xi_map(&r,11468,127)==XI_PLAY);
 p[2]=0;p[6]=0;p[7]=0x80;p[8]=0xff;p[9]=0x7f;assert(xi_decode(p,20,&r));assert(r.lx==-32768&&r.ly==32767);assert(xi_map(&r,11468,127)==(XI_LEFT|XI_UP));
 p[6]=0xff;p[7]=0x7f;p[8]=0;p[9]=0x80;assert(xi_decode(p,20,&r));assert(xi_map(&r,11468,127)==(XI_RIGHT|XI_DOWN));
 p[0]=1;assert(!xi_decode(p,20,&r));p[0]=0;p[1]=19;assert(!xi_decode(p,20,&r));
 memset(p,0,sizeof(p));p[1]=20;p[4]=127;p[5]=127;assert(xi_decode(p,20,&r));assert(!xi_map(&r,11468,127));p[4]=128;assert(xi_decode(p,20,&r));assert(xi_map(&r,11468,127)==XI_REVERSE);
 puts("decode: all assertions passed");return 0;
}
