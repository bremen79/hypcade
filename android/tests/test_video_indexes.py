#!/usr/bin/env python3
# Hypcade: Copyright (C) 2026 Francesco Orabona.
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise production index validation and atomic publication without video assets."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[2]
code=r'''
#include "src/vldp/android_index.h"
#include <cassert>
#include <fstream>
static void write_index(const std::string &p, int finished=1, uint64_t offset=0) {
 FILE *f=fopen(p.c_str(),"wb"); assert(f);
 dat_header h{}; h.version=DAT_VERSION; h.finished=finished; h.length=100;
 fwrite(&h,sizeof(h),1,f);fwrite(&offset,8,1,f);fclose(f);
}
int main(int argc,char **argv) {
 std::string root=argv[1], video=root+"/clip.m2v", index=root+"/clip.dat";
 std::ofstream(video)<<std::string(100,'x'); mkdir((root+"/indexes").c_str(),0700);
 auto valid = [&](const char *p) { return android_index_file_valid(p,100); };
 auto reuse = [&](const std::string &expected) {
     struct stat info{};
     assert(stat(video.c_str(),&info) == 0);
     assert(android_get_or_create_index(video,100,info.st_mtime,root,
         [](const char *) { return false; }) == expected);
 };
 reuse("");
 write_index(index);reuse(index);
 write_index(index,0);reuse("");
 write_index(index,1,100);reuse("");
 write_index(index,1,UINT64_MAX);reuse("");
 write_index(index);std::ofstream(index,std::ios::app)<<'x';reuse("");
 write_index(index);assert(!android_index_file_valid(index,101));
 assert(!android_index_publish(index,[&](char *p){write_index(p,0);return false;}));
 assert(valid(index.c_str())); // interrupted generation preserved old table
 assert(android_index_publish(index,[&](char *p){write_index(p);return true;}));
 remove(index.c_str());
 struct stat info{};
 assert(stat(video.c_str(),&info) == 0);
 auto cache=android_index_cache(video,100,info.st_mtime,root);write_index(cache);
 reuse(cache);
 // /proc is unwritable even when this test runs as root.
 assert(!android_index_publish("/proc/hypcade-test.dat",[](char*){assert(false);return true;}));
 assert(android_index_publish(cache,[&](char*p){write_index(p);return true;}));
 for (const auto &name : {index,cache}) remove(name.c_str());

 // Include a start code spanning read buffers, and both I and P pictures.
 std::string bytes(199998, static_cast<char>(0xff));
 bytes.replace(0,8,"\x00\x00\x01\xb3\x2d\x01\xe0\x24",8);
 bytes.append("\x00\x00\x01\x00\x00\x08",6);
 bytes.append("\x00\x00\x01\xb5\x80\x00\x01",7);
 bytes.append("\x00\x00\x01\x00\x00\x10",6);
 std::ofstream(video,std::ios::binary).write(bytes.data(),bytes.size());
 auto proceed = [](uint64_t) { return true; };
 assert(android_prepare_video_index(video,root,[](uint64_t n){return n < 200000;})
     == AndroidVideoIndex::Failed);
 assert(!android_index_file_valid(index,bytes.size()));
 assert(android_prepare_video_index(video,root,proceed) == AndroidVideoIndex::Created);
 assert(android_prepare_video_index(video,root,[](uint64_t){assert(false);return false;})
     == AndroidVideoIndex::Reused);
 std::ifstream table(index,std::ios::binary);
 dat_header h{};
 uint64_t offsets[2]{};
 table.read(reinterpret_cast<char *>(&h),sizeof(h));
 table.read(reinterpret_cast<char *>(offsets),sizeof(offsets));
 assert(table && table.peek() == EOF && h.finished == 1 && h.uses_fields == 1 &&
     h.length == bytes.size() && offsets[0] == 199998 && offsets[1] == UINT64_MAX);
 table.close();
 remove(index.c_str());

 // Mixed picture structures and short reads must leave no usable index.
 bytes.append("\x00\x00\x01\xb5\x80\x00\x03",7);
 std::ofstream(video,std::ios::binary).write(bytes.data(),bytes.size());
 assert(android_prepare_video_index(video,root,proceed) == AndroidVideoIndex::Failed);
 assert(!mpegscan::write_index(index.c_str(),bytes.size(),[](void *,unsigned int){return 0;},proceed));
 assert(!std::ifstream(index));
}
'''
with tempfile.TemporaryDirectory() as tmp:
 p=Path(tmp);(p/'test.cpp').write_text(code)
 subprocess.run(['c++','-std=c++17','-D__ANDROID__','-I',str(root),str(p/'test.cpp'),
                 str(root/'src/vldp/mpegscan.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test'),tmp],check=True)
 assert not list(p.rglob('*.tmp-*'))
print('Video index scanning, reuse, validation, cancellation and atomic publication passed')
