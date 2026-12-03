#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Check early-Ace alias rules against bounded original-Z80 executions."""
import argparse
import hashlib
import json
from pathlib import Path

import ace_rules
import cine_rules as cine
import rom_kernel
import rom_proof
import verify_cine_recovery as existing


def ram_for(model,state,outcome):
    ram=existing.ram_for(model,state,outcome)
    episode,scene,step,cursor,replayed,checkpoint,alias=state
    ram[0x60:0xa0]=bytes(64)
    ram[0x60+episode]=1
    for i,q in enumerate(model.base.queue):ram[0x70+i]=q|128
    history=model.base.alias_history(episode)
    if history is not None:
        ram[0x35]|=32
        ram[0x60+episode]=history|(1<<(history&1))
    ram[0xd0:0xd2]=(0xa070+cursor).to_bytes(2,'little')
    ram[0x55:0x57]=(0xa060+episode).to_bytes(2,'little')
    ram[0xd2:0xd4]=(0xa060+episode).to_bytes(2,'little')
    ram[0x54]=episode
    return ram


def audit(model,kernel):
    graph=rom_proof.closure(model,[model.start()]);cases=0
    for state,actions in zip(graph['states'],graph['actions']):
        for outcome in sorted({label[2] for label,targets in actions if targets}):
            expected=set(model.targets(state,outcome));observed=set()
            for refresh in range(2 if outcome&128 else 1):
                ram=ram_for(model,state,outcome)
                ram,_=kernel.call(ram,0x1c8c,refresh=refresh)
                ram,_=kernel.call(ram,0x14c9,stop=0x1492,refresh=refresh)
                target=(ram[0x36]&127,ram[14]&127,ram[15],
                        int.from_bytes(ram[0xd0:0xd2],'little')-0xa070,(ram[0x35]>>3)&1)
                rec=model.base.record_for(target);ram[0x205]=rec['trailer'][4]
                ram,_=kernel.call(ram,0x16b9,stop=0x16d4,hl=rec['end']-2)
                actual=(*target,ram[0x37],0)
                if actual not in expected:raise ValueError((model.skill,state,outcome,actual,expected))
                observed.add(actual);cases+=1
            if observed!=expected:raise ValueError(('Unexercised branch',state,outcome,observed,expected))
    return dict(states=len(graph['states']),original_rom_transition_cases=cases)


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--roms',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True);results=[]
    for game in ['ace_a','ace_a2']:
        rom=cine.load(a.roms/(game+'.zip'),game);kernel=rom_kernel.Kernel(rom,a.output/'build')
        reward=ace_rules.audit_rewards_and_progress(rom,kernel)
        cases={skill:audit(cine.EarlyAceModel(rom,skill),kernel) for skill in ['cadet','captain','ace']}
        results.append(dict(game=game,rom_sha256=hashlib.sha256(rom).hexdigest(),reward_progress=reward,skills=cases))
        (a.output/'report.json').write_text(json.dumps(dict(results=results,all_passed=True,scope='Bounded original-Z80 transcribed-rule audit; not a natural game replay.'),indent=2)+'\n')
        print(game,json.dumps(cases),flush=True)


if __name__=='__main__':main()
