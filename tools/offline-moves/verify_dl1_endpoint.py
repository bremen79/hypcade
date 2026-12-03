#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""F2 endpoint witness from a physical F prefix, followed by cost-plus-future.

Only switch timing is reused. The actual F2 ROM supplies all state, rooms and
rewards. A fresh independent replay checks every resulting state hash, accepted
command and successful ROM footer. No prefix state is imported from F.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import cine_rules as cine
import moves
import verify_counted_watch as counted

PREFIX=r'''
    const char *prefix=getenv("HYPCADE_PREFIX_TRACE");
    if(prefix) {
        FILE *f=fopen(prefix,"r");if(!f)return 2;
        char line[512];if(!fgets(line,sizeof line,f)){fclose(f);return 2;}
        while(m.board.ram[0x54]<=8 && fgets(line,sizeof line,f)) {
            unsigned control,terminal;uint64_t press,release,until;char from[33],to[33];
            if(sscanf(line,"%u %" SCNu64 " %" SCNu64 " %" SCNu64 " %32s %32s %u",&control,&press,&release,&until,from,to,&terminal)!=7 ||
              (control && control!=1 && control!=2 && control!=4 && control!=8 && control!=16) || press<m.board.cycles || release<press || until<release) {fclose(f);return 2;}
            RomPlayStep *p=&played[played_count++];memset(p,0,sizeof *p);strcpy(p->from,checkpoint);
            p->edge.control=control;p->edge.press_cycle=press;p->edge.release_cycle=release;p->edge.until_cycle=until;
            run_until(&m,press);
            if(control){
                RomChoice *best=NULL;unsigned scene=m.board.ram[14]&127,step=m.board.ram[15]&127;
                for(unsigned ci=0;ci<choice_count;ci++)if(choices[ci].scene==scene&&choices[ci].step==step&&(!best||choices[ci].rank<best->rank))best=choices+ci;
                if(!best||best->control!=control){fprintf(stderr,"Prefix differs from candidate first control at %u,%u\n",scene,step);fclose(f);return 2;}
                set_input(&m.board.inputs,control==16?0:control,true);
            }
            run_until(&m,release);if(control)set_input(&m.board.inputs,control==16?0:control,false);
            run_until(&m,until);state_text(p->to,&m,g,ROUTE_DECISION);strcpy(checkpoint,p->to);checkpoint_cycle=m.board.cycles;
            if(player_one_lives(&m.board)!=(int)g->initial_lives){fclose(f);return 4;}
        }
        fclose(f);fprintf(stderr,"Physical prefix completed: group=%u moves=%u\n",m.board.ram[0x54],played_moves());
    }
'''

