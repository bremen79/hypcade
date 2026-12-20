#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bounded, sequential original-CPU checks of compact-ROM policies."""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
from types import SimpleNamespace
import zipfile

import cine_rules as cine
import moves
import verify_counted_watch as counted
import verify_watch_moves as watch


def prepare(roms,candidate,output,games=None,*,playback=False):
    machine=output/'machine-roms';machine.mkdir(parents=True,exist_ok=True)
    pcs={};catalog=['// Revision-pinned candidate ROMs; no production catalog changes.',
                    'static const OfflineRom offline_roms[] = {']
    for game in games or cine.SPECS:
        if cine.SPECS[game]['hardware']!='cine':continue
        rom=cine.load(roms/(game+'.zip'),game);spec=cine.layout(game)
        names=[name for name,_ in moves.CHIPS[game]]
        with zipfile.ZipFile(machine/(game+'.zip'),'w',zipfile.ZIP_DEFLATED) as z:
            for i,name in enumerate(names):z.writestr(name,rom[i*8192:(i+1)*8192])
        ace=spec['engine'] in ('ace','sae');dips=spec.get('dips',(0x3d,0xfe) if ace else (0x22,0xd8))
        catalog.append(' {"%s",%d,{%s},{%s},%s,%s,%d,%d,%d},'%(game,len(names),','.join('"'+n+'"' for n in names),','.join('0x%08xU'%c for c in spec['crc']),'true' if ace else 'false','true' if spec.get('pr7820') else 'false',spec['difficulties'],*dips))
        pcs[game]=counted.acceptance_pc(rom,game)
    catalog.append('};');path=output/'rom-catalog.inc';path.write_text('\n'.join(catalog)+'\n')
    binary,observer_hash=counted.build(output/'build',pcs,include=candidate/('arcade_moves.inc' if playback else 'rom_moves.inc'),catalog=path,playback=playback)
    return binary,machine,pcs,observer_hash


def check_ranges(args):
    """Replay stored Cine schedules with one build and one temporary trace at a time."""
    name = 'playback.json' if args.playback_clock else 'dl1-range-replays.json'
    path = cine.ROOT.parents[1]/'android/moves/verification'/name
    data = json.loads(path.read_text())
    include = 'arcade_moves.inc' if args.playback_clock else 'rom_moves.inc'
    if hashlib.sha256((args.candidate/include).read_bytes()).hexdigest() != data['policy_sha256']:
        raise ValueError('Calculated policies differ from the recorded schedules')
    filters = dict(game=args.game, difficulty=args.difficulty, mode=args.mode, input_phase=args.phase)
    if args.playback_clock:
        filters['skill'] = args.skill
    elif args.skill:
        raise ValueError('The DL1 schedules have no skill selector')
    plays = [p for p in data['plays'] if all(not allowed or p[key] in allowed
                                            for key, allowed in filters.items())]
    if not plays:
        raise ValueError('No matching Cine replays')
    games = sorted({p['game'] for p in plays})
    binary, roms, _, _ = prepare(args.roms, args.candidate, args.output, games, playback=args.playback_clock)
    run_args = SimpleNamespace(rom=None, roms=roms, output=args.output, android=None, miss_at=0)
    for index, p in enumerate(plays, 1):
        case = (p['game'], p.get('skill','ace'), p['difficulty'], p['input_phase'], index, p['start_delay'], p['mode'], 0)
        row = watch.check_case(binary, subprocess.run, run_args, case, delays=p.get('delay_polls'))
        result, replay = row['result'], row['independent_replay']
        if (not row['verified'] or result['losses'] or result['effective_mode'] != p['mode']
                or result['score'] != p['score'] or result['accepted_commands'] != p['inputs']
                or replay['accepted_commands'] != p['inputs'] or replay['final_hash'] != p['final_hash']):
            raise ValueError('Range replay mismatch in ' + row['log'])
        print(f"{index}/{len(plays)} {row['log']} PASS", flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--roms',type=Path,required=True);p.add_argument('--candidate',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    replay=p.add_mutually_exclusive_group()
    replay.add_argument('--ranges',action='store_true',help='Verify the recorded DL1 Cine range replays')
    replay.add_argument('--playback-clock',action='store_true',
                        help='Replay recorded DL1 and Space Ace scores with the APK policies and playback clock')
    p.add_argument('--game',action='append',choices=cine.SPECS);p.add_argument('--difficulty',type=int,action='append',choices=range(4));p.add_argument('--skill',action='append',choices=['cadet','captain','ace']);p.add_argument('--mode',type=int,action='append',choices=[1,2]);p.add_argument('--phase',type=int,action='append',choices=range(17));a=p.parse_args()
    a.output.mkdir(parents=True,exist_ok=True)
    if a.ranges or a.playback_clock:
        return check_ranges(a)
    games=a.game or [g for g,s in cine.SPECS.items() if s['hardware']=='cine']
    binary,roms,pcs,observer_hash=prepare(a.roms,a.candidate,a.output,games)
    report_path=a.output/'report.json';report=json.loads(report_path.read_text()) if report_path.exists() else dict(results=[],all_passed=False)
    identity={str(path):hashlib.sha256(path.read_bytes()).hexdigest() for path in [a.candidate/'rom_moves.inc',a.output/'rom-catalog.inc',a.output/'build/counted-watch.c',cine.ROOT/'board_adapter.c',cine.ROOT/'offline_board.h',Path(__file__)]}
    if report.get('sources') and report['sources']!=identity:raise ValueError('Sources changed; use a fresh output directory')
    report.update(sources=identity,acceptance_pcs=pcs,observer_sha256=observer_hash,scope='Original CPU/player, cardinal/button candidate policies, ROM acceptance counting and independent physical replay; no video or Android emulator.')
    completed={(r['game'],r['skill'],r['difficulty'],r['input_phase'],r['mode']) for r in report['results'] if r['verified']}
    run_args=SimpleNamespace(rom=None,roms=roms,output=a.output,android=None,miss_at=0)
    def run(command,**kwargs):
        trace=(kwargs.get('env') or {}).get('HYPCADE_WATCH_REPLAY')
        if trace:
            data=Path(trace).read_bytes();dest=Path(trace).with_suffix('.inputs.gz');dest.write_bytes(gzip.compress(data,mtime=0))
        return subprocess.run(command,**kwargs)
    for game in games:
        if cine.SPECS[game]['hardware']!='cine':raise ValueError('Use the European-board verifier')
        policy=json.loads((a.candidate/(game+'.json')).read_text())
        single=policy['orders']['shortest']==policy['orders']['highest-score']
        modes=watch.unique_modes(a.mode or [1,2],single)
        skills=a.skill or (['cadet','captain','ace'] if cine.SPECS[game]['engine'] in ('ace','sae') else ['ace'])
        for skill in skills:
            for difficulty in a.difficulty or range(cine.SPECS[game]['difficulties']):
                for phase in a.phase or [0]:
                    for mode in modes:
                        key=(game,skill,difficulty,phase,mode)
                        if key in completed:continue
                        case=(game,skill,difficulty,phase,0,0,mode,0)
                        row=watch.check_case(binary,run,run_args,case);report['results'].append(row)
                        report['all_passed']=all(r['verified'] for r in report['results'])
                        report_path.write_text(json.dumps(report,indent=2)+'\n')
                        print(game,skill,difficulty,phase,mode,'PASS' if row['verified'] else 'FAIL',row['result'],flush=True)
                        if not row['verified']:raise SystemExit(1)


if __name__=='__main__':main()
