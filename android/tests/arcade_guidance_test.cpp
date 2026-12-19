/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
#include "arcade_guidance.h"
#include "arcade_lives.h"
#include "arcade_signature.h"
#include "arcade_move_policy.h"
#include "arcade_euro_policy.h"
#include "arcade_i86_policy.h"
#include "android_philips_text.h"
#include <string>
#include <vector>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static bool configure_dl2(uint8_t *memory, size_t size, bool visual,
                          const char *game = "lair2", int version = 6) {
    const auto *profile = verify_dl2_rom(memory, size, game, version);
    arcade_configure_dl2_moves(memory, profile, visual);
    return profile != nullptr;
}

int main(int argc, char **argv) {
    for (int lives : {3, 5, 0}) {
        for (unsigned raw = 0; raw < 256; ++raw) {
            uint8_t a = raw, b = raw;
            arcade_lives::classic(a, b, false, lives);
            assert(a == ((raw & ~32u) | (lives == 5 ? 32 : 0)));
            assert(b == ((raw & ~4u) | (lives ? 0 : 4)));
            a = b = raw;
            arcade_lives::classic(a, b, true, lives);
            assert(a == ((raw & ~2u) | (lives == 5 ? 0 : 2)));
            assert(b == ((raw & ~32u) | (lives ? 32 : 0)));
            b = raw;
            arcade_lives::european(b, "lair_ita", lives);
            assert(2 + ((~b >> 4) & 3) == (lives ? lives : 3));
            assert((b & 0xcf) == (raw & 0xcf));
        }
    }
    assert(arcade_lives::euroDeath("aceeuro", 0xa239, 0xc3, 0xc2));
    assert(arcade_lives::euroDeath("laireuro", 0xa149, 3, 2));
    assert(!arcade_lives::euroDeath("laireuro", 0xa231, 3, 2));
    assert(!arcade_lives::euroDeath("aceeuro", 0xa231, 0xc3, 0));
    assert(!arcade_lives::euroDeath("lair_d2", 0xa14b, 3, 2));
    {
        PhilipsText page;
        std::string output[PhilipsText::rows];
        auto send=[&](const char *command,const char *replacement=nullptr) {
            return page.apply(reinterpret_cast<const uint8_t*>(command),std::strlen(command),
                [&](unsigned row,const char *text){output[row]=text;},replacement);
        };
        assert(send("D/W0305@Score 1234@"));
        assert(output[3].substr(5,10)=="Score 1234");
        assert(send("D/W0405@3 Lives@"));
        assert(send("D/W0305@      @") && output[3].substr(5,6)=="      ");
        assert(output[4].substr(5,7)=="3 Lives");
        assert(send("D/E0") && output[4].empty());
        assert(send("D/W0505@HIGH SCORE@") && output[5].empty());
        assert(send("D/W0605@A\023A@"));
        assert(send("D/E1") && output[5].substr(5,10)=="HIGH SCORE");
        assert(output[6][6]==0x13);
        assert(!send("D/W9900@bad@") && !send("D/W0439@overflow@"));
        assert(send("D/W1107@SWORD@","") && output[11].find("SWORD")==std::string::npos);
        assert(send("D/W1107@CREDIT 1@") && output[11].substr(7,8)=="CREDIT 1");
        assert(send("D/HCL"));
        for(auto &line:output)assert(line.empty());
    }
    if (argc == 4) {
        const bool euro_ace=!std::strcmp(argv[2],"aceeuro");
        const bool euro91=!std::strcmp(argv[2],"ace91_euro");
        std::vector<uint8_t> memory(0x100000,0);
        FILE *file=std::fopen(argv[1],"rb");assert(file);
        const unsigned length=euro_ace?40960:65536, origin=euro_ace?0:0xf0000;
        assert(std::fread(memory.data()+origin,1,length,file)==length);std::fclose(file);
        arcade_configure_guidance(0,false,false);
        arcade_prepare_rom_guidance(argv[2],memory.data(),memory.size(),true);
        ScoreboardState state;
        assert(arcade_read_scoreboard(memory.data(),memory.size(),state));
        auto word=[&](unsigned at,unsigned n){memory[at]=n&255;memory[at+1]=n>>8;};
        if(euro_ace) {
            memory[0xa247]=2;memory[0xa231]=0x82;memory[0xa239]=0x81;
            word(0xa232,1234);word(0xa23a,5678);memory[0xa14b]=0x42;
            assert(arcade_read_scoreboard(memory.data(),memory.size(),state));
            assert(state.players==2 && state.score[0]==1234 && state.score[1]==5678);
            assert(state.lives[0]==2 && state.lives[1]==1 && state.credits==42);
            assert(arcade_m80_observer);
            arcade_m80_observer(0x1c2d);arcade_m80_observer(0x1c92);
            for(unsigned skill=0;skill<3;++skill) {
                memory[0xa2d4]=skill;unsigned level=99;
                assert(arcade_read_ace_skill(level) && level==skill);
            }
            memory[0xa2d4]=3;unsigned level=99;assert(!arcade_read_ace_skill(level));
            memory[0xa231]=memory[0xa239]=0;
        } else {
            assert(arcade_i86_observer);
            for (int lives : {3, 5, 0}) {
                auto copy = memory;
                assert(arcade_lives::ace91(copy.data() + origin, lives));
                assert(copy[origin + 0xa6f] == (lives ? lives : 3));
                assert(copy[origin + 0xd91] == (lives ? lives : 3));
                assert(copy[origin + 0x882] == (lives ? 0xfe : 0x90));
            }
            const unsigned shift=euro91?0x280:0, data=0x10000;
            arcade_i86_observer(data+0xd64,data,0);
            // Initialization hook runs after the ROM writes the participant ID.
            for(unsigned i=0;i<2;i++) {
                const unsigned record=0x1d100+12*i;
                memory[record+3]=i+1;memory[record+5]=3-i;word(record+6,123+100*i);
                arcade_i86_observer(data+0xa67,data,record-data);
            }
            // A normal first game has no continue flag. It must still display.
            word(data+0xc026-shift,0);word(data+0xc106-shift,0);word(data+0xc028-shift,42);
            assert(arcade_read_scoreboard(memory.data(),memory.size(),state));
            assert(state.players==2 && state.score[0]==123 && state.score[1]==223);
            assert(state.lives[0]==3 && state.lives[1]==2 && state.credits==42);
            arcade_i86_observer(data+0xeb7,data,0);
            assert(arcade_read_scoreboard(memory.data(),memory.size(),state) && state.players==0);
            arcade_i86_observer(data+0xcb4,data,0);
            assert(arcade_read_scoreboard(memory.data(),memory.size(),state) && state.players==1);
            arcade_i86_observer(data+0xd17,data,0);
        }
        assert(arcade_read_scoreboard(memory.data(),memory.size(),state) && state.players==0);
        // A different program with the same name must not enable the adapter.
        memory[origin+100]^=1;
        arcade_prepare_rom_guidance(argv[2],memory.data(),memory.size(),true);
        assert(!arcade_read_scoreboard(memory.data(),memory.size(),state));
        std::printf("%s: score/lives, participants, game over, guidance-Off and CRC refusal passed\n",argv[2]);
        return 0;
    }
    if (argc == 3) {
        const int version=std::atoi(argv[2]);
        std::vector<uint8_t> original(0x100000,0);
        FILE *file=std::fopen(argv[1],"rb");assert(file);
        assert(std::fread(original.data()+0xf0000,1,65536,file)==65536);std::fclose(file);
        struct Layout {int version;unsigned player,indices,table,frame,opens,closes,count,gate;const char *game;unsigned items;};
        const Layout layouts[]={
            {1,0x4cb8,0x4ca2,0x5214,0x9564,0x956c,0x9566,1192,0,"lair2_211",0x961e},
            {2,0x4bb6,0x4ba0,0x4eca,0x9434,0x943c,0x9436,1194,0,"lair2_300",0x94ee},
            {3,0x50e2,0x50cc,0x53b4,0x9a44,0x9a4c,0x9a46,1200,0,"lair2_314",0x9afe},
            {0,0x50ee,0x50d8,0x53c0,0x9a44,0x9a4c,0x9a46,1200,0,"lair2_315",0x9afe},
            {7,0x5086,0x5070,0x536a,0x9a36,0x9a3e,0x9a38,1200,0,"lair2_316_euro",0x9aee},
            {5,0x54b2,0x549c,0x57b2,0x9ef8,0x9f00,0x9efa,1200,0,"lair2_318",0x9fb2},
            {6,0x56aa,0x5694,0x5a24,0xa158,0xa160,0xa15a,1200,0x27f9,"lair2",0xa27a},
            {8,0x5392,0x537c,0x570c,0x9e48,0x9e50,0x9e4a,1200,0x24f1,"lair2_319_euro",0x9f68},
            {9,0x564e,0x5638,0x59ce,0xa168,0xa170,0xa16a,1200,0x27ab,"lair2_319_span",0xa222}};
        const Layout *layout=nullptr;
        for (const auto &candidate:layouts) if (candidate.version==version) layout=&candidate;
        assert(layout);
        const unsigned gate=0xf0000+layout->gate;
        if (layout->gate) {
            assert(original[gate]==0x7d && original[gate+1]==0x55);
            assert(original[gate+11]==0x75 && original[gate+12]==0x4a);
        }
        for (bool on : {false,true}) {
            auto memory=original;
            const auto *profile = verify_dl2_rom(memory.data(), memory.size(), "lair2", version);
            assert(profile && profile->player == layout->player);
            for (int lives : {3, 5, 0}) {
                auto copy = memory;
                assert(arcade_lives::dl2(copy.data() + 0xf0000, profile, lives));
                assert(std::equal(copy.begin() + 0xf4000, copy.end(), memory.begin() + 0xf4000));
            }
            arcade_configure_dl2_moves(memory.data(), profile, on);
            for (unsigned i=0;i<memory.size();++i) {
                uint8_t expected=original[i];
                if (layout->gate && (i==gate || i==gate+1)) expected=on ? 0x90 : (i==gate ? 0x7d : 0x55);
                if (layout->gate && (i==gate+11 || i==gate+12)) expected=on ? 0x90 : (i==gate+11 ? 0xeb : 0x4a);
                assert(memory[i]==expected);
            }
            arcade_configure_guidance(on ? 1 : 0,false,true);
            if (version==8) {
                char text[32];
                const uint8_t prompt[]="D/W1107@SWORD   @", clear[]="D/HCL", blank[]="D/W1107@          @";
                const uint8_t credit[]="D/W1107@CREDIT   1@", wrong[]="D/W0907@SWORD   @";
                assert(arcade_decode_dl2_philips_text(prompt,sizeof(prompt)-1,text));
                assert(std::strcmp(text,on ? "SWORD   " : "")==0);
                assert(!arcade_decode_dl2_philips_text(credit,sizeof(credit)-1,text));
                assert(!arcade_decode_dl2_philips_text(wrong,sizeof(wrong)-1,text));
                assert(!arcade_decode_dl2_philips_text(prompt,5,text));
                assert(!arcade_decode_dl2_philips_text(prompt,sizeof(prompt)-2,text));
                assert(arcade_decode_dl2_philips_text(blank,sizeof(blank)-1,text));
                assert(arcade_decode_dl2_philips_text(clear,sizeof(clear)-1,text) && !text[0]);
            }
        }
        // Complete inventories, not sampled routes: every actionable ROM record
        // is decoded from copied ROM bytes with its live accepted window.
        auto live=original;
        std::copy(original.begin()+0xf0000,original.end(),live.begin()+0x10000);
        assert(configure_dl2(live.data(),live.size(),true,layout->game,version));
        auto word=[&](unsigned at,unsigned value){live[0x10000+at]=value&255;live[0x10001+at]=value>>8;};
        ScoreboardState score;
        word(layout->player-4,2);word(layout->player+2,3);word(layout->player+4,2);
        word(layout->player+6,12340);word(layout->player+8,56780);word(layout->frame-2,42);
        const auto unchanged=live;
        assert(arcade_read_scoreboard(live.data(),live.size(),score));
        assert(score.players==2 && score.score[0]==1234 && score.score[1]==5678);
        assert(score.lives[0]==3 && score.lives[1]==2 && score.credits==42 && live==unchanged);
        unsigned checked=0;
        for (unsigned record=0;record<layout->count;++record) {
            const auto *rec=original.data()+0xf0000+layout->table+14*record;
            const unsigned type=rec[0],begin=rec[2]|(rec[3]<<8),opens=rec[6]|(rec[7]<<8),closes=rec[10]|(rec[11]<<8);
            const unsigned frame=std::max(begin,opens);
            unsigned controls=rec[1]==1 ? 1 : rec[1]==3 ? 8 : rec[1]==5 ? 2 : rec[1]==7 ? 4 : rec[1]==10 ? 16 : 0;
            const bool actionable=(type==0 || type==1 || type==4 || type==5) && controls && opens && frame<closes;
            word(layout->player,0);word(layout->indices,record);
            word(layout->frame,frame);word(layout->opens,opens);word(layout->closes,closes);
            auto move=arcade_decode_dl2(live.data(),live.size(),version);
            assert(move.ready==actionable);
            if (!actionable) continue;
            ++checked;assert(move.controls==controls);
            word(layout->frame,closes);assert(!arcade_decode_dl2(live.data(),live.size(),version).controls);
            // Difficulty-adjusted RAM windows must override the stored ROM end.
            word(layout->closes,closes+3);assert(arcade_decode_dl2(live.data(),live.size(),version).ready);
        }
        assert(checked>250);
        assert(arcade_dl2_busy_low()==(version>=1 && version<=3));
        uint16_t marker=0x1239;
        arcade_prepare_dl2_eeprom(marker);
        assert(marker==(version==7 ? 0x1237 : 0x1239));
        {
            // All nine DL2 ROMs offer UP treasure during ordinary
            // RIGHT record 18. Collection switches only that player's hint.
            for (unsigned player : {0U,1U}) {
                word(layout->player,player);word(layout->indices+2*player,18);
                const auto *rec=original.data()+0xf0000+layout->table+14*18;
                unsigned opens=rec[6]|(rec[7]<<8),closes=rec[10]|(rec[11]<<8);
                word(layout->frame,opens);word(layout->opens,opens);word(layout->closes,closes);
                word(layout->player-12,20);
                word(layout->items,0x0202);
                word(layout->items+2,0);word(layout->items+4,0);
                auto before=live;
                assert(arcade_decode_dl2(live.data(),live.size(),version).controls==1);
                assert(live==before);
                word(layout->items+2+2*(1-player),65535);
                assert(arcade_decode_dl2(live.data(),live.size(),version).controls==1);
                word(layout->items+2+2*player,65535);
                assert(arcade_decode_dl2(live.data(),live.size(),version).controls==8);
                word(layout->items+2+2*player,0);
                word(layout->player-12,layout->count);
                assert(arcade_decode_dl2(live.data(),live.size(),version).controls==8);
                word(layout->player-12,20);word(layout->frame,closes);
                assert(!arcade_decode_dl2(live.data(),live.size(),version).ready);
            }
            word(layout->player,0);
        }
        word(layout->indices,layout->count);assert(!arcade_decode_dl2(live.data(),live.size(),version).controls);
        assert(arcade_has_move_overlay(layout->game)==!layout->gate);
        assert(!arcade_has_calculated_moves(layout->game));
        std::printf("DL2 version %d: %u actionable records verified from complete %u-record ROM inventory\n",version,checked,layout->count);
        auto memory=original;memory[0xf0100]^=1;auto corrupted=memory;
        assert(!configure_dl2(memory.data(),memory.size(),true,"lair2",version));
        assert(memory==corrupted);
        assert(!arcade_dl2_busy_low());
        memory=original;
        assert(!configure_dl2(memory.data(),memory.size(),true,"ace91",version));
        assert(memory==original);
        assert(!configure_dl2(memory.data(),memory.size(),true,"lair2",4));
        assert(memory==original);
        assert(!configure_dl2(memory.data(),memory.size(),true,"lair2",version==6 ? 8 : 6));
        assert(memory==original);
        puts("Pinned DL2 ROM: read-only older guidance or exact native prompt gates; text, inventory, CRC and revision guards passed");
        return 0;
    }

    {
        // Inclusive i86 windows, diagonal controls, live difficulty and score phase.
        uint8_t ram[65536]={};
        const ArcadeI86Rule rules[]={{258,0,1,7,9},{258,1,0,8,16},{258,2,1,7,9}};
        const uint16_t order[]={0,1,2};
        const ArcadeI86Profile profile={"fixture",rules,order,3,0,20,100,30,32,34,0,0,0,0};
        auto word=[&](unsigned p,unsigned v){ram[p]=v&255;ram[p+1]=v>>8;};
        word(96,1);word(98,2);word(30,100);word(32,110);
        ram[100]=0x89;ram[101]=2;ram[102]=2;ram[103]=7;ram[107]=4;ram[108]=12;ram[109]=20;
        auto pick=[&](unsigned level,unsigned score,bool fewest){return arcade_select_i86_move(profile,ram,2,2,level,score,fewest,9);};
        assert(pick(1,0,true).ready && pick(1,0,true).controls==9); // prior current-step outcome is ignored
        ram[102]=3;assert(!pick(1,0,true).ready); // earlier accepted window shadows until tick 13
        word(32,113);assert(pick(1,0,true).ready);
        word(32,120);assert(pick(1,1000,false).ready); // inclusive close
        word(32,121);assert(!pick(1,1000,false).controls);
        word(32,110);ram[100]=0x80;ram[101]=1;ram[102]=8;ram[107]=4;ram[108]=20;
        assert(pick(1,999,false).controls==16 && pick(1,999,false).ready);
        assert(!pick(1,1000,false).controls); // at cap switch to finishing policy
        assert(!pick(0,0,true).controls && !pick(4,0,true).controls);
        assert(!pick(2,999,false).controls); // context cannot leak across levels
        static_assert(sizeof(ArcadeI86Rule)==6,"i86 rule packing changed");
        for(const char *game:{"lair","lair_n1","lair_x","lair_d2","ace_a","ace_a2","aceeuro","ace91","ace91_euro"})
            assert(arcade_has_calculated_moves(game));
    }

    {
        static_assert(sizeof(ArcadeCostRule)==8,"Compact context rule size changed");
        uint8_t ram[1024]={0};ram[14]=1;
        const ArcadeCostRule rules[]={{1,32,255,0,0,3,4},
                                     {1,34,255,0,0,4,8},
                                     {1,38,255,0,0,5,16}};
        const uint16_t order[]={0,1,2};
        auto pick=[&](){return arcade_select_cost_move(rules,order,3,ram);};
        ram[0xe0]=0x84;ram[0xe1]=1;ram[0xe2]=3;ram[0xed]=20;
        assert(pick().ready && pick().controls==4);
        ram[0xd4]=2;assert(!pick().controls); // same record, different skill
        ram[0xe0]=0x88;ram[0xe2]=4;ram[0xec]=3;
        assert(pick().controls==8 && !pick().ready);
        ram[0xec]=0;assert(pick().ready);
        ram[0x35]=8;assert(!pick().controls); // bounded replay changes ranking
        ram[0xe0]=0x80;ram[0xe2]=5;assert(pick().controls==16);
        ram[0xed]=0;assert(!pick().controls); // exclusive window close
    }
    {
        uint8_t ram[1024]={0};ram[14]=1;
        const ArcadeCostRule rules[]={{1,11,0,0,0x88,3,8},{1,27,1,0,0x98,3,8}};
        const uint16_t order[]={0,1};
        auto pick=[&](){return arcade_select_cost_move(rules,order,2,ram);};
        ram[0xe0]=0x88;ram[0xe1]=1;ram[0xe2]=3;ram[0xed]=20;
        assert(pick().ready && pick().controls==8);
        ram[10]=2;assert(!pick().controls); // scoring must be restored first
        ram[0xf0]=0x98;ram[0xf1]=1;ram[0xf2]=3;ram[0xfd]=20;
        assert(pick().ready && pick().controls==8);
        ram[0xf0]=0x88;assert(!pick().controls); // identical direction is insufficient
    }
    {
        std::vector<uint8_t> memory(65536);
        auto word=[&](unsigned at,unsigned value){memory[at]=value&255;memory[at+1]=value>>8;};
        word(0xa17a,648);word(0xa10f,27743);
        word(0x2088+647*32,27743);memory[0x2088+647*32+3]=14;
        memory[0xa112]=14;memory[0xa189]=14;word(0xa115+14,649);
        assert(arcade_has_calculated_moves("laireuro") && arcade_has_calculated_moves("lair_ita"));
        for(int mode : {1,2}) {
            arcade_set_move_policy(mode);
            auto move=arcade_decode_euro(memory.data(),memory.size(),"laireuro",27743);
            assert(move.ready && move.controls==1);
            assert(!arcade_decode_euro(memory.data(),memory.size(),"lair_ita",27743).controls);
        }
        assert(!arcade_decode_euro(memory.data(),memory.size(),"unknown",27743).controls);
        memory.assign(65536,0);
        word(0xa17a,60);word(0xa10f,4023);word(0x2088+59*32,4023);
        memory[0x2088+59*32+3]=200;memory[0xa112]=175;word(0xa115+10,61);
        assert(arcade_decode_euro(memory.data(),memory.size(),"laireuro",4023).ready);
        assert(!arcade_decode_euro(memory.data(),memory.size(),"lair_ita",4023).ready);
    }
    {
        // Italian record targets exceed one byte, and bit 15 must survive.
        std::vector<uint8_t> memory(65536);
        const ArcadeEuroRule rules[]={{6,0x8007,4},{6,8,8}};
        const uint16_t order[]={0,1};
        memory[0xa17a]=6;memory[0x2088+5*32]=100;memory[0x2088+5*32+3]=20;
        memory[0xa10f]=100;memory[0xa112]=15;memory[0xa189]=10;
        memory[0xa115+10]=7;memory[0xa116+10]=128;
        memory[0xa115+8]=8;
        auto pick=[&](){return arcade_select_euro_move(rules,order,2,memory.data(),memory.size(),100,true);};
        assert(pick().ready && pick().controls==4);
        memory[0xa189]=16;assert(!pick().ready);
        memory[0xa152]=1;memory[0xa289]=14;assert(pick().ready); // P2 cutoff
        memory[0xa111]=16;assert(!pick().controls); // death
        memory[0xa111]=0;memory[0xa10f]=99;assert(!pick().controls); // partial load
        memory[0xa10f]=100;memory[0xa115+10]=8;assert(pick().controls==8);
        assert(!arcade_select_euro_move(rules,order,2,memory.data(),1,100,true).controls);
        const ArcadeEuroRule wait[]={{6,0,0},{6,0x8007,4}};
        assert(!arcade_select_euro_move(wait,order,2,memory.data(),memory.size(),100,true).controls);
        memory[0xa115+10]=7;memory[0x2088+5*32+3]=200;
        memory[0xa112]=175;memory[0xa18f]=0;memory[0xa189]=0;memory[0xa152]=0;
        assert(arcade_select_euro_move(rules,order,2,memory.data(),memory.size(),100,false).ready);
        assert(!pick().ready); // Italian retains signed CP/RET M at level zero.
        memory[0xa112]=100;memory[0xa18f]=1;memory[0xa189]=90;
        memory[0xa152]=1;memory[0xa289]=110;
        assert(arcade_select_euro_move(rules,order,2,memory.data(),memory.size(),100,false).ready);
        assert(!pick().ready); // Euro uses the global cutoff; Italian uses P2.
    }
    assert(arcade_has_calculated_moves("sae") && arcade_has_calculated_moves("ace"));
    assert(!arcade_has_calculated_moves("unknown") && !arcade_has_calculated_moves(nullptr));
    arcade_configure_guidance(0, false, true);
    assert(arcade_guidance_enabled() && arcade_watch_mode_enabled() && !arcade_visual_moves_enabled());
    assert(arcade_hide_dl2_move_text("lair2",32,47,2));
    assert(!arcade_hide_dl2_move_text("lair2",32,47,1));
    assert(!arcade_hide_dl2_move_text("lair2",0,47,2));
    assert(!arcade_hide_dl2_move_text("dle21",32,47,2));
    assert(arcade_hide_dl2_move_text("lair2_319_span",32,47,2));
    arcade_configure_guidance(2, false, true);
    assert(arcade_visual_moves_enabled() && !arcade_hide_dl2_move_text("lair2",32,47,2));
    arcade_configure_guidance(0, false, false);
    assert(!arcade_guidance_enabled() && !arcade_watch_mode_enabled());

    std::vector<uint8_t> memory(0x100000, 0);
    // Unknown ROM bytes must never be patched, even under a supported name.
    assert(!configure_dl2(memory.data(), memory.size(), true));
    assert(!configure_dl2(memory.data(), memory.size(), false));
    assert(!configure_dl2(memory.data(), 1, true));
    assert(memory[0xf27f9] == 0 && memory[0xf2804] == 0);
    char native_text[32];
    const uint8_t philips[]="D/W0807@LEFT    @";
    assert(!arcade_decode_dl2_philips_text(philips,sizeof(philips)-1,native_text));
    auto word = [&](unsigned at, unsigned value) { memory[0x10000+at]=value & 255; memory[0x10000+at+1]=value>>8; };
    assert(!arcade_decode_dl2(memory.data(), memory.size()).controls);
    assert(!arcade_decode_dl2(memory.data(), 1).controls);
    word(0x56aa, 2); word(0x5698, 3);
    auto rec = memory.data() + 0x10000 + 0x5a24 + 14*3;
    rec[0]=0; rec[1]=3; rec[2]=100;
    word(0xa160, 120); word(0xa15c, 135); word(0xa15a, 140); word(0xa158, 119);
    auto next = arcade_decode_dl2(memory.data(), memory.size());
    assert(next.controls==8 && !next.ready);
    word(0xa158,107); assert(!arcade_decode_dl2(memory.data(),memory.size()).controls);
    word(0xa158,108); assert(arcade_decode_dl2(memory.data(),memory.size()).controls == 8);
    word(0xa158,120); auto open=arcade_decode_dl2(memory.data(),memory.size());
    assert(open.controls==8 && open.ready && open.window==next.window);
    // A15C is a later cue threshold; acceptance already opens at A160.
    word(0xa15c,139);
    assert(arcade_decode_dl2(memory.data(),memory.size()).ready);
    for (unsigned type : {0U,1U,4U,5U}) {
        rec[0]=type;
        assert(arcade_decode_dl2(memory.data(),memory.size()).ready);
    }
    rec[0]=0;
    for (auto pair : std::vector<std::pair<unsigned,unsigned>>{{1,1},{3,8},{5,2},{7,4},{10,16}}) {
        rec[1]=pair.first;
        assert(arcade_decode_dl2(memory.data(),memory.size()).controls == pair.second);
    }
    rec[1]=3;
    word(0xa158,140); assert(!arcade_decode_dl2(memory.data(),memory.size()).controls);
    word(0xa158,141); assert(!arcade_decode_dl2(memory.data(),memory.size()).controls);
    word(0xa158,130); rec[0]=2; assert(!arcade_decode_dl2(memory.data(),memory.size()).controls);
    rec[0]=0; word(0x5698,65535); assert(!arcade_decode_dl2(memory.data(),memory.size()).controls);
    for (auto layout : std::vector<std::vector<unsigned>>{
            {8,0x5392,0x537c,0x570c,0x9e48,0x9e50,0x9e4a},
            {9,0x564e,0x5638,0x59ce,0xa168,0xa170,0xa16a}}) {
        std::fill(memory.begin(),memory.end(),0);
        word(layout[1],1);word(layout[2]+2,3);
        auto descriptor=memory.data()+0x10000+layout[3]+42;
        descriptor[0]=5;descriptor[1]=7;descriptor[2]=90;
        word(layout[4],119);word(layout[5],120);word(layout[6],140);
        auto preview=arcade_decode_dl2(memory.data(),memory.size(),layout[0]);
        assert(preview.controls==4 && !preview.ready);
        word(layout[4],120);
        assert(arcade_decode_dl2(memory.data(),memory.size(),layout[0]).ready);
        word(layout[4],140);
        assert(!arcade_decode_dl2(memory.data(),memory.size(),layout[0]).controls);
        word(layout[4],120);descriptor[0]=2;
        assert(!arcade_decode_dl2(memory.data(),memory.size(),layout[0]).controls);
        assert(!arcade_decode_dl2(memory.data(),memory.size(),4).controls);
    }
    std::fill(memory.begin(),memory.end(),0);
    assert(!arcade_decode_cine(memory.data(),memory.size(),true,0).controls);
    memory[0xa0e0]=0x81; memory[0xa0e1]=1; memory[0xa0ed]=10;
    assert(!arcade_decode_cine(memory.data(),memory.size(),true,0).controls);
    assert(!arcade_decode_cine(memory.data(),10,false,0).controls);
    // Construct a move-list signature absent from the score-verified table.
    // The decoder must refuse to show a move for an unknown state.
    std::fill(memory.begin(),memory.end(),0);
    uint8_t *table=memory.data()+0xa0e0;
    for (unsigned e=0;e<3;e++) {
        uint8_t *x=table+e*16;
        x[0]=e==0?0x91:e==1?0x84:0x88;
        x[1]=1; x[2]=e==0?3:13; x[13]=67;
    }
    assert(!arcade_decode_cine(memory.data(),memory.size(),false,1571).controls);
    uint64_t identity=arcade_cine_signature(table,256);
    // Death/retry reuses slots without clearing unreferenced outcomes/scratch.
    for (unsigned seed=1;seed<256;seed++) {
        for (unsigned e=0;e<3;e++) {
            uint8_t *x=table+e*16;
            x[1]=1 | ((seed & 15)<<4); // selectors beyond the one live window
            for (unsigned k=3;k<12;k++) x[k]=uint8_t(seed*(k+e+1));
        }
        assert(arcade_cine_signature(table,256)==identity);
        auto retry=arcade_decode_cine(memory.data(),memory.size(),false,1570);
        assert(!retry.controls);
    }
    table[12]=12;
    assert(!arcade_decode_cine(memory.data(),memory.size(),false,1565).controls);
    table[12]=13;
    assert(!arcade_decode_cine(memory.data(),memory.size(),false,1565).controls);
    table[12]=0;
    table[2]=99; // changing a referenced outcome MUST change identity
    assert(arcade_cine_signature(table,256)!=identity);
    assert(!arcade_decode_cine(memory.data(),memory.size(),false,1571).controls);
    table[1]=5; table[3]=3; // selector now refers to slot 1, same semantic outcome
    assert(arcade_cine_signature(table,256)==identity);
    assert(!arcade_decode_cine(memory.data(),memory.size(),false,1571).controls);
    assert(!arcade_decode_cine(memory.data(),memory.size(),false,30000).controls);
    // Complete-rule lookup works without any sampled timing rows, including
    // a retry-only state and a conditionally compacted runtime input list.
    const ArcadeRomRule rules[]={{264,0,3,1},{264,0,4,8},{281,0,3,4}};
    const uint16_t order[]={0,1,2};
    std::fill(memory.begin(),memory.end(),0);
    uint8_t *ram=memory.data()+0xa000;
    ram[14]=8;ram[15]=2;
    ram[0xe0]=0x81;ram[0xe1]=1;ram[0xe2]=3;ram[0xed]=20;
    for(unsigned branch : {0U,8U,65535U}) {
        ram[0x16]=branch>>8;ram[0x35]=branch&255;
        auto move=arcade_select_rom_move(rules,order,3,ram);
        assert(move.controls==1 && move.ready);
    }
    ram[0xec]=12;
    auto future=arcade_select_rom_move(rules,order,3,ram);
    assert(future.controls==1 && !future.ready);
    ram[0xec]=0;ram[0xe0]=0x88;ram[0xe2]=4;
    auto alternate=arcade_select_rom_move(rules,order,3,ram);
    assert(alternate.controls==8 && alternate.ready);
    ram[0xe2]=99;
    assert(!arcade_select_rom_move(rules,order,3,ram).controls);
    const ArcadeRomRule wait[]={{264,0,3,0},{264,0,4,8}};
    const uint16_t wait_order[]={0,1};ram[0xe2]=4;
    assert(!arcade_select_rom_move(wait,wait_order,2,ram).controls);
    // A3 guidance follows live timer changes at every difficulty/progression
    // context, without a recorded absolute frame or sampled branch key.
    std::fill(memory.begin(),memory.end(),0);
    ram[14]=1;ram[15]=2;ram[0xe0]=0x88;ram[0xe1]=1;ram[0xe2]=3;
    for(unsigned dip : {0x3dU,0x35U,0x39U,0x31U}) {
        for(unsigned cutoff : {0U,2U,3U,4U,6U,9U}) {
            for(unsigned progressed : {0U,16U}) {
                ram[0x10]=dip;ram[0x16]=cutoff;ram[0x35]=progressed;
                ram[0xec]=2;ram[0xed]=9;
                assert(!arcade_decode_cine(memory.data(),memory.size(),true,1).ready);
                ram[0xec]=0;
                auto live=arcade_decode_cine(memory.data(),memory.size(),true,99999);
                assert(live.controls==8 && live.ready);
                ram[0xed]=0;
                assert(!arcade_decode_cine(memory.data(),memory.size(),true,99999).controls);
            }
        }
    }
    // A retry-only DL1 state publishes a preview for automation, but neither
    // visual text nor the audio event may announce it before readiness.
    std::fill(memory.begin(),memory.end(),0);
    ram=memory.data()+0xa000;
    ram[14]=8;ram[15]=2;ram[0xe0]=0x81;ram[0xe1]=1;ram[0xe2]=3;
    ram[0xed]=20;ram[0xec]=12;
    arcade_configure_guidance(1,true,false);
    arcade_guidance_cine(memory.data(),memory.size(),"dle21",true,5000);
    assert((arcade_guidance_snapshot()&31)==1);
    assert(!(arcade_guidance_snapshot()&256) && !arcade_visual_controls());
    const uint64_t before=arcade_guidance_snapshot()>>32;
    ram[0xec]=0;
    arcade_guidance_cine(memory.data(),memory.size(),"dle21",true,5000);
    assert(arcade_visual_controls()==1 && (arcade_guidance_snapshot()&256));
    assert((arcade_guidance_snapshot()>>32)==before+1);
    arcade_guidance_cine(memory.data(),memory.size(),"dle21",true,5000);
    assert((arcade_guidance_snapshot()>>32)==before+1);
    arcade_guidance_cine(memory.data(),memory.size(),"dle21",false,5000);
    assert(!arcade_visual_controls());
    // SAE 1.0 scene 2/step 1: its first RIGHT is a necessary zero-score
    // transition. Exercise the production ROM catalog, not the A3 alias.
    std::fill(memory.begin(),memory.end(),0);
    ram=memory.data()+0xa000;
    ram[14]=2;ram[15]=1;ram[0xe0]=0x88;ram[0xe1]=1;ram[0xe2]=2;ram[0xed]=30;
    arcade_configure_guidance(1,false,true);
    arcade_guidance_cine(memory.data(),memory.size(),"sae",true,1287);
    assert(!arcade_visual_controls()); // The ROM descriptor is flagged, not 0x88.
    ram[0xe0]=0x98;ram[0xe7]=128;
    arcade_guidance_cine(memory.data(),memory.size(),"sae",true,1287);
    assert(arcade_visual_controls()==8 && (arcade_guidance_snapshot()&256));
    arcade_guidance_cine(memory.data(),memory.size(),"unknown",true,1287);
    assert(!arcade_visual_controls());
    puts("Guidance: bounds, retry signatures, native DL2 moves and unknown-state refusal passed");
}