def build(folder,catalog,rom):
 folder.mkdir(parents=True,exist_ok=True);root=cine.ROOT;vendor=root/'vendor/src'
 source=(root/'rom_routes.c').read_text();site='    RouteMonitor live;monitor_start(&live,&m);'
 if source.count(site)!=1:raise ValueError('ROM route insertion site changed')
 (folder/'prefix-routes.c').write_text(source.replace(site,PREFIX+'\n'+site))
 source=(root/'cine_end_replay.c').read_text()
 source=source.replace('static CineBoard *replay_board;', 'static CineBoard *replay_board;\nstatic unsigned accepted_commands;')
 site='    if(b==replay_board && address==end_pc'
 if source.count(site)!=1:raise ValueError('ROM end observer insertion site changed')
 source=source.replace(site,'    if(b==replay_board && address==%u && b->cpu.pc==(uint16_t)(address+1))++accepted_commands;\n'%counted.acceptance_pc(rom,'lair')+site)
 site='    route_monitor=NULL;free(graph.nodes);return result;'
 source=source.replace(site,'    printf("{\\\"type\\\":\\\"accepted\\\",\\\"commands\\\":%u}\\n",accepted_commands);\n'+site)
 (folder/'end-replay.c').write_text(source)
 binaries=[]
 for name in ('prefix-routes','end-replay'):
  binary=(folder/name).resolve();subprocess.run(['cc','-O2','-ffp-contract=off','-std=c11','-D_POSIX_C_SOURCE=200809L','-DHYPCADE_OFFLINE_ROM_CATALOG="'+str(catalog.resolve())+'"','-I'+str(root),'-I'+str(vendor),str(folder/(name+'.c')),*[str(vendor/p) for p in moves.SOURCES],'-lz','-lm','-o',str(binary)],check=True);binaries.append(binary)
 return binaries

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--machine-roms',type=Path,required=True);p.add_argument('--catalog',type=Path,required=True);p.add_argument('--candidate',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output=a.output.resolve();a.output.mkdir(parents=True,exist_ok=True)
 rom=cine.load(a.machine_roms/'lair.zip','lair');model=cine.RoomModel(rom,'lair')
 table=json.loads((a.candidate/'lair.json').read_text());lines=['HYPCADE_ROM_POLICY_V1']
 for rank,index in enumerate(table['orders']['shortest']):
  state,window,target,control=table['rules'][index];lines.append(f'{state&127} {state>>7} {control} {window} {target} {rank}')
 (a.output/'shortest.policy').write_text('\n'.join(lines)+'\n')
 source=json.loads((cine.ROOT/'proof-inputs/attaining-plays.json').read_text())
 case=next(x for x in source['cases'] if x['game']=='lair_f' and x['difficulty']==3 and x['objective']=='shortest')
 prefix=a.output/'prefix.trace';prefix.write_text(case['trace']);trace=a.output/'lair-d3.trace'
 player,replayer=build(a.output/'build',a.catalog,rom)
 env=dict(os.environ,HYPCADE_PREFIX_TRACE=str(prefix))
 command=[str(player),str((a.machine_roms/'lair.zip').resolve()),'lair','ace','0',str((a.output/'shortest.policy').resolve()),str(trace),'3600','3']
 with (a.output/'play.jsonl').open('w') as log,(a.output/'play.log').open('w') as err:r=subprocess.run(command,stdout=log,stderr=err,env=env,timeout=120)
 if r.returncode:raise ValueError('F2 prefix play failed')
 branch=rom.find(bytes.fromhex('fdcb006ec2'));pc=int.from_bytes(rom[branch+5:branch+7],'little')
 frames=sorted({r['trailer'][5]|r['trailer'][6]<<8 for r in model.inventory['records'] if r['address'] in model.winning_addresses})
 env=dict(os.environ,HYPCADE_END_PC=str(pc),HYPCADE_END_FRAME0=str(frames[0]),HYPCADE_END_FRAME1=str(frames[-1]))
 command=[str(replayer),str((a.machine_roms/'lair.zip').resolve()),'lair','ace','0','3600','--difficulty','3','--replay',str(trace)]
 with (a.output/'replay.jsonl').open('w') as log,(a.output/'replay.log').open('w') as err:r=subprocess.run(command,stdout=log,stderr=err,env=env,timeout=120)
 records=[json.loads(line) for line in (a.output/'replay.jsonl').read_text().splitlines() if line.startswith('{')]
 replay=next((x for x in records if x['type']=='replay'),{});footer=next((x for x in records if x['type']=='rom_end'),{});accepted=next((x for x in records if x['type']=='accepted'),{})
 ok=r.returncode==0 and replay.get('verified') and footer.get('verified') and replay.get('move_count')==191 and accepted.get('commands')==191
 report=dict(game='lair',difficulty=3,objective='shortest',verified=bool(ok),replay=replay,rom_end=footer,accepted=accepted,rom_sha256=hashlib.sha256(rom).hexdigest(),trace_sha256=hashlib.sha256(trace.read_bytes()).hexdigest(),sources={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in [Path(__file__),a.output/'build/prefix-routes.c',a.output/'build/end-replay.c']})
 (a.output/'report.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report),flush=True)
 if not ok:raise SystemExit(1)
if __name__=='__main__':main()
