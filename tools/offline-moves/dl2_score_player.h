// Hypcade: Copyright (C) 2026 Francesco Orabona.
// SPDX-License-Identifier: GPL-3.0-or-later
// Test-only switch controller. No writes to CPU memory or player state.
struct ScorePlayer {
    unsigned count, difficulty, level, repeats=0;
    unsigned release=0, opened=0, first=0;
    int held=-1, left=0, remaining=0;
    uint64_t last=0;
    unsigned again=0, extra=0;
    int button=-1;
    // US 3.19 level 4, prompts on. Replay the switch timings that shift
    // serial polling across frame boundaries. Times are on the 17 ms grid.
    const char *timing=getenv("DL2_INPUT_TIMING");
    bool tuned() const {
        return !timing && g_dl2_ver==6 && level==4 && !getenv("DL2_HINTS_OFF");
    }
    static unsigned second_press(unsigned move) {
        switch(move) {
        case 20: return 94;
        case 26: return 86;
        case 104: return 58;
        case 178: return 73;
        case 192: return 74;
        case 274: return 115;
        default: return 0;
        }
    }
    bool collected[1200]={};
    const int cycles=getenv("DL2_CYCLES") ? atoi(getenv("DL2_CYCLES")) : 0;
    const int delay=getenv("DL2_DELAY") ? atoi(getenv("DL2_DELAY")) : 34;

    void init(unsigned size,unsigned eeprom,int index,int setting) {
        count=size;
        difficulty=index<0?0:eeprom+2*index;
        level=setting;
    }
    const uint8_t *row(unsigned i) const {return ram+0x10000+table_at+14*i;}

    // Once the adaptation counter saturates, the closing frame is cue+1.
    // Budget one traversal at a time so a mirrored scene costs its actual width.
    int width(unsigned scene) const {
        int total=0;
        for(unsigned i=0;i<count;i++){
            auto r=row(i);
            if(r[12]==scene && (r[0]<=1 || r[0]==5))
                total+=word(table_at+14*i+8)-word(table_at+14*i+6)+2;
        }
        return total;
    }
    void poll() {
        if(!started)return;
        if(held>=0 && elapsed_ms>=release){board.input_disable(held,-1);held=-1;}
        if(again && elapsed_ms>=again){
            if(held>=0){failed=true;return;}
            held=button;
            again=0;
            release=elapsed_ms+68;
            ++extra;
            input_queue.push_back({held,true});
            fprintf(stderr,"T %u %llu %d\n",moves_count-extra+1,
                    (unsigned long long)elapsed_ms,held);
            return;
        }
        unsigned move=moves_count-extra+1;
        unsigned wait=delay;
        if(tuned() && move==43)wait=493;
        if(tuned() && move==143)wait=595;
        auto m=arcade_decode_dl2(ram,sizeof ram,g_dl2_ver);
        if(!m.ready){opened=0;last=0;return;}
        if(!opened){opened=elapsed_ms;first=word(frame_at);}
        if(held>=0 || player.status!=LDP_PLAYING || !m.controls || m.window==last ||
           elapsed_ms-opened<wait)return;
        unsigned rec=word(records_at),item=word(scene_at-12);
        if(rec>=count || (difficulty && word(difficulty)!=level)){failed=true;return;}
        auto r=row(rec);
        unsigned scene=r[12];
        bool loop=cycles && (scene==12 || scene==13);
        if(loop && r[0]==0 && moves_count>=263 && (moves_count-263)%50==0){
            repeats=(moves_count-263)/50+1;
            left=(cycles+1-int(repeats))*width(scene)+width(14)+width(16);
            remaining=(cycles+1-int(repeats))*50+48;
        }
        if(cycles && (scene==14 || scene==15) && r[0]==0){
            left=width(scene)+width(16);
            remaining=48;
        }
        bool bonus=item<count && row(item)[0]==4 && !collected[item] && (!loop || int(repeats)==cycles);
        unsigned frame=word(frame_at),opens=word(opens_at),closes=word(closes_at);
        // One-pass comparison: delay ordinary presses only. Leave time for
        // the next Sony or Philips serial reply before the window closes.
        if(timing && !bonus && !strcmp(timing,"late") && closes-frame>(g_dl2_euro?5U:3U))return;
        if(remaining>0 && !bonus){
            // Spend excess raw points by waiting for later ROM frames. Preserve
            // headroom for player polling jitter, then correct on the last moves.
            int target=(g_dl2_ver==1 && scene==16)?65534:65532;
            int slack=int(word(scene_at+6))+left-target;
            int skip=0;
            if(g_dl2_euro){
                if(slack>remaining*1.8+2 && closes-opens>=10)skip=1;
                if(slack>remaining*2.0+2 && closes-opens>=12)skip=2;
            }else{
                if(slack>remaining*0.55+1)skip=1;
                if(slack>remaining*1.35+1)skip=2;
            }
            if(remaining<=5){
                int reserve=g_dl2_euro ? remaining*5/2 : 0;
                skip=std::clamp((slack-reserve+remaining-1)/remaining,0,4);
            }
            if(int(frame)-int(opens)<skip)return;
            left-=closes-opens+1;
            --remaining;
        }
        if(bonus)collected[item]=true;
        unsigned d=bonus?row(item)[1]:r[1];
        held=d==1?0:d==3?3:d==5?1:d==7?2:d==10?4:-1;
        if(held<0){failed=true;return;}
        if(timing && m.controls!=(1U<<held)){failed=true;return;}
        if(tuned() && second_press(move)){
            button=held;
            again=elapsed_ms+17*second_press(move);
        }
        last=m.window;
        release=elapsed_ms+100;
        input_queue.push_back({held,true});
        if(!cycles)fprintf(stderr,"F %u\n",first);
        fprintf(stderr,"D %u %llu %u %u %u %u %u %d %d\n",move,
            (unsigned long long)elapsed_ms,rec,frame,opens,closes,word(scene_at+6),held,bonus);
    }
};
static ScorePlayer score_player;
