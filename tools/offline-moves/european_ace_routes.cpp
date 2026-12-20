/* Hypcade: Copyright (C) 2026 Francesco Orabona.
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Original European Z80/CTC/DART/VP932, no media or wall-clock waits.
 * The generated machine include retains the original driver source notices.
 */
#include "euro_machine.inc"
#include "arcade_move_catalog.h"
#include HYPCADE_MOVES_INCLUDE
#include <array>
#include <fstream>
#include <sstream>
#include <iomanip>
static bool in_menu,menu_completed,started,ended;
static unsigned accepted_commands,loaded_scene,loaded_step,record_epoch,accepted_epoch=~0u;
static bool record_loading;
static uint8_t observe_read(void *ctx,uint16_t address) {
 if(machine.z80.pc==(uint16_t)(address+1)) {
  if(address==0x1c2d)in_menu=true;
  if(address==0x1c92 && in_menu){in_menu=false;menu_completed=true;}
  if(address==0x268d && started){++accepted_commands;accepted_epoch=record_epoch;unsigned pointer=(unsigned(machine.z80.h)<<8)|machine.z80.l;
   fprintf(stderr,"ACCEPT ms=%llu scene=%u step=%u outcome=%u pointer=%04x score=%u\n",(unsigned long long)(now_cycles*1000/3579545),loaded_scene,loaded_step,machine.m_cpumem[pointer],pointer,unsigned(machine.m_cpumem[0xa232])|(unsigned(machine.m_cpumem[0xa233])<<8)|(unsigned(machine.m_cpumem[0xa234])<<16));}
  if(address==0x2400){++record_epoch;record_loading=true;loaded_scene=machine.m_cpumem[0xa20e]&127;loaded_step=machine.m_cpumem[0xa20f]&127;}
  if(address==0x2551)record_loading=false;
  if(address==0x23da && started && loaded_scene==24 && loaded_step==29)ended=true;
 }
 return mem_read(ctx,address);
}
static unsigned score(){return unsigned(machine.m_cpumem[0xa232])|(unsigned(machine.m_cpumem[0xa233])<<8)|(unsigned(machine.m_cpumem[0xa234])<<16);}
static std::string state_hash() {
 uint64_t h=1469598103934665603ULL;
 auto add=[&](uint64_t v){for(unsigned i=0;i<8;i++){h=(h^(v&255))*1099511628211ULL;v>>=8;}};
 for(unsigned i=0xa000;i<0xb000;i++)add(machine.m_cpumem[i]);
 const Z80 &c=machine.z80;
 for(unsigned v:std::array<unsigned,11>{c.pc,c.sp,unsigned(c.a),unsigned(c.f),unsigned(c.b),unsigned(c.c),unsigned(c.d),unsigned(c.e),unsigned(c.h),unsigned(c.l),unsigned(c.r)})add(v);
 add(now_cycles);add(player.get_current_frame());add(player.get_status());add(accepted_commands);
 std::ostringstream s;s<<std::hex<<std::setw(16)<<std::setfill('0')<<h;return s.str();
}
int main(int argc,char **argv) {
 // program.bin skill[0..2] level[0..3] mode[1/2] phase trace replay max-seconds
 if(argc!=10)return 2;
 unsigned skill=atoi(argv[2]),level=atoi(argv[3]),mode=atoi(argv[4]),phase=atoi(argv[5]),replay=atoi(argv[7]),limit=atoi(argv[8]);
 // argv[9] is reserved for bounded diagnostics, must be zero.
 if(skill>2||level>3||mode<1||mode>2||phase>16||replay>1||!limit||atoi(argv[9]))return 2;
 FILE *rom=fopen(argv[1],"rb");if(!rom||fread(machine.m_cpumem,1,40960,rom)!=40960)return 3;fclose(rom);
 machine.m_banks[2]=uint8_t((0xd6&0x3f)|((3-level)<<6));machine.m_banks[3]=0xf6;
 for(unsigned c=0;c<4;c++)irq_next[c]=1e30;
 ctc_init(1000.0/3579545,0,0,2000.0/3579545,0);
 z80_init(&machine.z80,Z80Bus{&machine,observe_read,mem_write,port_read,port_write});
 struct Event {uint64_t cycles;unsigned action,down;};std::vector<Event> events;std::ofstream trace;
 unsigned expected_score=0,expected_accepted=0;std::string expected_hash;
 if(replay) {
  std::ifstream in(argv[6]);std::string line;bool footer=false;
  while(std::getline(in,line)) {
   std::istringstream row(line);char tag;row>>tag;
   if(tag=='I'){Event e{};row>>e.cycles>>e.action>>e.down;if(!row||e.action>13||e.down>1||(!events.empty()&&e.cycles<events.back().cycles))return 3;events.push_back(e);}
   else if(tag=='E'){row>>expected_score>>expected_accepted>>expected_hash;footer=bool(row);}
   else return 3;
  }
  if(!footer)return 3;
 }else {trace.open(argv[6]);if(!trace)return 3;}
 std::array<bool,14> held{};
 auto send=[&](unsigned action,bool down){
  if(held[action]==down)return;
  if(trace)trace<<"I "<<now_cycles<<' '<<action<<' '<<unsigned(down)<<'\n';
  held[action]=down;if(down)machine.input_enable(action,0);else machine.input_disable(action,0);
 };
 const ArcadeCineProfile *policy=arcade_cine_profile(arcade_cine_profiles,ARCADE_COUNT(arcade_cine_profiles),"aceeuro");if(!policy)return 3;
 bool menu_release=false;
 uint64_t next_nmi=0,release=0;unsigned next_poll=0,delivery=0,queued=0,queued_epoch=0,control=0,initial_lives=0,moves=0,last_second=0;
 bool previous_ready=false;uint64_t last_window=0;ArcadeMoveSelection selected{},pending{};size_t replay_at=0;
 while(now_cycles<uint64_t(limit)*3579545) {
  unsigned ms=unsigned(now_cycles*1000/3579545),life=machine.m_cpumem[0xa231]&63;

  if(!started && menu_completed && life>0 && life<=5 && machine.m_cpumem[0xa2d4]==skill) {started=true;initial_lives=life;menu_release=true;}
  if(ended) {
   std::string hash=state_hash();bool ok=started&&life==initial_lives&&(!replay||(score()==expected_score&&accepted_commands==expected_accepted&&hash==expected_hash&&replay_at==events.size()));
   if(trace)trace<<"E "<<score()<<' '<<accepted_commands<<' '<<hash<<'\n';
   printf("{\"verified\":%s,\"score\":%u,\"accepted_commands\":%u,\"lives\":%u,\"initial_lives\":%u,\"frame\":%d,\"final_hash\":\"%s\",\"replay\":%s}\n",ok?"true":"false",score(),accepted_commands,life,initial_lives,player.get_current_frame(),hash.c_str(),replay?"true":"false");return ok?0:4;
  }
  if(started && life<initial_lives) {fprintf(stderr,"Life lost scene=%u step=%u score=%u\n",loaded_scene,loaded_step,score());return 5;}
  if(replay) {
   while(replay_at<events.size()&&now_cycles>=events[replay_at].cycles){const auto &e=events[replay_at++];if(now_cycles!=e.cycles)return 6;send(e.action,e.down);}
  }else {
   if(input_tick(ms,phase)) {
    if(menu_release){menu_release=false;send(SWITCH_UP,false);send(SWITCH_DOWN,false);send(SWITCH_BUTTON1,false);}
    send(SWITCH_COIN1,ms>=60000&&ms<64000&&ms%1000<(playback_clock?136u:100u));
    send(SWITCH_START1,ms>=65000&&ms<70000&&ms%1000<200);
    if(!started && in_menu) {
     unsigned selection=machine.m_cpumem[0xa24b];bool press=ms%400<180;
     send(SWITCH_UP,selection<skill&&press);send(SWITCH_DOWN,selection>skill&&press);send(SWITCH_BUTTON1,selection==skill&&press);
    }
    if(control&&now_cycles>=release&&(playback_clock||ms>=next_poll)){send(__builtin_ctz(control),false);control=0;}
   }
   if(started && ms>=next_poll) {
    next_poll=ms+8;
    if(!control&&pending.ready){if(selected.ready&&selected.window==pending.window){queued=pending.controls;queued_epoch=record_epoch;delivery=ms+(phase+17-ms%17)%17;}pending={};}
   }
   if(queued&&(queued_epoch!=record_epoch||accepted_epoch==record_epoch||record_loading))queued=0;
   if(started&&queued&&ms>=delivery){control=queued;queued=0;fprintf(stderr,"PRESS ms=%u scene=%u step=%u control=%u cutoff=%u\n",ms,loaded_scene,loaded_step,control,machine.m_cpumem[0xa216]);send(__builtin_ctz(control),true);release=now_cycles+3579545/10;++moves;}
  }
  for(unsigned c=0;c<4;c++)if(now_cycles>=irq_next[c]){irq_next[c]+=irq_period[c];machine.do_irq(c);}
  if(now_cycles>=next_nmi) {
   next_nmi+=3579545/50;machine.do_nmi();std::array<uint8_t,1024> view{};
   view[14]=machine.m_cpumem[0xa20e];view[15]=machine.m_cpumem[0xa20f];view[10]=machine.m_cpumem[0xa20a];view[0x16]=machine.m_cpumem[0xa216];view[0x35]=machine.m_cpumem[0xa235];view[0xd4]=machine.m_cpumem[0xa2d4];
   memcpy(view.data()+0xe0,machine.m_cpumem+0xa350,256);
   selected=started&&!record_loading&&accepted_epoch!=record_epoch&&!(machine.m_cpumem[0xa20a]&16)&&player.get_status()==PLAYER_PLAYING?arcade_select_profile(policy,mode==2,view.data()):ArcadeMoveSelection{};
   if(selected.ready&&(!previous_ready||last_window!=selected.window))pending=selected;
   if(!selected.ready)pending={};previous_ready=selected.ready;last_window=selected.window;
  }
  if(ms/1000>=last_second+30){last_second=ms/1000;fprintf(stderr,"ms=%u pc=%04x menu=%u started=%u scene=%u step=%u skill=%u selected=%u lives=%u score=%u inputs=%u moves=%u\n",ms,machine.z80.pc,unsigned(in_menu),unsigned(started),loaded_scene,loaded_step,machine.m_cpumem[0xa2d4],machine.m_cpumem[0xa24b],life,score(),accepted_commands,moves);}
  now_cycles+=z80_step(&machine.z80);if(machine.z80.irq_taken){machine.z80.irq=false;machine.z80.irq_taken=false;}
 }
 fprintf(stderr,"Bounded timeout pc=%04x scene=%u step=%u\n",machine.z80.pc,loaded_scene,loaded_step);return 7;
}
