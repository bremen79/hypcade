/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
// Bounded routine audit using the unmodified upstream i86 interpreter.
// Ports represent held physical switches; no input-result RAM is injected.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#define GAME_H
static uint8_t ram[1<<20], switches;
class KernelBoard {public:
 uint8_t cpu_mem_read(uint32_t p){return ram[p&0xfffff];}
 void cpu_mem_write(uint32_t p,uint8_t v){ram[p&0xfffff]=v;}
 uint8_t port_read(uint16_t p){return p==0x201?uint8_t(~switches):0;}
 void port_write(uint16_t,uint8_t){}
 void update_pc(uint32_t){}
};
static KernelBoard board,*g_game=&board;
#include "../../src/cpu/x86/i86.cpp"
uint8_t *OP_ROM=ram,*OP_RAM=ram;
offs_t memory_amask=0xfffff;
int mame_debug=0;
void printline(const char *,...){}
void logerror(const char *,...){}
unsigned char cpu_getactivecpu(){return 0;}
extern "C" unsigned kernel_call(uint8_t *data,unsigned pc,unsigned stop,unsigned arg,unsigned mask){
 memcpy(ram,data,65536);switches=mask;
 i86_init();i86_reset();memset(&I,0,sizeof I);I.ZeroVal=1;I.DirVal=1;I.regs.w[SP]=0xd000;
 // Native near-call ABI: return address, first argument.
 ram[0xd000]=0xf0;ram[0xd001]=0xff;ram[0xd002]=arg;ram[0xd003]=arg>>8;
 I.pc=pc;I.regs.w[SI]=arg;
 // Use the original instruction dispatcher with enough budget for REP.
 // i86_execute(1) cannot advance REP when its setup cost consumes that slice.
 cycles=i86_cycles;
 unsigned n=0;for(;n<200000 && I.pc!=stop && I.pc!=0xfff0;n++) {
  i86_ICount=100000;seg_prefix=FALSE;I.prevpc=I.pc;TABLE86;
 }
 memcpy(data,ram,65536);
 if(I.pc!=stop && I.pc!=0xfff0)fprintf(stderr,"i86 budget pc=%x entry=%x stop=%x\n",I.pc,pc,stop);
 return I.pc==stop || I.pc==0xfff0?n+1:0;
}
