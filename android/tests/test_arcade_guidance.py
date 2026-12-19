#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Host regression checks for the production move-window decoder."""
from pathlib import Path
import argparse
import json
import re
import hashlib
import zipfile
import zlib
import subprocess
import tempfile
def audit_dl2_instructions(rom, version, source):
    """Check live layout metadata against operands in the original move loader."""
    profiles=re.findall(r'\{"(lair2[^"]*)",(\d+),(0x[0-9a-f]+)U,([^}]+)\}',source)
    row=next(row for row in profiles if int(row[1])==version)
    player,indices,table,frame,opens,closes,gate,count,items=[int(x,0) for x in row[3].split(',')]
    # Each ROM copies its original participant count and reads credits here;
    # these operands independently establish the shared score-adapter offsets.
    word=lambda n:n.to_bytes(2,'little')
    assert b'\xa1'+word(player-6)+b'\xa3'+word(player-4) in rom
    assert b'\xa1'+word(frame-2) in rom
    if version in (1,2):
        assert b'\x83\x2e'+word(frame-2)+b'\x02' in rom
    if version in (0,3):
        price=0x9602 if version==3 else 0x960e
        assert b'\xa1'+word(price)+b'\x3d\x64\x00' in rom
    if version==7:
        assert rom[0x955a:0x955c]==word(0x1239)
        assert rom[0x3c34:0x3c39]==bytes.fromhex('81 7e 9a 37 12')
    # The two earliest compilers use BX instead of SI; both multiply by 14.
    patterns=[
        rb'\x8b\x1e(..)\xd1\xe3\x8b\xb7(..)\x8b\xc6\xd1\xe6\x03\xf0\xd1\xe6\x03\xf0\xd1\xe6',
        rb'\x8b\x1e(..)\xd1\xe3\x8b\x9f(..)\x8b\xc3\xd1\xe3\x03\xd8\xd1\xe3\x03\xd8\xd1\xe3']
    matches=[]
    for index,pattern in enumerate(patterns):
        register=b'\x84' if index==0 else b'\x87'
        suffix=(b'\x8b'+register+b'(..)\xa3(..)')*5
        matches.extend(re.finditer(pattern+suffix,rom,re.S))
    assert matches, 'Expected original ROM move-window loaders'
    assert all(m.groups()==matches[0].groups() for m in matches), 'Move loaders disagree on the live layout'
    match=matches[0];fields=[int.from_bytes(x,'little') for x in match.groups()]
    assert fields[:2]==[player,indices]
    assert fields[2::2]==[table+2,table+4,table+6,table+8,table+10]
    assert fields[7]==opens and fields[11]==closes
    # The accepted-window comparisons use this same live frame counter.
    assert b'\x39\x06'+frame.to_bytes(2,'little') in rom or b'\xa1'+frame.to_bytes(2,'little')+b'\x39\x06'+opens.to_bytes(2,'little') in rom
    counts=[(m.start(),int.from_bytes(m.group(1),'little')) for m in re.finditer(rb'\x3b\x3e(..)\x73',rom,re.S)
            if int.from_bytes(rom[int.from_bytes(m.group(1),'little'):int.from_bytes(m.group(1),'little')+2],'little')==count]
    assert len(counts)>=1, 'Original record-count guards must match the inventory'
    if gate:
        # Native hint selection reads the pending treasure, while the item
        # lookup has separate per-player collected words in ten-byte entries.
        assert b'\x83\x7e\x04\x00\x75' in rom
        assert b'\x8b\x1e'+word(player-12) in rom
        assert b'\x80\xbf'+word(table)+b'\x04' in rom
    else:
        assert b'\x89\x0e'+word(player-12) in rom
    assert items
    assert b'\xbe'+word(items) in rom or b'\xbf'+word(items) in rom
    assert b'\x8b\x85'+word(items+2) in rom or b'\x81\xc7'+word(items+2) in rom
    assert b'\x81\xfe'+word(items+320) in rom or b'\x81\xff'+word(items+320) in rom
    return dict(loader_pcs=[m.start() for m in matches],record_count=count,
                count_guard_pc=counts[0][0],frame=frame,opens=opens,closes=closes,
                original_loader_operands_verified=True,score_participant_and_credit_operands_verified=True,
                native_treasure_selection_verified=bool(gate),item_table=items)

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--dl2-roms',type=Path,help='Optional private ZIP directory: verify all nine supported DL2 ROMs')
parser.add_argument('--sa-roms',type=Path,help='Optional ZIP directory: verify European SA and both SA91 score adapters')
parser.add_argument('--report',type=Path,help='Save optional ROM-check evidence')
args=parser.parse_args()
root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory(prefix="hypseus-guidance-") as tmp:
    binary = Path(tmp) / "guidance-test"
    subprocess.run(["c++", "-std=c++11", "-Wall", "-Wextra", "-Werror",
                    "-DHYPSEUS_GUIDANCE_HOST_TEST", "-I" + str(root / "android/app/jni"),
                    str(root / "android/tests/arcade_guidance_test.cpp"),
                    str(root / "android/app/jni/arcade_guidance.cpp"), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)

    sa_results=[]
    if args.sa_roms:
        import sys
        sys.path.insert(0,str(root/'tools/offline-moves'))
        import rom_tables, ace91_rules, rom_kernel
        for game in ('aceeuro','ace91','ace91_euro'):
            path=args.sa_roms/(game+'.zip')
            rom=rom_tables.load(path,game) if game=='aceeuro' else ace91_rules.load(path,game)
            if game.startswith('ace91'):
                assert rom[0xa61:0xa6b]==bytes.fromhex('8a4606884403c6440200')
                assert rom[0xa71:0xa79]==bytes.fromhex('884405c744060000')
                for pc in (0xcb4,0xd64): assert rom[pc:pc+3]==bytes.fromhex('558bec')
                for pc in (0xd02,0xd17,0xeb7): assert rom[pc]==0xc3
            raw=Path(tmp)/(game+'.bin');raw.write_bytes(rom)
            subprocess.run([str(binary),str(raw),game,'scoreboard'],check=True)
            original_cpu_cases=0
            if game=='aceeuro':
                kernel=rom_kernel.Kernel(rom,Path(tmp)/'z80-score')
                for player in (0,1):
                    for score in (0,1234,319498,999999):
                        ram=bytearray(1024);at=0x230+8*player
                        ram[at+1]=0x82;ram[at+2:at+5]=score.to_bytes(3,'little');ram[0x247]=player+1
                        actual,_=kernel.call(ram,0x1e44,stop=0x1e89,de=0xa000+at)
                        assert actual[0x142+3*player:0x145+3*player].hex()=='%06d'%score
                        assert actual[0x149+player]==2
                        original_cpu_cases+=1
                print('European SA: eight original-CPU score/life conversion cases passed')
            sa_results.append(dict(game=game,passed=True,original_cpu_cases=original_cpu_cases,
                                   rom_sha256=hashlib.sha256(rom).hexdigest()))

    if args.dl2_roms:
        expected={0xe9453a1b:6,0xcc23ad9f:8,0x4b9a811d:9,0x9f2660a3:1,0xdec4f2e3:2,0xaf92b612:3,0x13ec0600:0,0xd68f1b13:7,0x64706492:5};found={}
        for path in sorted(args.dl2_roms.glob('*.zip')):
            with zipfile.ZipFile(path) as archive:
                for member in archive.infolist():
                    if member.file_size!=65536:continue
                    rom=archive.read(member);crc=zlib.crc32(rom)
                    if crc not in expected:continue
                    version=expected[crc]
                    if version in found:continue
                    raw=Path(tmp)/('dl2-%d.bin'%version);raw.write_bytes(rom)
                    checked=subprocess.run([str(binary),str(raw),str(version)],check=True,text=True,capture_output=True)
                    print(checked.stdout,end="")
                    audit=audit_dl2_instructions(rom,version,(root/'android/app/jni/arcade_dl2.h').read_text())
                    audit['actionable_records']=int(re.search(r': (\d+) actionable records',checked.stdout).group(1))
                    found[version]=dict(version=version,crc32='%08x'%crc,rom_sha256=hashlib.sha256(rom).hexdigest(),passed=True,rom_instructions=audit)
        if len(found)!=9:raise ValueError('Supply all nine upstream-supported DL2 ZIPs')
        if args.report:
            sources=['android/tests/arcade_guidance_test.cpp','android/tests/test_arcade_guidance.py',
                     'android/app/jni/arcade_guidance.cpp','android/app/jni/arcade_guidance.h',
                     'android/app/jni/arcade_dl2.h','android/app/jni/arcade_signature.h','android/app/jni/arcade_lives.h',
                     'android/app/jni/android_philips_text.h','src/scoreboard/scoreboard_state.h']
            report=dict(scope='Host ROM identities, complete move-record inventories, live windows, native treasure selection and per-player collection, read-only older-ROM guidance, four-byte 3.19 prompt patches, score/life adapters and Philips text parsing; no Android runtime execution',
                        all_passed=True,cases=[found[k] for k in sorted(found)],sa_scoreboards=sa_results,
                        sources={p:hashlib.sha256((root/p).read_bytes()).hexdigest() for p in sources})
            args.report.parent.mkdir(parents=True,exist_ok=True)
            args.report.write_text(json.dumps(report,indent=2)+'\n')
