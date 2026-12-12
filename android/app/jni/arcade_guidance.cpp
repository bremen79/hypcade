/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* Hypcade adaptation/modification notice (2026-11-08).
 * Original authors and component licenses are retained; see android/MODIFICATIONS.md. */
// SPDX-License-Identifier: GPL-3.0-or-later
// RAM layout knowledge adapted from Jeff Nyman's laser-vault (GPL-3.0),
// commit 1f12c84dfabf3c8e5d028c8804b2f96678c798fa. See Android notices.
#include "arcade_guidance.h"
#include "arcade_signature.h"
#include "arcade_move_catalog.h"
#include "arcade_euro_policy.h"
#include <atomic>
#include <cstring>
#include "arcade_i86_policy.h"
#ifndef HYPSEUS_GUIDANCE_HOST_TEST
#include <jni.h>
#endif

#include "arcade_moves.inc"
#include "arcade_euro_moves.inc"
#include "arcade_i86_moves.inc"

bool arcade_has_calculated_moves(const char *game) {
    if(game)for(const auto &profile:arcade_i86_profiles)if(!strcmp(game,profile.game))return true;
    return game && (arcade_euro_profile(arcade_euro_profiles,ARCADE_COUNT(arcade_euro_profiles),game) || arcade_cine_profile(arcade_cine_profiles,
        ARCADE_COUNT(arcade_cine_profiles),game)!=nullptr);
}

static std::atomic<int> selected_move_policy{1};
void arcade_set_move_policy(int mode) {
    selected_move_policy.store(mode==2 ? 2 : 1,std::memory_order_relaxed);
}
static ArcadeMove decode_cine_profile(const uint8_t *memory, size_t size,
                                      const ArcadeCineProfile *profile) {
    ArcadeMove result;
    if(size<0xa1e0)return result;
    bool fewest=selected_move_policy.load(std::memory_order_relaxed)==2;
    auto selected=arcade_select_profile(profile,fewest,memory+0xa000);
    result.controls=selected.controls;result.ready=selected.ready;result.window=selected.window;
    return result;
}

ArcadeMove arcade_decode_cine(const uint8_t *memory, size_t size, bool ace, unsigned /*frame*/) {
    return decode_cine_profile(memory,size,arcade_cine_profile(arcade_cine_profiles,
        ARCADE_COUNT(arcade_cine_profiles),ace ? "ace" : "dle21"));
}

ArcadeMove arcade_decode_euro(const uint8_t *memory, size_t size, const char *game, unsigned frame) {
    const auto *profile=arcade_euro_profile(arcade_euro_profiles,ARCADE_COUNT(arcade_euro_profiles),game);
    if(!profile)return ArcadeMove{};
    bool fewest=selected_move_policy.load(std::memory_order_relaxed)==2;
    auto selected=arcade_select_euro_move(profile->rules,profile->order[fewest],profile->count[fewest],memory,size,frame,profile->per_player_difficulty);
    ArcadeMove result;
    result.controls=selected.controls;result.ready=selected.ready;result.window=selected.window;
    return result;
}

