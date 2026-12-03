#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Original i86/ports/player from reset and independent physical-input replay."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import ace91_rules as rules
import verify_dl2_watch as base
ROOT=Path(__file__).resolve().parent

def build(out,game,policy,production=False):
 out.mkdir(parents=True,exist_ok=True);base.prepare(out)
 driver=out/'dl2_driver.inc';driver.write_text(driver.read_text().replace('#if 1','#if 0'))
 prefix=(ROOT/'dl2_watch_machine.cpp').read_text().split('struct QueuedInput {')[0]
 prefix=prefix.replace('static const int g_dl2_ver=6','static const int g_dl2_ver=0').replace('const char *m_shortgamename="lair2"','const char *m_shortgamename="ace91"')
 if game=='ace91_euro':
  prefix=prefix.replace('static const bool g_dl2_euro=false','static const bool g_dl2_euro=true')
  stub='namespace vp932 {void write(uint8_t) {} bool data_available() {return false;} uint8_t read() {return 0;} }'
  prefix=prefix.replace(stub,'namespace vp932 {void process_command();void restoreAudio();void write(uint8_t);bool data_available();uint8_t read();}')
  player=(base.REPO/'src/ldp-in/vp932.cpp').read_text();(out/'ace91_player.inc').write_text('// Extracted unchanged from src/ldp-in/vp932.cpp; preserve its original source and notices.\n'+player[player.index('namespace vp932\n{'):])
  prefix=prefix.replace('pre_search(char *s,bool)','pre_search(const char *s,bool)')
  prefix+='\n#include <queue>\nusing std::queue;\n#define MAX_COMMAND_SIZE 31\nstruct NullLog{template<class T>NullLog&operator<<(const T&){return *this;}};static NullLog null_log;\n#undef LOGE\n#undef LOGD\n#define LOGE null_log\n#define LOGD null_log\n#include "ace91_player.inc"\n'
 prefix=prefix.replace('#include "../../src/cpu/x86/i86.cpp"','#include "../../src/cpu/mamewrap.h"\n#undef cpu_readop\nstatic unsigned char observe_opcode(unsigned);\n#define cpu_readop(A) observe_opcode(A)\n#include "../../src/cpu/x86/i86.cpp"')
 (out/'ace91_machine.inc').write_text(prefix)
 spec=rules.SPECS[game];names=dict(ROM_CRC='crc',LOADER='loader',LOADER_RETURN=None,STEP='step',ACCEPT_STORE=None,DESCRIPTORS='descriptors',BASE_FRAME='base',CURRENT_FRAME='frame',DIFFICULTY='difficulty')
 constants={k:spec[v] for k,v in names.items() if v};constants['EEPROM_BASE']=0x3f72 if game=='ace91' else 0x3cec;constants['LOADER_RETURN']=0x24f4 if game=='ace91' else 0x2272;constants['ACCEPT_STORE']=0x2603 if game=='ace91' else 0x2381;constants['POLL']=spec['poll'];constants['DURATION']=spec['trailer']+2;constants['END_ADVANCE']=4 if game=='ace91' else 8
 lines=[f'static constexpr unsigned {k}=0x{v:x};' for k,v in constants.items()];lines+=['struct Rule{unsigned scene,step,control,window,target;};']
 for name,key in [('fewest','shortest'),('farm','until-score-cap')]:
  lines.append(f'static const Rule {name}_rules[]={{')
  for state,choices in zip(policy['graph']['states'],policy['policies'][key]):
   if choices:lines.append('{'+','.join(map(str,[*state,*choices[0]['label']]))+'},')
  lines.append('};')
 (out/'ace91_policy.inc').write_text('\n'.join(lines)+'\n')
 source=ROOT/'ace91_routes.cpp';extra=[]
 if production:
  native=source.read_text().replace('#include "ace91_policy.inc"','#include "ace91_policy.inc"\n#include "arcade_guidance.h"')
  native=native.replace('unsigned off=p&65535;','unsigned off=p&65535;\n if(arcade_i86_observer)arcade_i86_observer(p,I.base[DS],I.regs.w[SI]);')
  native=native.replace('if(crc32(0,ram+0xf0000,65536)!=ROM_CRC)return 2;',
   'if(crc32(0,ram+0xf0000,65536)!=ROM_CRC)return 2;\n arcade_configure_guidance(mode,false,false);arcade_prepare_rom_guidance("'+game+'",ram,sizeof ram);if(!arcade_i86_observer)return 7;')
  a=native.index('    const Rule *rule=lookup');b=native.index('\n   }\n  }\n }\n uint64_t hash',a)
  native=native[:a]+"""    arcade_guidance_i86(player.status==LDP_PLAYING,false);
    uint64_t hint=arcade_guidance_snapshot();
    if(hint&256){mask(unsigned(hint)&31);release=ms+100;}
"""+native[b:]
  source=out/'production-routes.cpp';source.write_text(native)
  extra=['-DHYPSEUS_GUIDANCE_HOST_TEST','-I'+str(base.REPO/'android/app/jni'),str(base.REPO/'android/app/jni/arcade_guidance.cpp')]
 jdk=Path(shutil.which('javac')).resolve().parents[1];binary=out/'ace91-routes'
 subprocess.run(['g++','-O2','-std=c++17','-I'+str(out),'-I'+str(ROOT),'-I'+str(base.REPO/'android/third_party/SDL/include'),'-I'+str(base.REPO/'src/3rdparty/plog/include'),'-I'+str(jdk/'include'),'-I'+str(jdk/'include/linux'),*extra,str(source),str(base.REPO/'src/io/numstr.cpp'),'-lz','-o',str(binary)],check=True)
 return binary

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--roms',type=Path,required=True);p.add_argument('--candidate',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--game',choices=rules.SPECS,default='ace91');p.add_argument('--level',type=int,choices=(1,2,3),action='append');p.add_argument('--mode',type=int,choices=(1,2),action='append');p.add_argument('--production-guidance',action='store_true',help='Use the APK selector and read-only runtime observations');a=p.parse_args();a.output=a.output.resolve();a.output.mkdir(parents=True,exist_ok=True)
 game=a.game;rom=rules.load(a.roms/(game+'.zip'),game);raw=a.output/'program.bin';raw.write_bytes(rom);report_path=a.output/'report.json';saved=json.loads(report_path.read_text()) if report_path.exists() else {};results=saved.get('results',[]);completed={(r['level'],r['mode']) for r in results if r['verified']}
 for level in a.level or [1,2,3]:
  profile=json.loads((a.candidate/(game+'.json')).read_text());policy=json.loads((a.candidate/'proofs'/profile['proofs'][str(level)]).read_text());binary=build(a.output/('build-'+str(level)),game,policy,a.production_guidance)
  for mode in a.mode or [2,1]:
   if (level,mode) in completed:continue
   trace=a.output/f'd{level}-mode-{mode}.inputs';proofs=[]
   for replay in (0,1):
    with (a.output/f'd{level}-mode-{mode}-r{replay}.log').open('w') as err:r=subprocess.run([str(binary),str(raw),str(mode),str(trace),str(replay),'5000',str(level)],stdout=subprocess.PIPE,stderr=err,text=True,timeout=300)
    proof=json.loads(r.stdout) if r.stdout.strip() else {};proof['returncode']=r.returncode;proofs.append(proof);print(game,level,mode,replay,proof,flush=True)
    if r.returncode:break
   target=policy['initial']['fewest' if mode==2 else 'highest_score'];ok=len(proofs)==2 and all(x.get('verified') and x.get('accepted_commands' if mode==2 else 'score')==target for x in proofs)
   results.append(dict(level=level,mode=mode,verified=ok,proofs=proofs));(a.output/'report.json').write_text(json.dumps(dict(game=game,production_guidance=a.production_guidance,results=results,all_passed=all(x['verified'] for x in results),expected_setting_policies=6,complete_setting_policies=len({(x['level'],x['mode']) for x in results if x['verified']}),rom_sha256=hashlib.sha256(rom).hexdigest(),source_sha256=hashlib.sha256((ROOT/'ace91_routes.cpp').read_bytes()).hexdigest(),scope='Original i86/driver/player from reset; EEPROM operator settings; physical input acceptance, original success branch, no lost lives and independent exact input replay'),indent=2)+'\n')
   if not ok:raise SystemExit(1)
if __name__=='__main__':main()
