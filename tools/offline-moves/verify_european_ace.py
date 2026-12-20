#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bounded European Space Ace candidate plays with independent input replay."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

import cine_rules as cine
import euro_moves


def build(out,candidate,production=False,*,playback=False):
    out.mkdir(parents=True,exist_ok=True);base=out/'base';euro_moves.build(base,playback=playback)
    prefix=(cine.ROOT/'euro_routes.cpp').read_text().split('struct Input {')[0]
    (out/'euro_machine.inc').write_text(prefix)
    binary=out/'eu-ace-routes';vendor=cine.ROOT/'vendor/src'
    source=cine.ROOT/'european_ace_routes.cpp';extra=[]
    if production:
        native=source.read_text().replace('#include "euro_machine.inc"','#include "euro_machine.inc"\n#include "arcade_guidance.h"')
        native=native.replace('if(machine.z80.pc==(uint16_t)(address+1)) {','if(machine.z80.pc==(uint16_t)(address+1)) {\n  if(arcade_m80_observer)arcade_m80_observer(address);')
        native=native.replace('fclose(rom);','fclose(rom);\n arcade_configure_guidance(mode,false,false);arcade_prepare_rom_guidance("aceeuro",machine.m_cpumem,sizeof machine.m_cpumem);if(!arcade_m80_observer)return 8;',1)
        begin=native.index('   selected=started&&!record_loading');end=native.index('\n   if(selected.ready',begin)
        native=native[:begin]+"""   arcade_guidance_euro(machine.m_cpumem,sizeof machine.m_cpumem,"aceeuro",player.get_status()==PLAYER_PLAYING,player.get_current_frame());
   uint64_t hint=arcade_guidance_snapshot();selected={uint8_t(hint&31),bool(hint&256),hint>>32};
"""+native[end:]
        source=out/'production-european-ace.cpp';source.write_text(native)
        extra=['-DHYPSEUS_GUIDANCE_HOST_TEST',str(euro_moves.REPO/'android/app/jni/arcade_guidance.cpp')]
    subprocess.run([os.environ.get('CXX','g++'),'-O2','-std=c++17',*(['-DHYPCADE_PLAYBACK_CLOCK'] if playback else []),'-I'+str(out),'-I'+str(base),'-I'+str(vendor),'-I'+str(euro_moves.REPO/'android/app/jni'),'-DHYPCADE_MOVES_INCLUDE="'+str((candidate/'rom_moves.inc').resolve())+'"',*extra,str(source),str(base/'z80.o'),str(base/'ldp.o'),'-o',str(binary)],check=True)
    return binary


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--playback-clock',action='store_true');p.add_argument('--roms',type=Path,required=True);p.add_argument('--candidate',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    p.add_argument('--skill',choices=['cadet','captain','ace'],action='append');p.add_argument('--level',choices=range(4),type=int,action='append');p.add_argument('--mode',choices=[1,2],type=int,action='append');p.add_argument('--production-guidance',action='store_true',help='Use the APK selector and runtime observations');a=p.parse_args();a.output=a.output.resolve();a.output.mkdir(parents=True,exist_ok=True)
    rom=cine.load(a.roms/'aceeuro.zip','aceeuro');program=a.output/'program.bin';program.write_bytes(rom);binary=build(a.output/'build',a.candidate,a.production_guidance,playback=a.playback_clock)
    report_path=a.output/'report.json';report=json.loads(report_path.read_text()) if report_path.exists() else dict(results=[],all_passed=False)
    sources={str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in [Path(__file__),cine.ROOT/'european_ace_routes.cpp',a.candidate/'rom_moves.inc']}
    if a.playback_clock:sources['clock']=hashlib.sha256((cine.ROOT/'hypcade_clock.c').read_bytes()).hexdigest()
    if report.get('sources') and report['sources']!=sources:raise ValueError('Sources changed; use a new output directory')
    report['sources']=sources;report['production_guidance']=a.production_guidance
    complete={(r['skill'],r['level'],r['mode']) for r in report['results'] if r['verified']}
    for skill in a.skill or ['cadet','captain','ace']:
        bound=json.loads((a.candidate/'proofs'/('aceeuro-'+skill+'-proof.json')).read_text())['values']
        for level in a.level or range(4):
            for mode in a.mode or [1,2]:
                if (skill,level,mode) in complete:continue
                trace=a.output/f'{skill}-d{level}-m{mode}.inputs';proofs=[]
                for replay in [0,1]:
                    command=[str(binary),str(program),str(['cadet','captain','ace'].index(skill)),str(level),str(mode),'0',str(trace),str(replay),'1500','0']
                    log=trace.with_suffix(f'.r{replay}.log')
                    with log.open('w') as err:r=subprocess.run(command,stdout=subprocess.PIPE,stderr=err,text=True,timeout=90)
                    proof=json.loads(r.stdout) if r.stdout.strip() else {};proof['returncode']=r.returncode;proofs.append(proof)
                    if not proof.get('verified'):break
                target=bound['highest_score' if mode==1 else 'fewest'][0]
                ok=len(proofs)==2 and all(x.get('verified') and x['returncode']==0 and x.get('score' if mode==1 else 'accepted_commands')==target for x in proofs)
                report['results'].append(dict(skill=skill,level=level,mode=mode,bound=target,verified=ok,proofs=proofs));report['all_passed']=all(r['verified'] for r in report['results']);report_path.write_text(json.dumps(report,indent=2)+'\n')
                print(skill,level,mode,'PASS' if ok else 'FAIL',proofs,flush=True)
                if not ok:raise SystemExit(1)


if __name__=='__main__':main()