// Upstream-supported DL2 revisions. A zero gate means ROM-derived overlay
// text, because that revision has no native gameplay prompt routine. Addresses
// come from each ROM's move loader and prompt branch, not translated US RAM.
struct Dl2PromptProfile {
    const char *game;
    int version;
    uint32_t crc;
    unsigned player, records, table, frame, opens, closes, gate, count;
    unsigned items;
};
static const Dl2PromptProfile dl2_prompts[] = {
    {"lair2_211",1,0x9f2660a3U,0x4cb8,0x4ca2,0x5214,0x9564,0x956c,0x9566,0,1192,0x961e},
    {"lair2_300",2,0xdec4f2e3U,0x4bb6,0x4ba0,0x4eca,0x9434,0x943c,0x9436,0,1194,0x94ee},
    {"lair2_314",3,0xaf92b612U,0x50e2,0x50cc,0x53b4,0x9a44,0x9a4c,0x9a46,0,1200,0x9afe},
    {"lair2_315",0,0x13ec0600U,0x50ee,0x50d8,0x53c0,0x9a44,0x9a4c,0x9a46,0,1200,0x9afe},
    {"lair2_316_euro",7,0xd68f1b13U,0x5086,0x5070,0x536a,0x9a36,0x9a3e,0x9a38,0,1200,0x9aee},
    {"lair2_318",5,0x64706492U,0x54b2,0x549c,0x57b2,0x9ef8,0x9f00,0x9efa,0,1200,0x9fb2},
    {"lair2",6,0xe9453a1bU,0x56aa,0x5694,0x5a24,0xa158,0xa160,0xa15a,0x27f9,1200,0xa27a},
    {"lair2_319_euro",8,0xcc23ad9fU,0x5392,0x537c,0x570c,0x9e48,0x9e50,0x9e4a,0x24f1,1200,0x9f68},
    {"lair2_319_span",9,0x4b9a811dU,0x564e,0x5638,0x59ce,0xa168,0xa170,0xa16a,0x27ab,1200,0xa222},
};
static const Dl2PromptProfile *verified_dl2 = nullptr;
static const uint8_t *dl2_memory = nullptr;
static bool dl2_philips_prompt_ready = false;
static const Dl2PromptProfile *dl2_profile(int version) {
    for (const auto &profile : dl2_prompts) if (profile.version == version) return &profile;
    return nullptr;
}

bool arcade_has_move_overlay(const char *game) {
    if (arcade_has_calculated_moves(game)) return true;
    if (game) for (const auto &profile : dl2_prompts)
        if (!profile.gate && !std::strcmp(game,profile.game)) return true;
    return false;
}

ArcadeMove arcade_decode_dl2(const uint8_t *memory, size_t size, int version) {
    ArcadeMove result;
    const auto *profile = dl2_profile(version);
    if (!memory || size < 0x20000 || !profile) return result;
    auto word = [memory](unsigned offset) { return unsigned(memory[0x10000 + offset]) |
        (unsigned(memory[0x10000 + offset + 1]) << 8); };
    // US 3.19 ROM 2780/2790 enters two accepting phases: A160 starts the
    // first; A15C starts the later cue phase. ROM 287c closes at A15A
    // (exclusive). Waiting for A15C can leave only one video frame.
    unsigned frame = word(profile->frame), opens = word(profile->opens), closes = word(profile->closes);
    if (!opens || closes <= opens || frame >= closes || frame + 12 < opens) return result;
    unsigned player = word(profile->player) & 63;
    unsigned record = word(profile->records + 2 * player);
    if (record >= profile->count) return result;
    unsigned address = profile->table + 14 * record;
    if (address + 14 > 0x10000) return result;
    const uint8_t *rec = memory + 0x10000 + address;
    // US 3.19 dispatches input records 0/1 and 4/5 through the same move
    // handler (ROM 1c20). Bit 2 marks a special/exit move, not a death clip.
    if ((rec[0] != 0 && rec[0] != 1 && rec[0] != 4 && rec[0] != 5) ||
        frame < unsigned(rec[2] | (rec[3] << 8))) return result;
    unsigned direction = rec[1];
    if (player < 2) {
        // Native hint selection (US 3.19: 25d4) prefers the current treasure
        // record until this player has collected its scene's item (209c).
        const unsigned treasure = word(profile->player-12);
        if (treasure < profile->count) {
            const auto *item = memory + 0x10000 + profile->table + 14*treasure;
            unsigned scene = rec[12];
            if (scene >= 5 && scene <= 15 && (scene & 1)) --scene;
            unsigned collected = 0;
            for (unsigned at = profile->items; at < profile->items+320; at += 10) {
                if (memory[0x10000+at] == scene && memory[0x10001+at] == rec[13]) {
                    collected = word(at+2+2*player);
                    break;
                }
            }
            if (item[0] == 4 && !collected) direction = item[1];
        }
    }
    switch (direction) {
        case 1: result.controls = 1; break;
        case 3: result.controls = 8; break;
        case 5: result.controls = 2; break;
        case 7: result.controls = 4; break;
        case 10: result.controls = 16; break;
        default: return result;
    }
    result.ready = frame >= opens;
    result.window = (uint64_t(record) << 32) | (uint64_t(opens) << 16) | closes;
    return result;
}

