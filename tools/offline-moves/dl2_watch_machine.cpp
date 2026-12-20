/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
// SPDX-License-Identifier: GPL-3.0-or-later
// Headless adapter around the original Hypseus i86, DL2 ports and Sony/Philips protocols.
// Watch uses the original driver. DL2_SCORE_TEST is an independent offline player.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <deque>
#include <algorithm>
#include <string>
#include <SDL3/SDL.h>
#include "../../android/app/jni/arcade_dl2.h"
#include <jni.h>
#include <zlib.h>
#undef OF
#include "../../android/app/jni/arcade_guidance.h"
#include <plog/Log.h>
#define GAME_H
#define LDP_PRE_H
#define BITMAP_H
#define HYPSEUS_H
#define FRAME_SIZE 5
#define FRAME_ARRAY_SIZE 6
#define NUM_COIN_SLOTS 2
#define DL2_BUF_SIZE 1024
#define DL2_IER 1
#define DL2_IIR 2
#define DL2_LCR 3
#define DL2_MCR 4
#define DL2_LSR 5
#define DL2_MSR 6
#define DL2_CTS 0x10
#define DL2_DSR 0x20
static uint8_t ram[1<<20];
static uint64_t machine_cycles=0;
static bool quit=false;
void set_quitflag() {quit=true;}
namespace sound { void write_ctrl_data(int,int,int) {} void play(int) {} }
static int g_sound_map[100]={0};
static bool g_dl2_euro=false;
static int g_dl2_ver=6;
static unsigned scene_at=0x56aa,records_at=0x5694,table_at=0x5a24,frame_at=0xa158,opens_at=0xa160,closes_at=0xa15a;
enum { SWITCH_UP,SWITCH_DOWN,SWITCH_LEFT,SWITCH_RIGHT,SWITCH_BUTTON1,SWITCH_BUTTON2,SWITCH_BUTTON3,SWITCH_COIN1,SWITCH_START1,SWITCH_PAUSE,SWITCH_EXIT,SWITCH_SERVICE,SWITCH_START2,SWITCH_COIN2 };
static int g_dl2_irq_val=0;
class Dl2Machine { public:
 uint8_t (&m_cpumem)[1<<20]=ram;
 const char *m_shortgamename="lair2";
 bool m_video_overlay_needs_update=false,m_game_uses_video_overlay=false;
 void update_android_scoreboard() {}
 uint8_t banks[2]={255,1};
 unsigned m_uSerialBufSize=0,m_uCoinCount[2]={0,0};
 bool m_serial_int_enabled=false,m_prefer_samples=false,m_sample_trigger=false;
 int m_soundchip_id=0;
 uint8_t m_u8SerialBuf[1024]={0},m_port61_val=0;
 uint16_t EEPROM_9536[128]={0};
 uint8_t cpu_mem_read(uint32_t p) { return ram[p&0xfffff]; }
 void cpu_mem_write(uint32_t,uint8_t);
 void do_irq(unsigned);
 void input_enable(uint8_t,int8_t);
 void input_disable(uint8_t,int8_t);
 uint8_t port_read(uint16_t);
 void port_write(uint16_t,uint8_t);
 void EEPROM_9536_write(uint8_t);
 void update_pc(uint32_t) {}
 const char *get_shortgamename() {return m_shortgamename;}
 SDL_Surface *get_active_video_overlay() {return nullptr;}
 void set_video_overlay_needs_update(bool) {}
 void blit() {}
};
static Dl2Machine board;
static Dl2Machine *g_game=&board;
enum {LDP_ERROR,LDP_SEARCHING,LDP_STOPPED,LDP_PLAYING,LDP_PAUSED};
class Player { public:
 int status=LDP_PLAYING,frame=0,target=0;
 double fraction=0; uint64_t last=0,seek_at=UINT64_MAX;
 unsigned seek_ms=0;
#ifdef DL2_SCORE_TEST
 // Fixed latency witnesses use the 1x, 29.97 fps branch of ldp::pre_think.
 const char *seeks=getenv("DL2_SEEKS_MS");
 bool fields_clock=seeks || getenv("DL2_INPUT_TIMING");
#else
 bool fields_clock=false;
#endif
 unsigned ms=0,blanks=0,fields=0;
 bool waiting=false;
 void update_fields() {
  ++ms;
  if(!blanks || ms>=(blanks+1ULL)*1000000/59940) {
   ++blanks;
   fields=waiting?0:fields+1;
   waiting=false;
  }
  if(status==LDP_PLAYING && fields>1) {++frame;fields=0;}
 }
 void update() {
  if(status==LDP_SEARCHING && machine_cycles>=seek_at) {status=LDP_PAUSED;frame=target;fraction=0;seek_at=UINT64_MAX;}
  if(fields_clock) {update_fields();return;}
  if(status==LDP_PLAYING) {fraction+=(machine_cycles-last)*29.97/10000000.;unsigned d=(unsigned)fraction;frame+=d;fraction-=d;}
  last=machine_cycles;
 }
 int get_current_frame() {return frame;}
 int get_status() {return status;}
 void pre_play() {
  if(fields_clock && status!=LDP_PLAYING)waiting=true;
  last=machine_cycles;status=LDP_PLAYING;
 }
 void pre_pause() {status=LDP_PAUSED;}
 bool pre_search(const char *s,bool) {
  target=atoi(s);status=LDP_SEARCHING;
#ifdef DL2_SCORE_TEST
  if(seeks) {
   char *end;
   seek_ms=strtoul(seeks,&end,10);
   if(end==seeks || (*end && *end!=','))return false;
   seeks=end+(*end==',');
   fprintf(stderr,"SEEK %d %u\n",target,seek_ms);
  }
#endif
  seek_at=machine_cycles+seek_ms*10000ULL;return true;
 }
 unsigned get_discvideo_width() {return 640;}
 void disable_audio1() {} void disable_audio2() {} void enable_audio1() {} void enable_audio2() {}
};
static Player player;
static Player *g_ldp=&player;
namespace cpu {
 static uint64_t event_at=UINT64_MAX;static void (*event)(void*)=nullptr;static void *arg;
 Uint32 get_hz(int) {return 10000000;}
 void set_event(int,unsigned delay,void(*f)(void*),void *a) {event_at=machine_cycles+delay;event=f;arg=a;}
}
static std::string philips_text;
namespace video {const int OVERLAY_LDP1450_LINE_SPACING=10;template<class... T> void draw_singleline_LDP1450(T...) {}
 void queue_ldp1450_line(unsigned slot,const char *text,int,int) {if(slot==14)philips_text=text;}
}

