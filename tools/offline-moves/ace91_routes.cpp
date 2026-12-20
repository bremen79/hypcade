/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* SPDX-License-Identifier: GPL-3.0-or-later */
// Original i86/driver/player from reset. Policy data contains no input times.
#include "ace91_machine.inc"
#include "ace91_policy.inc"
#include <fstream>
#include <sstream>
#include <vector>
static unsigned active_player,data_base,loaded_scene,loaded_step,epoch,accepted,accepted_epoch=~0u;
static unsigned success_score,success_lives;static bool ended,started,loading;
static unsigned readword(unsigned p){return ram[p]|(unsigned(ram[p+1])<<8);}
static unsigned char observe_opcode(unsigned p){
 unsigned off=p&65535;

 if(off==0x831 && (p>>16)==1){active_player=I.base[DS]+I.regs.w[SI];data_base=I.base[DS];if(machine_cycles>=250000000 && ram[active_player+5]>0 && ram[active_player+5]<=9)started=true;}
 if(off==LOADER && (p>>16)==1){++epoch;loading=true;loaded_scene=ram[active_player+1]&127;loaded_step=ram[data_base+STEP];}
 if(off==LOADER_RETURN && (p>>16)==1)loading=false;
 if(off==ACCEPT_STORE && started && (p>>16)==1){++accepted;accepted_epoch=epoch;fprintf(stderr,"ACCEPT scene=%u step=%u target=%u mask=%u current=%u base=%u\n",loaded_scene,loaded_step,I.regs.b[AL],unsigned(~board.banks[0])&255,readword(data_base+CURRENT_FRAME),readword(data_base+BASE_FRAME));}
 if(off==0x86c && started && (p>>16)==1){ended=true;success_score=readword(active_player+6);success_lives=ram[active_player+5];}
 return ram[p&0xfffff];
}
static const Rule *lookup(bool farm){
 const Rule *rows=farm?farm_rules:fewest_rules;unsigned n=farm?sizeof(farm_rules)/sizeof(Rule):sizeof(fewest_rules)/sizeof(Rule);
 for(unsigned i=0;i<n;i++)if(rows[i].scene==loaded_scene&&rows[i].step==loaded_step)return rows+i;
 return nullptr;
}
int main(int argc,char**argv){
 // ROM mode[1=max,2=fewest] trace replay max-seconds
 if(argc!=7)return 2;unsigned level=atoi(argv[6]);if(level<1||level>3)return 2;unsigned mode=atoi(argv[2]),replay=atoi(argv[4]),limit=atoi(argv[5]);if(mode<1||mode>2||replay>1||!limit)return 2;
 FILE*f=fopen(argv[1],"rb");if(!f||fread(ram+0xf0000,1,65536,f)!=65536)return 2;fclose(f);
 if(crc32(0,ram+0xf0000,65536)!=ROM_CRC)return 2;
 for(auto &x:board.EEPROM_9536)x=65535;
 // Persistent operator settings, loaded by the original ROM's EEPROM code.
 for(unsigned i=0;i<50;i++)board.EEPROM_9536[i]=readword(0xf0000+EEPROM_BASE+2*i);
 board.EEPROM_9536[16]=level;
 g_dl2_ver=ACE91_VERSION;g_dl2_euro=ACE91_VERSION==1;player.fields_clock=true;
 i86_init();i86_reset();i86_set_irq_callback(irq_callback);i86_set_pc(0xffff0);ldp1000::reset();
 struct Event{uint64_t cycles;unsigned action,down;};std::vector<Event> events;std::ofstream trace;unsigned expected_score=0,expected_accepted=0;uint64_t expected_hash=0;
 if(replay){std::ifstream in(argv[3]);std::string line;bool footer=false;while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;if(tag=='I'){Event e{};row>>e.cycles>>e.action>>e.down;if(!row||e.action>13||e.down>1||(!events.empty()&&e.cycles<events.back().cycles))return 2;events.push_back(e);}else if(tag=='E'){row>>expected_score>>expected_accepted>>expected_hash;footer=bool(row);}else return 2;}if(!footer)return 2;}else{trace.open(argv[3]);if(!trace)return 2;}
 bool held[14]={};auto send=[&](unsigned action,bool down){if(held[action]==down)return;if(trace)trace<<"I "<<machine_cycles<<' '<<action<<' '<<down<<'\n';held[action]=down;if(down)board.input_enable(action,-1);else board.input_disable(action,-1);};
 auto mask=[&](unsigned controls){for(unsigned b=0;b<4;b++)send(b,(controls&(1<<b))!=0);send(SWITCH_BUTTON1,(controls&16)!=0);};
 unsigned ticks[2]={},pending[2]={},release=0,initial_lives=0;size_t replay_at=0;
 for(unsigned ms=1;ms<=limit*1000&&!quit&&!ended;ms++){
  uint64_t boundary=ms*10000ULL;
  while(machine_cycles<boundary){uint64_t until=std::min(boundary,cpu::event_at);if(until>machine_cycles)machine_cycles+=i86_execute(until-machine_cycles);if(machine_cycles>=cpu::event_at){auto fn=cpu::event;cpu::event_at=UINT64_MAX;if(fn)fn(cpu::arg);}}
  unsigned periods[]={54945,938};for(unsigned i=0;i<2;i++)if(ms>((uint64_t)(ticks[i]+1)*periods[i])/1000){++ticks[i];++pending[i];}
  for(unsigned i=0;i<2;i++)if(pending[i]){board.do_irq(i);--pending[i];break;}player.update();
  if(started&&!initial_lives){initial_lives=ram[active_player+5];if(readword(data_base+DIFFICULTY)!=level){fprintf(stderr,"EEPROM level mismatch: expected %u got %u\n",level,readword(data_base+DIFFICULTY));return 6;}}
  if(started&&!ended&&ram[active_player+5]<initial_lives){fprintf(stderr,"DEATH scene=%u step=%u score=%u\n",loaded_scene,loaded_step,readword(active_player+6));return 3;}
  if(ms%30000==0)fprintf(stderr,"ms=%u pc=%x scene=%u step=%u score=%u accepted=%u frame=%d\n",ms,I.pc,loaded_scene,loaded_step,readword(active_player+6),accepted,player.frame);
  if(replay){while(replay_at<events.size()&&machine_cycles>=events[replay_at].cycles){const auto&e=events[replay_at++];if(machine_cycles!=e.cycles)return 4;send(e.action,e.down);}}
  else if(ms%17==0){
   send(SWITCH_COIN1,ms>=20000&&ms<20136);send(SWITCH_START1,ms>=25000&&ms<25200);
   if(release&&ms>=release){mask(0);release=0;}
   if(started&&player.status==LDP_PLAYING&&!loading&&accepted_epoch!=epoch&&!release){
    const Rule *rule=lookup(mode==1&&readword(active_player+6)<1000);
    if(rule&&rule->control){unsigned slot=rule->window/3,window=rule->window%3,p=data_base+DESCRIPTORS+11*slot;
     unsigned first=ram[p+7];for(unsigned prior=0;prior<window;prior++){
      unsigned prior_target=ram[p+2+prior];if(prior_target!=255&&prior_target!=readword(data_base+DESCRIPTORS-2))first=std::max(first,unsigned(ram[p+8+prior])+1);
     }
     unsigned last=unsigned(ram[p+8+window]),base=readword(data_base+BASE_FRAME),current=readword(data_base+CURRENT_FRAME);
     unsigned middle=first;
     if(last>=first&&current>=base+middle&&current<=base+last){fprintf(stderr,"PRESS scene=%u step=%u control=%u window=%u target=%u tick=%u bounds=%u,%u\n",loaded_scene,loaded_step,rule->control,rule->window,rule->target,current-base,first,last);mask(rule->control);release=ms+100;}
    }
   }
  }
 }
 uint64_t hash=1469598103934665603ULL;auto add=[&](uint64_t v){for(unsigned b=0;b<8;b++){hash=(hash^(v&255))*1099511628211ULL;v>>=8;}};
 for(unsigned i=0;i<65536;i++)add(ram[0x10000+i]);for(unsigned r=I86_IP;r<=I86_DS;r++)add(i86_get_reg(r));add(machine_cycles);add(player.frame);add(accepted);
 bool ok=ended&&success_lives==initial_lives&&(!replay||(success_score==expected_score&&accepted==expected_accepted&&hash==expected_hash&&replay_at==events.size()));
 if(trace)trace<<"E "<<success_score<<' '<<accepted<<' '<<hash<<'\n';
 printf("{\"verified\":%s,\"score\":%u,\"accepted_commands\":%u,\"initial_lives\":%u,\"success_lives\":%u,\"final_hash\":%llu,\"replay\":%s,\"rom_success_branch\":%u}\n",ok?"true":"false",success_score,accepted,initial_lives,success_lives,(unsigned long long)hash,replay?"true":"false",0x86c);return ok?0:5;
}
