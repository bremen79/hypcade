#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Regression checks for revision isolation, alias history and native ABI."""
import argparse
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import cine_rules as cine
import ace91_rules
import rom_tables
from rom_kernel import Kernel

class RomFamilyTest(unittest.TestCase):
 def test_layouts_are_independent_copies_of_the_common_registry(self):
  from rom_registry import PROFILES,layouts
  spec=cine.layout('aceeuro');spec['roots']=0
  self.assertEqual(PROFILES['aceeuro']['roots'],0xd43)
  copy=layouts('cine');copy['ace']['crc'][0]=0
  self.assertNotEqual(copy['ace']['crc'],PROFILES['ace']['crc'])
 def test_early_ace_history_only_overwrites_consumed_queue_prefix(self):
  model=object.__new__(cine.EarlyAceBase);model.queue=[2,3,16,5,9,10,11,17,14,13]
  self.assertEqual(model.alias_history(16),0x82)
  self.assertEqual(model.alias_history(17),0x83)
  self.assertIsNone(model.alias_history(15))
  model.queue=[17,3,16]
  with self.assertRaisesRegex(ValueError,'unconsumed'):model.alias_history(17)
 def test_relocated_z80_alternate_player_pointer_does_not_leak(self):
  # EXX; LD A,E; LD (A000),A; RET. Original test bytes, no commercial ROM.
  rom=bytearray(512);rom[0x100:0x106]=bytes.fromhex('d97b3200a0c9')
  with tempfile.TemporaryDirectory() as folder:
   kernel=Kernel(bytes(rom),Path(folder))
   ram,_=kernel.call(bytes(1024),0x100,alternate_de=0xa234)
   self.assertEqual(ram[0],0x34)
   ram,_=kernel.call(bytes(1024),0x100)
   self.assertEqual(ram[0],0x30)
   with self.assertRaises(ValueError):kernel.call(bytes(1024),0x100,alternate_de=-1)
 def test_control_flags_are_mutually_exclusive_and_default_to_cardinal(self):
  p=argparse.ArgumentParser();cine.control_options(p)
  self.assertTrue(p.parse_args([]).no_diagonals)
  self.assertTrue(p.parse_args(['--no-diagonals']).no_diagonals)
  self.assertFalse(p.parse_args(['--allow-diagonals']).no_diagonals)
 def test_i86_kernel_executes_rep_and_advances_the_destination(self):
  from i86_rom_kernel import Kernel as I86Kernel
  data=bytearray(65536);data[0x100:0x10b]=bytes.fromhex('b90300bf00a1b007f3aac3')
  with tempfile.TemporaryDirectory() as folder:
   kernel=I86Kernel(folder);actual=kernel.call(data,0x100)
   self.assertEqual(actual[0xa100:0xa104],bytes([7,7,7,0]))
 def test_i86_window_with_current_step_target_does_not_shadow_later_window(self):
  model=object.__new__(ace91_rules.Rules);model.optimistic_windows=False
  record=dict(step=5,trailer=[0,9,100,0],inputs=[dict(slot=0,control=8,delay=0,ends=[12,27,43],outcomes=[9,5,7])])
  regions=model.regions(record)
  self.assertIn(13,regions[8,2,7])
  self.assertNotIn(12,regions[8,2,7])
  self.assertNotIn((8,1,5),regions)
 def test_i86_restart_does_not_break_shortest_input_potentials(self):
  graph=dict(states=[0,1,2],goals=[2],actions=[[((1,0,1),[1]),((2,0,2),[2])],[((0,0,0),[0])],[]])
  self.assertEqual(ace91_rules.input_distances(graph,[2],with_records=True),[(1,2),(1,3),(0,1)])
 def test_91_parser_rejects_unpinned_revision(self):
  with self.assertRaisesRegex(ValueError,'Unknown ROM'):ace91_rules.Rules(bytes(65536),'ace91',1)
 def test_every_rom_uses_one_registry_and_engine_family(self):
  from rom_registry import PROFILES
  import euro_tables
  self.assertEqual(set(PROFILES),set(rom_tables.LAYOUTS)|set(euro_tables.LAYOUTS)|set(ace91_rules.SPECS))
  self.assertEqual(len(PROFILES),20)
  self.assertEqual(cine.layout('lair_n1')['count'],80)
  self.assertEqual(cine.layout('lair')['count'],94)
  self.assertTrue(rom_tables.space_ace('ace_a2'))

class NativeBackendTest(unittest.TestCase):
 def test_every_profile_has_an_original_machine_backend(self):
  from rom_registry import PROFILES
  from verify_rom_policies import backend,ROOT
  for game,spec in PROFILES.items():
   script,args=backend(game)
   self.assertTrue((ROOT/script).is_file(),game)
   if spec['decoder']=='i86':self.assertEqual(script,'verify_ace91.py')
   elif spec['decoder']=='euro_dl':self.assertEqual(script,'verify_euro_policies.py')
   elif spec['hardware']=='cine':self.assertEqual(script,'verify_cine_policies.py')
   else:self.assertEqual(script,'verify_european_ace.py')

class PublicationControlTest(unittest.TestCase):
 def test_cardinal_only_negative_certificate_is_not_published(self):
  import cost_runtime,json
  with tempfile.TemporaryDirectory() as folder:
   folder=Path(folder)
   (folder/'ace91.json').write_text(json.dumps(dict(kind='ArcadeI86Policy',no_diagonals=True)))
   cost_runtime.write_outputs(folder,['ace91'],['ace91'])
   manifest=json.loads((folder/'manifest.json').read_text())
   self.assertEqual(manifest['delivery_profiles'],[])
   self.assertIn('ace91',manifest['excluded_from_delivery'])
   self.assertNotIn('ace91_rules[]',(folder/'arcade_i86_moves.inc').read_text())

if __name__=='__main__':unittest.main()
