#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bounded original-i86 routines, with physical switch ports and no video."""
import ctypes
import os
from pathlib import Path
import subprocess
ROOT=Path(__file__).resolve().parent
REPO=ROOT.parents[1]
class Kernel:
 def __init__(self,folder):
  folder=Path(folder).resolve();folder.mkdir(parents=True,exist_ok=True)
  (folder/'config.h').write_text('#define USE_I86 1\n')
  library=folder/'i86-kernel.so'
  subprocess.run([os.environ.get('CXX','g++'),'-O2','-std=c++17','-shared','-fPIC','-I'+str(folder),'-I'+str(REPO/'android/third_party/SDL/include'),'-I'+str(REPO/'src/cpu'),str(ROOT/'i86_rom_kernel.cpp'),'-o',str(library)],check=True)
  self.lib=ctypes.CDLL(str(library));self.lib.kernel_call.argtypes=[ctypes.POINTER(ctypes.c_uint8)]+[ctypes.c_uint]*4
 def call(self,data,pc,*,stop=0xfff0,arg=0xc200,mask=0):
  if len(data)!=65536:raise ValueError('Expected full 64 KiB RAM and code')
  if any(type(v) is not int or not 0<=v<=65535 for v in (pc,stop,arg)) or not 0<=mask<=255:raise ValueError('Invalid routine/input parameter')
  ram=(ctypes.c_uint8*65536).from_buffer_copy(data)
  n=self.lib.kernel_call(ram,pc,stop,arg,mask)
  if not n:raise ValueError('Original i86 routine exceeded instruction budget')
  return bytearray(ram)