static std::atomic<bool> enabled{false};
static std::atomic<bool> visual_enabled{false};
static std::atomic<bool> watch_mode_enabled{false};
static std::atomic<bool> watch_automation_active{false};
static std::atomic<uint64_t> pending_watch_event{0};
static std::atomic<int> watch_credit_count{-1};
static std::atomic<bool> watch_coin_pending{false};
static std::atomic<bool> watch_game_started{false};
bool arcade_visual_moves_enabled() { return visual_enabled.load(std::memory_order_relaxed); }
bool arcade_watch_mode_enabled() { return watch_mode_enabled.load(std::memory_order_relaxed); }
void arcade_watch_publish_credits(int credits) {
    watch_credit_count.store(credits >= 0 && credits <= 99 ? credits : -1,
                             std::memory_order_release);
}
void arcade_watch_publish_coin_pending(bool pending) {
    watch_coin_pending.store(pending, std::memory_order_release);
}
void arcade_watch_publish_game_started(bool started) {
    watch_game_started.store(started, std::memory_order_release);
}
static std::atomic<uint64_t> published{0};
unsigned arcade_visual_controls() {
    const uint64_t state=published.load(std::memory_order_acquire);
    // Text and audio use the same ready event: no early visual preview.
    return arcade_visual_moves_enabled() && (state & 256) ? unsigned(state) & 31 : 0;
}
bool arcade_guidance_enabled() { return enabled.load(std::memory_order_relaxed); }
// These fields are accessed only by the emulation thread.
static uint64_t previous_window = 0;
static bool previous_ready = false;
static uint32_t sequence = 0;
static void publish(ArcadeMove move) {
    bool new_move = move.ready && (!previous_ready || previous_window != move.window);
    if (new_move) ++sequence;
    previous_ready = move.ready;
    previous_window = move.window;
    // Publish readiness before exposing the event to the Android input thread.
    // Otherwise it can consume the event while still seeing the previous state.
    published.store((uint64_t(sequence) << 32) | (move.ready ? 256 : 0) | move.controls,
                    std::memory_order_release);
    if (!move.ready) pending_watch_event.store(0, std::memory_order_release);
    else if (new_move && watch_automation_active.load(std::memory_order_relaxed))
        pending_watch_event.store((uint64_t(sequence) << 32) | move.controls,
                                  std::memory_order_release);
}

