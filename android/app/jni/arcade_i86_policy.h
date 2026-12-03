/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "arcade_move_policy.h"

// Context is (live difficulty - 1) * 2 + score-farming phase. No times stored.
struct ArcadeI86Rule { uint16_t state; uint8_t context,window,target,control; };
struct ArcadeI86Profile {
    const char *game;
    const ArcadeI86Rule *rules;
    const uint16_t *order;
    size_t count;
    uint32_t crc;
    uint16_t step,descriptors,base,frame,difficulty,loader,loader_return,accept_store,credits;
};

static inline ArcadeMoveSelection arcade_select_i86_move(const ArcadeI86Profile &profile,
        const uint8_t *data,unsigned scene,unsigned step,unsigned level,unsigned score,
        bool fewest,uint32_t epoch) {
    ArcadeMoveSelection empty={0,false,0};
    if(level<1 || level>3 || scene>127 || step>127)return empty;
    const unsigned state=scene|(step<<7),context=(level-1)*2+(!fewest && score<1000);
    auto word=[data](unsigned at){return unsigned(data[at])|(unsigned(data[at+1])<<8);};
    size_t lo=0,hi=profile.count;
    while(lo<hi){size_t mid=lo+(hi-lo)/2;
        if(profile.rules[profile.order[mid]].state<state)lo=mid+1;else hi=mid;}
    for(size_t i=lo;i<profile.count;++i) {
        const auto &r=profile.rules[profile.order[i]];
        if(r.state!=state)break;
        if(r.context!=context)continue;
        if(!r.control)return empty;
        unsigned slot=r.window/3,w=r.window%3;
        if(slot>=word(profile.descriptors-4) || slot>=16)continue;
        const uint8_t *x=data+profile.descriptors+11*slot;
        unsigned control=(x[0]&15)?(x[0]&15):16;
        if(!(x[0]&128) || w>=(x[1]&3) || control!=r.control || x[2+w]!=r.target)continue;
        unsigned first=x[7],last=x[8+w];
        for(unsigned prior=0;prior<w;++prior)
            if(x[2+prior]!=255 && x[2+prior]!=word(profile.descriptors-2))
                if(first<=x[8+prior])first=unsigned(x[8+prior])+1;
        unsigned current=word(profile.frame),base=word(profile.base);
        if(last<first || current<base || current>base+last)continue;
        // Preserve a preferred alternative before its window opens.
        ArcadeMoveSelection result={uint8_t(control),current>=base+first,
            (uint64_t(epoch)<<32)|(uint64_t(state)<<8)|(r.window+1)};
        return result;
    }
    return empty;
}
