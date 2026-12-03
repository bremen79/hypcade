#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bounded original-Z80 audits of the relocated European Space Ace engine."""
import argparse
import hashlib
import json
from pathlib import Path

import cine_rules as cine
import rom_kernel
import rom_proof
import rom_tables
import verify_cine_recovery as existing


def call(kernel,ram,pc,**kwargs):
    return kernel.call(ram,pc,de=0xa230,alternate_de=0xa230,iy=0xa330,**kwargs)


def reward_progress(rom,kernel):
    cases=0
    for rank in range(16):
        award=2*rom_tables.word(rom,0xcf7+2*rank);ram=bytearray(1024);ram[0x330]=rank
        actual,_=call(kernel,ram,0x2555,stop=0x256c)
        assert int.from_bytes(actual[0x213:0x215],'little')==award
        cases+=1
        for gate in [0,2]:
            ram=bytearray(1024);ram[0x20a]=gate;ram[0x213:0x215]=award.to_bytes(2,'little');base=0x12fffe;ram[0x232:0x235]=base.to_bytes(3,'little')
            actual,_=call(kernel,ram,0x28b4,stop=0x28cc if award&255 else 0xdead)
            assert int.from_bytes(actual[0x232:0x235],'little')==base+(award if award&255 else 0)
            cases+=1
    for raw in [0,64]:
        threshold=6 if raw else 4
        for n in range(256):
            for hard in [0,16]:
                for high in [0,128]:
                    ram=bytearray(1024);ram[0x210]=raw;ram[0x212]=high;ram[0x235]=hard;ram[0x2d5]=n
                    actual,_=call(kernel,ram,0x2ab7)
                    after=(n+1)&255 if high and not hard else n
                    assert actual[0x2d5]==after and actual[0x235]==hard|(16 if high and after==threshold else 0)
                    cases+=1
    return cases


def ram_for(model,state,outcome):
    old=existing.ram_for(model,state,outcome);ram=bytearray(1024)
    ram[0x200:0x2e0]=old[:0xe0];ram[0x330:0x340]=old[0x200:0x210]
    ep,scene,step,cursor,replayed,checkpoint,alias=state
    ram[0x2d0:0x2d2]=(0xa280+cursor).to_bytes(2,'little')
    ram[0x255:0x257]=(0xa260+ep).to_bytes(2,'little')
    ram[0x2d2:0x2d4]=(0xa260+ep).to_bytes(2,'little')
    ram[0x254]=ep
    return ram


def transitions(model,kernel):
    graph=rom_proof.closure(model,[model.start()]);cases=0
    for state,actions in zip(graph['states'],graph['actions']):
        for outcome in sorted({lab[2] for lab,ts in actions if ts}):
            expected=set(model.targets(state,outcome));observed=set()
            for refresh in range(2 if outcome&128 else 1):
                ram=ram_for(model,state,outcome)
                ram,_=call(kernel,ram,0x2933,refresh=refresh)
                ram,_=call(kernel,ram,0x22ff,stop=0x2321 if outcome&128 else 0x22e0,refresh=refresh)
                ram,_=call(kernel,ram,0x2af6,refresh=refresh)
                target=(ram[0x236]&127,ram[0x20e]&127,ram[0x20f],int.from_bytes(ram[0x2d0:0x2d2],'little')-0xa280,(ram[0x235]>>3)&1)
                rec=model.base.record_for(target);ram[0x335]=rec['trailer'][4]
                ram,_=call(kernel,ram,0x2507,stop=0x2522,hl=rec['end']-2)
                actual=(*target,ram[0x237],0)
                if actual not in expected:raise ValueError((model.skill,state,outcome,actual,expected))
                observed.add(actual);cases+=1
            if observed!=expected:raise ValueError(('Unexercised physical variant',state,outcome,observed,expected))
    return dict(states=len(graph['states']),transition_cases=cases)


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--roms',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    rom=cine.load(a.roms/'aceeuro.zip','aceeuro');kernel=rom_kernel.Kernel(rom,a.output/'build');rewards=reward_progress(rom,kernel)
    result={}
    for skill in ['cadet','captain','ace']:
        result[skill]=transitions(cine.EuropeanAceModel(rom,skill),kernel);print(skill,result[skill],flush=True)
    (a.output/'report.json').write_text(json.dumps(dict(all_passed=True,reward_progress_cases=rewards,skills=result,rom_sha256=hashlib.sha256(rom).hexdigest()),indent=2)+'\n')


if __name__=='__main__':main()