void (*arcade_i86_observer)(unsigned,unsigned,unsigned)=nullptr;
void (*arcade_m80_observer)(unsigned)=nullptr;
static const uint8_t *extra_memory=nullptr;
static const ArcadeI86Profile *i86_profile=nullptr;
static unsigned extra_player=0,extra_base=0,extra_scene=0,extra_step=0;
static unsigned score_players[2] = {}, score_participants = 0;
static uint32_t extra_epoch=0;
static bool extra_loading=true,extra_accepted=false,extra_ended=false;
static bool euro_menu=false,euro_menu_completed=false;
static unsigned extra_word(unsigned at) {
    return unsigned(extra_memory[at])|(unsigned(extra_memory[at+1])<<8);
}
static uint32_t rom_crc(const uint8_t *memory,size_t size) {
    uint32_t crc=~uint32_t(0);
    for(size_t i=0;i<size;++i){crc^=memory[i];for(unsigned b=0;b<8;++b)crc=(crc>>1)^(0xedb88320U&uint32_t(-int(crc&1)));}
    return ~crc;
}
static void observe_i86(unsigned pc,unsigned base,unsigned si) {
    if((pc>>16)!=1 || !i86_profile || base!=0x10000)return;
    const unsigned off=pc&65535;
    // The continue flag is not a game-active flag: a first game keeps it zero.
    if(off==0xa8a) {score_participants=0;score_players[0]=score_players[1]=0;}
    if(off==0xcb4)score_participants=1;
    if(off==0xd64)score_participants=2;
    if(off==0xd02 || off==0xd17 || off==0xeb7)score_participants=0;
    if(off==0xa67 && base+si+11<0x20000) {
        const unsigned number=extra_memory[base+si+3];
        if(number>=1 && number<=2)score_players[number-1]=base+si;
    }
    if(off==0x831) {
        extra_player=base+si;extra_base=base;
        if(extra_player+8>=0x20000)extra_player=0;
        if(extra_ended && extra_player && !extra_word(extra_player+6))extra_ended=false;
    }
    if(!extra_player)return;
    if(off==i86_profile->loader) {
        ++extra_epoch;extra_loading=true;extra_accepted=false;
        extra_scene=extra_memory[extra_player+1]&127;
        extra_step=extra_memory[base+i86_profile->step];publish(ArcadeMove{});
    }
    if(off==i86_profile->loader_return)extra_loading=false;
    if(off==i86_profile->accept_store){extra_accepted=true;publish(ArcadeMove{});}
    if(off==0x86c){extra_ended=true;publish(ArcadeMove{});}
}
static void observe_european_ace(unsigned pc) {
    if(pc==0x1c2d){euro_menu=true;euro_menu_completed=false;extra_ended=false;}
    if(pc==0x1c92 && euro_menu){euro_menu=false;euro_menu_completed=true;}
    if(pc==0x2400) {
        ++extra_epoch;extra_loading=true;extra_accepted=false;
        extra_scene=extra_memory[0xa20e]&127;extra_step=extra_memory[0xa20f]&127;
        publish(ArcadeMove{});
    }
    if(pc==0x2551)extra_loading=false;
    if(pc==0x268d){extra_accepted=true;publish(ArcadeMove{});}
    if(pc==0x23da && extra_scene==24 && extra_step==29){extra_ended=true;publish(ArcadeMove{});}
}
void arcade_prepare_rom_guidance(const char *game,const uint8_t *memory,size_t size,bool display) {
    arcade_i86_observer=nullptr;arcade_m80_observer=nullptr;i86_profile=nullptr;
    score_players[0]=score_players[1]=score_participants=0;
    if(!game || std::strncmp(game,"lair2",5)) {verified_dl2=nullptr;dl2_memory=nullptr;}
    extra_memory=nullptr;extra_player=extra_base=extra_scene=extra_step=extra_epoch=0;
    extra_loading=true;extra_accepted=false;extra_ended=false;euro_menu=euro_menu_completed=false;
    if(!game || !memory || (!display && !arcade_guidance_enabled()))return;
    if(!strcmp(game,"aceeuro") && size>=0xa400) {
        static const uint32_t chips[]={0x41264d46U,0xbc1c70cfU,0xff3f77c7U,0x8c83ac81U,0x03b58fc3U};
        for(unsigned i=0;i<5;++i)if(rom_crc(memory+i*8192,8192)!=chips[i])return;
        extra_memory=memory;arcade_m80_observer=observe_european_ace;
    }
    if(size>=0x100000)for(const auto &profile:arcade_i86_profiles) {
        if(!strcmp(game,profile.game) && rom_crc(memory+0xf0000,65536)==profile.crc) {
            extra_memory=memory;i86_profile=&profile;arcade_i86_observer=observe_i86;break;
        }
    }
}
void arcade_guidance_i86(bool playing,bool coin_pending) {
    if(!arcade_guidance_enabled() || !i86_profile || !extra_memory)return;
    const unsigned level=extra_word(0x10000+i86_profile->difficulty);
    const unsigned lives=extra_player ? extra_memory[extra_player+5] : 0;
    const bool alive=extra_player && lives>0 && lives<=9 && !extra_ended;
    if(arcade_watch_mode_enabled()) {
        const unsigned credits=extra_word(0x10000+i86_profile->credits);
        arcade_watch_publish_credits(level>=1 && level<=3 && credits<=99 ? int(credits) : -1);
        arcade_watch_publish_coin_pending(coin_pending);
        arcade_watch_publish_game_started(alive && playing);
    }
    ArcadeMove move;
    if(alive && playing && !extra_loading && !extra_accepted) {
        auto selected=arcade_select_i86_move(*i86_profile,extra_memory+extra_base,
            extra_scene,extra_step,level,extra_word(extra_player+6),
            selected_move_policy.load(std::memory_order_relaxed)==2,extra_epoch);
        move.controls=selected.controls;move.ready=selected.ready;move.window=selected.window;
    }
    publish(move);
}
static void guidance_european_ace(bool playing) {
    if(!extra_memory || !arcade_m80_observer)return;
    const auto *profile=arcade_cine_profile(arcade_cine_profiles,ARCADE_COUNT(arcade_cine_profiles),"aceeuro");
    const unsigned lives=extra_memory[0xa231]&63;
    const bool alive=euro_menu_completed && lives>0 && lives<=5 && !extra_ended;
    if(arcade_watch_mode_enabled()) {
        const unsigned credit=extra_memory[0xa14b];
        const bool initialized=extra_memory[0xa102]==0xfb && extra_memory[0xa103]==0xed && extra_memory[0xa104]==0x4d;
        arcade_watch_publish_credits(initialized && (credit>>4)<=9 && (credit&15)<=9 ? int((credit>>4)*10+(credit&15)) : -1);
        // The ROM's skill menu acknowledges Start. Confirm its current choice.
        arcade_watch_publish_game_started(euro_menu || (alive && playing));
    }
    ArcadeMove move;
    if(euro_menu && arcade_watch_mode_enabled()) {
        move.controls=16;move.ready=true;move.window=UINT64_C(0xeeee000000000001);
    } else if(alive && playing && !extra_loading && !extra_accepted && !(extra_memory[0xa20a]&16)) {
        uint8_t view[1024]={};
        view[14]=extra_memory[0xa20e];view[15]=extra_memory[0xa20f];view[10]=extra_memory[0xa20a];
        view[0x16]=extra_memory[0xa216];view[0x35]=extra_memory[0xa235];view[0xd4]=extra_memory[0xa2d4];
        memcpy(view+0xe0,extra_memory+0xa350,256);
        auto selected=arcade_select_profile(profile,selected_move_policy.load(std::memory_order_relaxed)==2,view);
        move.controls=selected.controls;move.ready=selected.ready;move.window=selected.window;
    }
    publish(move);
}