#include "../../src/cpu/x86/i86.cpp"
uint8_t *OP_ROM=ram,*OP_RAM=ram;
offs_t memory_amask=0xfffff;
int mame_debug=0;
void printline(const char *,...) {}
void logerror(const char *,...) {}
unsigned char cpu_getactivecpu() {return 0;}
std::string fmt(const std::string format,...) {char buf[512];va_list a;va_start(a,format);vsnprintf(buf,sizeof buf,format.c_str(),a);va_end(a);return buf;}
#include "../../src/ldp-in/ldp1000.cpp"
#define __ANDROID__ 1
#include "../../src/ldp-in/vp932.h"
#include "dl2_vp932.inc"
#undef __ANDROID__
#include "dl2_driver.inc"
#include "../../android/app/jni/arcade_guidance.h"
static unsigned word(unsigned offset) {return ram[0x10000+offset]|(ram[0x10001+offset]<<8);}
static unsigned irq_count[256]={0};
static int irq_callback(int) {++irq_count[g_dl2_irq_val];i86_set_irq_line(0,CLEAR_LINE);return g_dl2_irq_val;}

struct QueuedInput {int action;bool down;};
static std::deque<QueuedInput> input_queue;
static uint64_t elapsed_ms;
static unsigned irq_ticks[2]={0,0},pending_irq[2]={0,0};
static unsigned input_phase,initial_lives,losses,moves_count;
static bool started,finished,failed;
static unsigned final_record,final_frame;
static unsigned omit_move,omitted;
static unsigned text_prompts,text_before_open,text_after_close,prompt_mismatches,treasure_prompts;
static char previous_text[128]={0};
static void observe_text() {
 const bool overlay=arcade_has_move_overlay(board.m_shortgamename);
 static char overlay_text[2]={0,0};
 overlay_text[0]=char(arcade_visual_controls());
 const char *text=overlay ? overlay_text : g_dl2_euro ? philips_text.c_str() : ldp1000::g_LDP1450_Strings[2].String;
 if(strcmp(text,previous_text)==0)return;
 strcpy(previous_text,text);
 if(!started)return;
 bool visible=false;for(const char *p=text;*p;p++)if(*p!=' ')visible=true;
 if(!visible)return;
 ++text_prompts;
 text_before_open+=word(frame_at)<word(opens_at);
 text_after_close+=word(frame_at)>=word(closes_at);
 unsigned expected=arcade_visual_controls();
 if(!overlay) {
  expected=0;
  std::string hint(text);while(!hint.empty() && hint.back()==' ')hint.pop_back();
  hint.erase(0,hint.find_first_not_of(' '));
  const char *names[]={"UP","DOWN","LEFT","RIGHT","SWORD"};
  const char *spanish[]={"ARRIBA","ABAJO","IZQUIERDA","DERECHA","ESPADA"};
  for(unsigned i=0;i<5;i++)if(hint==(g_dl2_ver==9?spanish[i]:names[i]))expected=1U<<i;
 }
 auto decoded=arcade_decode_dl2(ram,sizeof ram,g_dl2_ver);
 if(!expected || !decoded.ready || decoded.controls!=expected)++prompt_mismatches;
 unsigned record=word(records_at+2*(word(scene_at)&63));
 if(expected && record<1200) {
  unsigned ordinary=ram[0x10000+table_at+14*record+1];
  unsigned normal=ordinary==1?1:ordinary==3?8:ordinary==5?2:ordinary==7?4:ordinary==10?16:0;
  if(expected!=normal)++treasure_prompts;
 }
}
static unsigned score() {return word(scene_at+6)/10;}
#ifdef DL2_SCORE_TEST
#include "dl2_score_player.h"
#endif