void arcade_guidance_cine(const uint8_t *memory, size_t size, const char *game, bool playing, unsigned /*frame*/) {
    if (!enabled.load(std::memory_order_relaxed)) return;
    publish(playing ? decode_cine_profile(memory,size,arcade_cine_profile(arcade_cine_profiles,
        ARCADE_COUNT(arcade_cine_profiles),game)) : ArcadeMove{});
}
void arcade_guidance_dl2(const uint8_t *memory, size_t size, bool supported, bool playing,
                         int version, bool coin_pending) {
    if (!enabled.load(std::memory_order_relaxed)) return;
    const auto *profile = dl2_profile(version);
    supported = supported && profile && profile == verified_dl2 && memory && size >= 0x20000;
    if (arcade_watch_mode_enabled()) {
        auto word = [memory](unsigned at) { return unsigned(memory[0x10000+at]) |
            (unsigned(memory[0x10001+at]) << 8); };
        const unsigned credits = supported ? word(profile->frame-2) : 100;
        const unsigned lives0 = supported ? word(profile->player+2) : 0;
        const unsigned lives1 = supported ? word(profile->player+4) : 0;
        // Watch waits for enough credit to start one player. The scoreboard
        // still displays the unmodified counter.
        unsigned cost = 1;
        if (version == 1 || version == 2) cost = 2;
        if (supported && (version == 3 || version == 0)) {
            const unsigned price = word(version == 3 ? 0x9602 : 0x960e);
            cost = price == 25 ? 1 : price == 75 ? 3 : price == 100 ? 4 : 2;
        }
        arcade_watch_publish_credits(credits > 99 ? -1 : credits < cost ? 0 : int(credits));
        arcade_watch_publish_coin_pending(coin_pending);
        // Older ROMs initialize the lives counters to three during attract.
        // Their first input record confirms Start; initialized lives alone do not.
        const unsigned player = supported ? word(profile->player) : 2;
        const bool active = supported && (profile->gate || (player < 2 &&
            word(profile->records+2*player) > 0));
        arcade_watch_publish_game_started(active && playing &&
            ((lives0 > 0 && lives0 <= 9) || (lives1 > 0 && lives1 <= 9)));
    }
    publish(playing && supported && (version != 8 || dl2_philips_prompt_ready)
        ? arcade_decode_dl2(memory, size, version) : ArcadeMove{});
}
void arcade_guidance_euro(const uint8_t *memory, size_t size, const char *game, bool playing, unsigned frame) {
    if(game && !strcmp(game,"aceeuro")) {
        if(arcade_guidance_enabled())guidance_european_ace(playing);
        return;
    }
    if(!enabled.load(std::memory_order_relaxed) || size<0xa28a ||
        !arcade_euro_profile(arcade_euro_profiles,ARCADE_COUNT(arcade_euro_profiles),game))return;
    unsigned player=memory[0xa152] ? 1 : 0;
    unsigned lives=memory[0xa149+player];
    unsigned record=memory[0xa17a]|(memory[0xa17b]<<8);
    // Both ROMs copy EI; RETI from 0762 to A102 after the RAM self-test
    // (07A3..07AC). Before that, test patterns can masquerade as BCD credits,
    // lives and record IDs. A001 bit 0 distinguishes attract from a match.
    const bool initialized=memory[0xa102]==0xfb && memory[0xa103]==0xed && memory[0xa104]==0x4d;
    const bool match=initialized && !(memory[0xa001]&1);
    bool alive=match && lives>0 && lives<=9 && record>=6 && record<=704;
    if(arcade_watch_mode_enabled()) {
        unsigned credit=memory[0xa14b];
        arcade_watch_publish_credits(initialized && (credit>>4)<=9 && (credit&15)<=9 ? int((credit>>4)*10+(credit&15)) : -1);
        arcade_watch_publish_game_started(alive && playing);
    }
    publish(alive && playing ? arcade_decode_euro(memory,size,game,frame) : ArcadeMove{});
}
void arcade_configure_guidance(int mode, bool cue, bool watch) {
    bool visual=mode==1 || mode==2;
    arcade_set_move_policy(mode);
    visual_enabled.store(visual, std::memory_order_relaxed);
    watch_mode_enabled.store(watch, std::memory_order_relaxed);
    watch_automation_active.store(false, std::memory_order_relaxed);
    pending_watch_event.store(0, std::memory_order_relaxed);
    watch_credit_count.store(-1, std::memory_order_relaxed);
    watch_coin_pending.store(false, std::memory_order_relaxed);
    watch_game_started.store(false, std::memory_order_relaxed);
    enabled.store(visual || cue || watch, std::memory_order_relaxed);
}
bool arcade_hide_dl2_move_text(const char *game, unsigned x, unsigned y, unsigned line) {
    return game && (!std::strcmp(game,"lair2") || !std::strcmp(game,"lair2_319_span")) && x==32 && y==47 && line==2 &&
        arcade_watch_mode_enabled() && !arcade_visual_moves_enabled();
}
uint64_t arcade_guidance_snapshot() {
    return published.load(std::memory_order_acquire);
}
void arcade_set_watch_automation(bool active) {
    if (!active) {
        watch_automation_active.store(false, std::memory_order_release);
        pending_watch_event.store(0, std::memory_order_release);
        return;
    }
    pending_watch_event.store(0, std::memory_order_relaxed);
    watch_automation_active.store(true, std::memory_order_release);
}
void arcade_request_current_watch_move() {
    uint64_t state = published.load(std::memory_order_acquire);
    if ((state & UINT64_C(256)) && (state & UINT64_C(31))) {
        uint64_t expected = 0;
        pending_watch_event.compare_exchange_strong(expected,
            (state & UINT64_C(0xffffffff00000000)) | (state & 31),
            std::memory_order_release, std::memory_order_relaxed);
    }
}
uint64_t arcade_take_watch_move() {
    uint64_t event = pending_watch_event.exchange(0, std::memory_order_acq_rel);
    uint64_t current = published.load(std::memory_order_acquire);
    if (!(current & 256) || (current >> 32) != (event >> 32) || (current & 31) != (event & 31)) return 0;
    return event;
}
#ifndef HYPSEUS_GUIDANCE_HOST_TEST
extern "C" JNIEXPORT void JNICALL
Java_org_hypseus_android_HypseusActivity_nativeEnableGuidance(JNIEnv *, jclass, jint mode,
                                                              jboolean cue, jboolean watch) {
    arcade_configure_guidance(mode, cue, watch);
}
extern "C" JNIEXPORT jint JNICALL
Java_org_hypseus_android_HypseusActivity_nativeWatchCredits(JNIEnv *, jclass) {
    return watch_credit_count.load(std::memory_order_acquire);
}
extern "C" JNIEXPORT jboolean JNICALL
Java_org_hypseus_android_HypseusActivity_nativeWatchCoinPending(JNIEnv *, jclass) {
    return watch_coin_pending.load(std::memory_order_acquire) ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT jboolean JNICALL
Java_org_hypseus_android_HypseusActivity_nativeWatchGameStarted(JNIEnv *, jclass) {
    return watch_game_started.load(std::memory_order_acquire) ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT jlong JNICALL
Java_org_hypseus_android_HypseusActivity_nativeGuidance(JNIEnv *, jclass) {
    return static_cast<jlong>(arcade_guidance_snapshot());
}
extern "C" JNIEXPORT void JNICALL
Java_org_hypseus_android_HypseusActivity_nativeSetWatchAutomation(JNIEnv *, jclass, jboolean active) {
    arcade_set_watch_automation(active);
}
extern "C" JNIEXPORT void JNICALL
Java_org_hypseus_android_HypseusActivity_nativeRequestCurrentWatchMove(JNIEnv *, jclass) {
    arcade_request_current_watch_move();
}
extern "C" JNIEXPORT jlong JNICALL
Java_org_hypseus_android_HypseusActivity_nativeTakeWatchMove(JNIEnv *, jclass) {
    return static_cast<jlong>(arcade_take_watch_move());
}
#endif

bool arcade_dl2_busy_low() {
    return verified_dl2 && verified_dl2->version >= 1 && verified_dl2->version <= 3;
}

void arcade_prepare_dl2_eeprom(uint16_t &marker) {
    // European 3.16 writes 1239h but checks for 1237h at 3c34.
    if (verified_dl2 && verified_dl2->version == 7 && marker == 0x1239) marker = 0x1237;
}

bool arcade_configure_dl2_moves(uint8_t *memory, size_t size, bool visual,
                                const char *game, int version) {
    verified_dl2 = nullptr;
    dl2_memory = nullptr;
    dl2_philips_prompt_ready = false;
    const auto *profile = dl2_profile(version);
    if (!memory || size < 0x100000 || !game || !profile ||
        (std::strcmp(game,"lair2") && std::strcmp(game,profile->game)) ||
        rom_crc(memory+0xf0000,65536) != profile->crc) return false;
    verified_dl2 = profile;
    dl2_memory = memory;
    if (!profile->gate) return true; // Older ROMs are read-only guidance sources.
    // Each 3.19 ROM has the same two branches at revision-specific addresses.
    // Bypass difficulty/assistance for On; skip text entirely for Off.
    const unsigned gate = 0xf0000 + profile->gate;
    memory[gate] = visual ? 0x90 : 0x7d;
    memory[gate+1] = visual ? 0x90 : 0x55;
    memory[gate+11] = visual ? 0x90 : 0xeb;
    memory[gate+12] = visual ? 0x90 : 0x4a;
    return true;
}

bool arcade_decode_dl2_philips_text(const uint8_t *command, size_t size, char (&text)[32]) {
    // Euro 3.19 ROM 049e emits D/W{row:02}{column:02}@text@.
    // Gameplay changes the text origin to row 08; its third line is row 11.
    if (!verified_dl2 || verified_dl2->version != 8 || !command) return false;
    if (size == 5 && !std::memcmp(command,"D/HCL",5)) {
        dl2_philips_prompt_ready = false;text[0]=0;return true;
    }
    if (size < 9 || size > 40 || std::memcmp(command,"D/W1107@",8) || command[size-1] != '@') return false;
    const size_t length = size-9;
    if (length >= sizeof(text)) return false;
    for (size_t i=0; i<length; ++i) if (command[8+i]<32 || command[8+i]>126) return false;
    std::memcpy(text,command+8,length);text[length]=0;
    size_t trimmed=length;while (trimmed && text[trimmed-1]==' ') --trimmed;
    const bool move = (trimmed==4 && (!std::memcmp(text,"LEFT",4) || !std::memcmp(text,"DOWN",4))) ||
        (trimmed==5 && (!std::memcmp(text,"RIGHT",5) || !std::memcmp(text,"SWORD",5))) ||
        (trimmed==2 && !std::memcmp(text,"UP",2));
    if (!move && trimmed) return false; // Credits share this native text row.
    // Philips text transmission blocks the ROM's polling loop. Release Watch's
    // event after the actual prompt is sent, so a short press cannot expire
    // while the ROM is still transmitting text. Acceptance times stay intact.
    dl2_philips_prompt_ready = move;
    if (!arcade_visual_moves_enabled()) text[0]=0;
    return true;
}

// Share revision pins and player addresses with the live ROM decoder. Reads only.
bool arcade_read_scoreboard(const uint8_t *memory,size_t size,ScoreboardState &state) {
    state = ScoreboardState{};
    if (!memory || size<0xa400) return false;
    const auto word=[memory](unsigned at){return unsigned(memory[at])|(unsigned(memory[at+1])<<8);};
    if (verified_dl2 && memory==dl2_memory && size>=0x20000) {
        const auto &p=*verified_dl2;
        state.players=word(0x10000+p.player-4);
        for(unsigned i=0;i<2;++i) {
            state.lives[i]=word(0x10000+p.player+2+2*i);
            state.score[i]=word(0x10000+p.player+6+2*i)/10;
        }
        state.credits=word(0x10000+p.frame-2);
        return true;
    }
    if (memory!=extra_memory) return false;
    if (i86_profile) {
        if(size<0x20000)return false;
        // SA91 allocates player records on the original ROM stack. Observe their
        // initialization, rather than assuming fixed stack addresses.
        state.players=score_participants;
        for(unsigned i=0;i<2;++i)if(score_players[i]) {
            state.lives[i]=memory[score_players[i]+5];
            state.score[i]=word(score_players[i]+6);
        }
        state.credits=word(0x10000+i86_profile->credits);
        return true;
    }
    if (arcade_m80_observer) {
        // European SA's 1E41 routine converts these binary scores to the common
        // BCD display cells. Read the live counters between those screen updates.
        if((memory[0xa231]&63) || (memory[0xa239]&63))state.players=memory[0xa247];
        for(unsigned i=0;i<2;++i) {
            const unsigned at=0xa230+8*i;
            state.lives[i]=memory[at+1]&63;
            state.score[i]=word(at+2)|(unsigned(memory[at+4])<<16);
        }
        const unsigned credit=memory[0xa14b];
        state.credits=(credit>>4)<=9 && (credit&15)<=9 ? (credit>>4)*10+(credit&15) : 100;
        return true;
    }
    return false;
}
bool arcade_read_ace_skill(unsigned &level) {
    if(!extra_memory || !arcade_m80_observer)return false;
    level=extra_memory[0xa2d4];
    ScoreboardState state;
    return level<3 && euro_menu_completed && arcade_read_scoreboard(extra_memory,0x10000,state) && state.players>0 && state.players<=2;
}