extern "C" JNIEXPORT jboolean JNICALL Java_org_hypseus_android_HypseusActivity_nativeEmulatorReady(JNIEnv*,jclass) {
 return elapsed_ms>=17;
}
extern "C" JNIEXPORT void JNICALL Java_org_hypseus_android_HypseusActivity_nativeArcadeInput(JNIEnv*,jclass,jint action,jboolean down) {
#ifdef DL2_SCORE_TEST
 if(action<5)return; // Java still handles coins and Start.
#endif
 if(started && down && action<5 && !omitted &&
    ((omit_move==1 && moves_count==0) ||
     (omit_move==2 && word(records_at+2*(word(scene_at)&63))==final_record))) {
  ++omitted;return;
 }
 if(getenv("HYPCADE_WATCH_TRACE"))fprintf(stderr,"JAVA ms=%llu action=%d down=%d frame=%u oldmask=%u pc=%x\n",(unsigned long long)elapsed_ms,action,down,word(frame_at),word(0xa1f0),i86_get_pc());
 input_queue.push_back({action,down!=0});
}
extern "C" JNIEXPORT jboolean JNICALL Java_org_hypseus_android_NativeRomMachine_init(JNIEnv *env,jclass,jstring path,jint level,jint seek,jint phase,jint omit) {
 const char *filename=env->GetStringUTFChars(path,nullptr);
 FILE *rom=fopen(filename,"rb");env->ReleaseStringUTFChars(path,filename);
 if(!rom || fread(ram+0xf0000,1,65536,rom)!=65536) {if(rom)fclose(rom);return false;}fclose(rom);
 const uint32_t crc=crc32(0,ram+0xf0000,65536);
 unsigned eeprom_at=0x9c14,record_count=1200;
 int difficulty_index=14;
 switch(crc) {
 case 0x9f2660a3:
  g_dl2_ver=1;board.m_shortgamename="lair2_211";
  scene_at=0x4cb8;records_at=0x4ca2;table_at=0x5214;frame_at=0x9564;opens_at=0x956c;closes_at=0x9566;
  eeprom_at=0x4d16;record_count=1192;difficulty_index=-1;break;
 case 0xdec4f2e3:
  g_dl2_ver=2;board.m_shortgamename="lair2_300";
  scene_at=0x4bb6;records_at=0x4ba0;table_at=0x4eca;frame_at=0x9434;opens_at=0x943c;closes_at=0x9436;
  eeprom_at=0x9066;record_count=1194;difficulty_index=-1;break;
 case 0xaf92b612:
  g_dl2_ver=3;board.m_shortgamename="lair2_314";
  scene_at=0x50e2;records_at=0x50cc;table_at=0x53b4;frame_at=0x9a44;opens_at=0x9a4c;closes_at=0x9a46;
  eeprom_at=0x95a4;difficulty_index=10;break;
 case 0x13ec0600:
  g_dl2_ver=0;board.m_shortgamename="lair2_315";
  scene_at=0x50ee;records_at=0x50d8;table_at=0x53c0;frame_at=0x9a44;opens_at=0x9a4c;closes_at=0x9a46;
  eeprom_at=0x95b0;difficulty_index=10;break;
 case 0xd68f1b13:
  g_dl2_ver=7;g_dl2_euro=true;board.m_shortgamename="lair2_316_euro";
  scene_at=0x5086;records_at=0x5070;table_at=0x536a;frame_at=0x9a36;opens_at=0x9a3e;closes_at=0x9a38;
  eeprom_at=0x955a;difficulty_index=13;break;
 case 0x64706492:
  g_dl2_ver=5;board.m_shortgamename="lair2_318";
  scene_at=0x54b2;records_at=0x549c;table_at=0x57b2;frame_at=0x9ef8;opens_at=0x9f00;closes_at=0x9efa;
  eeprom_at=0x99a2;break;
 case 0xcc23ad9f:
  g_dl2_ver=8;g_dl2_euro=true;board.m_shortgamename="lair2_319_euro";
  scene_at=0x5392;records_at=0x537c;table_at=0x570c;frame_at=0x9e48;opens_at=0x9e50;closes_at=0x9e4a;eeprom_at=0x98fc;break;
 case 0x4b9a811d:
  g_dl2_ver=9;board.m_shortgamename="lair2_319_span";
  scene_at=0x564e;records_at=0x5638;table_at=0x59ce;frame_at=0xa168;opens_at=0xa170;closes_at=0xa16a;eeprom_at=0x9bbe;break;
 case 0xe9453a1b:break;
 default:return false;
 }
 if(level<-1 || level>4 || seek<0 || phase<0 || phase>16)return false;
 const unsigned eeprom_words=(g_dl2_ver>=0 && g_dl2_ver<=3) ? 50 : 60;
 for(unsigned i=0;i<eeprom_words;i++)board.EEPROM_9536[i]=ram[0xf0000+eeprom_at+2*i]|(ram[0xf0001+eeprom_at+2*i]<<8);
 if(difficulty_index>=0)board.EEPROM_9536[difficulty_index]=level;
#ifdef DL2_SCORE_TEST
 score_player.init(record_count,eeprom_at,difficulty_index,level);
#endif
 player.seek_ms=seek;input_phase=phase;omit_move=omit;
 // Derive the completion clip from the last exit record in this revision's table.
 for(unsigned i=0;i<record_count;i++)if(ram[0xf0000+table_at+14*i]==5) {
  final_record=i;final_frame=ram[0xf0004+table_at+14*i]|(ram[0xf0005+table_at+14*i]<<8);
 }
 bool prompts=true;
#ifdef DL2_SCORE_TEST
 prompts=!getenv("DL2_HINTS_OFF");
#endif
 const auto *profile=verify_dl2_rom(ram,sizeof ram,board.m_shortgamename,g_dl2_ver);
 if(!profile)return false;
 arcade_configure_dl2_moves(ram,profile,prompts);
 if(level==-1)memset(board.EEPROM_9536,0,sizeof board.EEPROM_9536);
 arcade_prepare_dl2_eeprom(board.EEPROM_9536[0]);
 if(g_dl2_ver==6)patch_driver();
 arcade_configure_guidance(1,false,true);
 i86_init();i86_reset();i86_set_irq_callback(irq_callback);i86_set_pc(0xffff0);ldp1000::reset();
 return true;
}
extern "C" JNIEXPORT void JNICALL Java_org_hypseus_android_NativeRomMachine_advanceTo(JNIEnv*,jclass,jlong target) {
 while(elapsed_ms<(uint64_t)target && !quit && !finished && !failed) {
  ++elapsed_ms;uint64_t boundary=elapsed_ms*10000ULL;
  while(machine_cycles<boundary) {
   uint64_t until=std::min(boundary,cpu::event_at);
   if(until>machine_cycles)machine_cycles+=i86_execute((unsigned)(until-machine_cycles));
   if(machine_cycles>=cpu::event_at) {auto f=cpu::event;cpu::event_at=UINT64_MAX;if(f)f(cpu::arg);}
  }
  // Match cpu.cpp: 1ms interleaving, rounded microperiods, one IRQ per ms,
  // timer before serial; deferred serial IRQs remain pending.
  const unsigned periods[]={54945,938};
  for(unsigned i=0;i<2;i++) {
   if(elapsed_ms>((uint64_t)(irq_ticks[i]+1)*periods[i])/1000) {++irq_ticks[i];++pending_irq[i];}
  }
  for(unsigned i=0;i<2;i++)if(pending_irq[i]) {board.do_irq(i);--pending_irq[i];break;}
  player.update();observe_text();
  // Match SDL_check_input's >16ms throttle, not immediate switch mutation.
  if((elapsed_ms+input_phase)%17==0) {
#ifdef DL2_SCORE_TEST
   score_player.poll();
#endif
   while(!input_queue.empty()) {
    auto input=input_queue.front();input_queue.pop_front();
    if(getenv("HYPCADE_WATCH_TRACE"))fprintf(stderr,"DELIVER ms=%llu action=%d down=%d frame=%u oldmask=%u pc=%x\n",(unsigned long long)elapsed_ms,input.action,input.down,word(frame_at),word(0xa1f0),i86_get_pc());
    if(input.down)board.input_enable(input.action,-1);else board.input_disable(input.action,-1);
    if(started && input.down && input.action<5)++moves_count;
   }
  }
  unsigned lives=word(scene_at+2);
  if(!started && lives>0 && lives<=9 && word(records_at)>0) {started=true;initial_lives=lives;}
  if(started) {
   unsigned record=word(records_at+2*(word(scene_at)&63));
   if(lives<initial_lives) {++losses;failed=true;}
   // A death seek can also pass the ending's frame number. Require the actual
   // final record and its end boundary, with every starting life intact.
   if(!failed && record==final_record && lives==initial_lives &&
      player.status==LDP_PLAYING && player.frame>=(int)final_frame &&
      player.frame<=(int)final_frame+2)finished=true;
  }
 }
}
extern "C" JNIEXPORT jint JNICALL Java_org_hypseus_android_NativeRomMachine_status(JNIEnv*,jclass) {
 return finished?1:failed?-1:quit?-2:0;
}
extern "C" JNIEXPORT jstring JNICALL Java_org_hypseus_android_NativeRomMachine_summary(JNIEnv *env,jclass) {
#ifdef DL2_SCORE_TEST
 if(finished||failed)fprintf(stderr,"END %u %u\n",word(scene_at+6),score_player.repeats);
#endif
 char text[640];snprintf(text,sizeof text,"{\"complete\":%s,\"no_life_loss\":%s,\"moves\":%u,\"score\":%u,\"lives\":%u,\"milliseconds\":%llu,\"frame\":%u,\"actual_frame\":%d,\"record\":%u,\"opens\":%u,\"closes\":%u,\"pc\":%u,\"losses\":%u,\"omitted\":%u,\"text_prompts\":%u,\"text_before_open\":%u,\"text_after_close\":%u,\"prompt_mismatches\":%u,\"treasure_prompts\":%u}",
  finished?"true":"false",losses?"false":"true",moves_count,score(),word(scene_at+2),(unsigned long long)elapsed_ms,word(frame_at),player.frame,word(records_at+2*(word(scene_at)&63)),word(opens_at),word(closes_at),i86_get_pc(),losses,omitted,text_prompts,text_before_open,text_after_close,prompt_mismatches,treasure_prompts);
 return env->NewStringUTF(text);
}
