/*
 * ____ DAPHNE COPYRIGHT NOTICE ____
 *
 * Copyright (C) 2001 Matt Ownby
 *
 * This file is part of DAPHNE, a laserdisc arcade game emulator
 *
 * DAPHNE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * DAPHNE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

// game.cpp
// by Matt Ownby

#include "config.h"

#include <zlib.h>      // for CRC checking
#include <algorithm>
#include <string>      // STL strings, useful to prevent buffer overrun
#include <plog/Log.h>
#include "../hypseus.h" // for get_quitflag()
#include "../io/homedir.h"
#include "../io/conout.h"
#include "../io/error.h"
#include "../io/unzip.h"
#include "../io/rom_reader.h"
#include "../io/mpo_fileio.h"
#include "../io/mpo_mem.h" // for better malloc
#include "../io/numstr.h"
#include "../ldp-out/ldp.h"
#include "../cpu/cpu-debug.h" // for set_cpu_trace
#include "../timer/timer.h"
#include "../io/input.h"
#include "../io/sram.h"
#include "../video/video.h"       // for get_screen
#include "../video/palette.h"
#include "game.h"

using namespace std; // for STL string to compile without problems ...

///////////////////////////////////////////////////////////

#ifdef CPU_DEBUG

// a generic example of how to setup debug names
struct addr_name game_addr_names[] = {{"Start", 0x0000}, {NULL, 0}};
#endif

// breaks cpu execution into trace mode from whichever point the program is at
// This function is executed by typing "break" at the daphne console
// This can't be part of the class because I can't figure out how to make it
// work =]
void g_cpu_break(char *s)
{

    // I put this here simply to get rid of warning messages
    if (s) {
    }

#ifdef CPU_DEBUG
    LOGW <<
        "TODO...";
#else
    LOGW << 
        "You have to compile withcpu::type::DEBUG defined to use the debugger!";
#endif
}

///////////////////////////////////////////////////////////

game::game()
    : m_game_paused(false),
      m_game_uses_video_overlay(true), // since most games do use video overlay,
                                       // we'll default this to true
      m_overlay_size_is_dynamic(false), // the overlay size is usually static
      m_video_overlay_count(2),  // default to double buffering because it is
                                 // conservative
      m_active_video_overlay(0), // the first overlay (0) starts out as the
                                 // active one
      m_palette_color_count(0),           // force game to specify this
      m_video_row_offset(0),              // most games will want this to be 0
      m_video_col_offset(0),              // " " "
      m_video_overlay_width(0),           // " " "
      m_video_overlay_height(0),          // " " "
      m_video_overlay_needs_update(true), // it always needs to be updated the
                                          // first time
      m_bMouseEnabled(false)              // mouse is disabled for most games
{
    memset(m_video_overlay, 0, sizeof(m_video_overlay)); // clear this structure
                                                         // so we can easily
                                                         // detect whether we
                                                         // are using video
                                                         // overlay or not
    m_uDiscFPKS = 0;
    m_disc_fps  = 0.0;
    //	m_disc_ms_per_frame = 0.0;
    m_game_type   = GAME_UNDEFINED;
    m_game_issues = NULL; // assume game has no issues unless we specify some
    m_miceDetected = -1;
#ifdef CPU_DEBUG
    addr_names = game_addr_names;
#endif

    m_num_sounds      = 0;
    m_cheat_requested = false;  // no cheats until specifically requested
    m_shortgamename   = "game"; // change this to match your game

    m_nvram_begin = NULL;
    m_nvram_size  = 0; // no nvram by default
    m_EEPROM_9536 = false;

    m_crc_disabled   = false;
    m_prefer_samples = false; // default to emulated sound
    m_fastboot       = false;

#ifndef __ANDROID__
    m_manymouse      = false;
#endif

    m_stretch        = TMS_VERTICAL_OFFSET;

    // Software scoreboard for lair/ace
    m_software_scoreboard = false;

    // overlay depth and size
    m_overlay_depth = GAME_OVERLAY_STD;
    m_overlay_upgrade = GAME_OVERLAY_DEFAULT;
    m_dynamic_overlay = false;

    // running in EmulationStation
    m_run_on_es = false;

    // Set an outline border
    m_outline_border = 0;
    m_outline_border_color = 0;
}

game::~game()
{
}

// call this instead of init() directly to ensure that some universal stuff gets
// taken care of
bool game::pre_init()
{
    // compute integer values that we will actually use in practice
    // (floating point is expensive on some platforms so eliminate it for
    // recurring computations)
    if (m_disc_fps != 0.0) {
        m_uDiscFPKS = (unsigned int)((m_disc_fps * 1000.0) +
                                     0.5); // frames per kilosecond (same
                                           // precision, but an int instead of a
                                           // float)
    }

    // if we have nvram that we need to load
    if (m_nvram_size > 0) {
        if (m_EEPROM_9536) {
            string filename = m_nvram_filename;
            filename += ".gz"; // trail w/ gz since it'll be compressed
            sram_load(filename.c_str(), (unsigned char *)m_EEPROM_9536_begin, m_nvram_size);
        } else {
            string filename = m_shortgamename;
            filename += ".gz"; // trail w/ gz since it'll be compressed
            sram_load(filename.c_str(), m_nvram_begin, m_nvram_size);
        }
    }

    return init();
}

// generic game initialization
bool game::init()
{
    bool result = true;

    cpu::init();
    return result;
}

// generic game start function.  Starts the game playing (usually just begins
// executing the cpu(s) )
void game::start() { cpu::execute(); }

// call this instead of shutdown directly
void game::pre_shutdown()
{
    save_sram();
    shutdown();
}

// called to ensure sram is saved even if Daphne is terminated improperly
void game::save_sram()
{
    // if we have nvram that we need to save to disk
    if (m_nvram_size > 0) {
        if (m_EEPROM_9536) {
            string filename = m_nvram_filename;
            filename += ".gz"; // trail w/ gz since it'll be compressed
            sram_save(filename.c_str(), (unsigned char *)m_EEPROM_9536_begin, m_nvram_size);
        } else {
            string filename = m_shortgamename;
            filename += ".gz"; // trail w/ gz since it'll be compressed
            sram_save(filename.c_str(), m_nvram_begin, m_nvram_size);
        }
    }
}

// generic game shutdown function
void game::shutdown() { cpu::shutdown(); }

// generic game reset function
void game::reset() { cpu::reset(); }

// does anything special needed to send an IRQ
void game::do_irq(unsigned int which_irq)
{
    // get rid of warnings
    if (which_irq) {
    }

    LOGW << "Unhandled IRQ in generic game class!  This is "
                    "probably not what you want!";
}

// does anything special needed to send an NMI
void game::do_nmi()
{
    LOGW << "Unhandled NMI in generic game class!  This is "
                    "probably not what you want!";
}

// reads a byte from a 16-bit address space
Uint8 game::cpu_mem_read(Uint16 addr) { return m_cpumem[addr]; }

// reads a byte from a 32-bit address space
Uint8 game::cpu_mem_read(Uint32 addr) { return m_cpumem[addr]; }

// writes a byte to a 16-bit addresss space
void game::cpu_mem_write(Uint16 addr, Uint8 value) { m_cpumem[addr] = value; }

// writes a byte to a 32-bit address space
void game::cpu_mem_write(Uint32 addr, Uint8 value) { m_cpumem[addr] = value; }

// reads a byte from the cpu's port
Uint8 game::port_read(Uint16 port)
{
    port &= 0xFF;
    LOGW << fmt("CPU port %x read requested, but this function is "
                  "unimplemented!", port);
    return (0);
}

// writes a byte to the cpu's port
void game::port_write(Uint16 port, Uint8 value)
{
    port &= 0xFF;
    LOGW << fmt("CPU port %x write requested (value %x) but this "
                  "function is unimplemented!", port, value);
}

// notifies us of the new Program Counter (which most games usually don't care
// about)
void game::update_pc(Uint32 new_pc)
{
    // I put this here to get rid of warnings
    if (new_pc) {
    }
}

void game::input_enable(Uint8 input, Sint8 mouseID)
{
    // get rid of warnings
    if (input) {
    }

    LOGW << "generic input_enable function called, does nothing";
}

void game::input_disable(Uint8 input, Sint8 mouseID)
{
    // get rid of warnings
    if (input) {
    }

    LOGW << "generic input_disable function called, does nothing";
}

// Added by ScottD
void game::OnMouseMotion(Uint16 x, Uint16 y, Sint16 xrel, Sint16 yrel, Sint8 mouseID)
{
    // get rid of warnings
    if (x || y || xrel || yrel) {
    }

    LOGW << "generic mouse_motion function called, does nothing";
}

void game::ControllerAxisProxy(Uint8 a, Sint16 v, Uint8 id)
{
    // get rid of warnings
    if (a || v) {
    }

    LOGD << "generic controller_axis_proxy function called, does nothing";
}

// by default, this is ignored, but it should be used by specific game drivers
// to stay in sync with the laserdisc
void game::OnVblank() {}

void game::OnLDV1000LineChange(bool bIsStatus, bool bIsEnabled)
{
    // get rid of warnings
    if (bIsStatus || bIsEnabled) {
    }
}

// does any video initialization we might need
// returns 'true' if the initialization was successful, false if it failed
// It is good to use generic video init and shutdown functions because then we
// minimize the possibility of errors such as forgetting to call
// palette_shutdown
bool game::init_video()
{
    int index = 0;
    bool result = false;

    SDL_PixelFormat format = (m_overlay_depth == GAME_OVERLAY_STD) ?
                     SDL_PIXELFORMAT_INDEX8 : SDL_PIXELFORMAT_RGBA32;

    video::reset_yuv_overlay();
    if (!video::init_display()) return false;

    if (get_game_type() != GAME_SINGE)
        video::set_game_window(m_shortgamename);

    // if this particular game uses video overlay (most do)
    if (m_game_uses_video_overlay) {
        // safety check, make sure variables are initialized like we expect them
        // to be ...
        if ((m_video_overlay_width != 0) && (m_video_overlay_height != 0) &&
            (m_palette_color_count != 0)) {
            result = true; // assume true here and find out false

            // create each buffer
            for (index = 0; index < m_video_overlay_count; index++) {
                m_video_overlay[index] = SDL_CreateSurface(m_video_overlay_width,
                                m_video_overlay_height, format);

                // check to see if we got an error (this should never happen)
                if (!m_video_overlay[index]) {
                    LOGE << "SDL_CreateRGBSurfaceWithFormat failed in init_video!";
                    result = false;
                }
            }

            // if we created the surfaces alright, then allocate space for the
            // color palette
            if (result && m_overlay_depth == GAME_OVERLAY_STD) {
                result = palette::initialize(m_palette_color_count);
                if (result) {
                    palette_calculate();
                    palette::finalize();
                }
            }

            video::set_overlay_offset(m_video_col_offset, m_video_row_offset);

        } // end if video overlay is used

        // if the game has not explicitely specified those variables that we
        // need ...
        else {
            LOGW << "See init_video() inside game.cpp for what you need to "
                       "do to fix a problem";
            // If your game doesn't use video overlay, set
            // m_game_uses_video_overlay to false ...
        }
    } // end if game uses video overlay

    // else game doesn't use video overlay, so we always return true here
    else {
        result = true;
    }

    // Log some stats
    video::notify_stats(m_video_overlay_width, m_video_overlay_height, "o");

    return (result);
}

// shuts down any video we might have initialized
void game::shutdown_video()
{
    int index = 0;

    palette::shutdown(); // de-allocate memory in color palette routines

    for (index = 0; index < m_video_overlay_count; index++) {
        // only free surface if it has been allocated (if we get an error in
        // init_video, some surfaces may not be allocated)
        if (m_video_overlay[index] != NULL) {
            SDL_DestroySurface(m_video_overlay[index]);
            m_video_overlay[index] = NULL;
        }
    }
}

// Note: The way it is implemented works only for UPscaling the game-graphics.
//       If game graphic needs to be DOWNscaled, multiple pixels would have to
//       be
//       combined into one pixel of the resulting surface.
void Scale(SDL_Surface *src, SDL_Surface *dst, long *matrix)
{
    long i;
    long m = dst->w * dst->h;

    Uint8 *srcpixmap = (Uint8 *)src->pixels;
    Uint8 *dstpixmap = (Uint8 *)dst->pixels;

    for (i = 0; i < m; i++) {
        dstpixmap[i] = srcpixmap[matrix[i]];
    } /*endfor*/
}
// end-add

// generic function to ensure that the video buffer gets drawn to the screen,
// will call repaint()
void game::blit()
{
    if (get_quitflag()) return;

    // if something has actually changed in the game's video, blit() will
    // probably get called regularly on each screen refresh,
    // and we don't want to call the potentially expensive repaint()
    // unless we have to.
    if (m_video_overlay_needs_update) {
        m_active_video_overlay++; // move to the next video buffer (in case we
                                  // are supporting more than one buffer)

        // check for wraparound ... (the count will be the last index+1, which
        // is why we do >= instead of >)
        if (m_active_video_overlay >= m_video_overlay_count) {
            m_active_video_overlay = 0;
        }
        repaint(); // call game-specific function to get palette refreshed
        // A resize during repaint can tear down the display and fail to rebuild it.
        if (get_quitflag()) return;
        m_video_overlay_needs_update =
            false; // game will need to set this value to true next time it
                   // becomes needful for us to redraw the screen

        video::vid_update_overlay_surface(m_video_overlay[m_active_video_overlay]);
    }
    video::vid_blit();
}

// forces the video overlay to be redrawn to the screen
// This is necessary when the screen has been clobbered (such as when the debug
// console is down)
void game::force_blit()
{
    // if the game uses a video overlay, we have to go through this blit
    // routine to update a bunch of variables
    if (m_game_uses_video_overlay) {
        m_video_overlay_needs_update = true;
        blit();
    }

    // otherwise we can just call repaint directly
    else {
        repaint();
    }
}

// sets up the game's palette, this is a game-specific function
void game::palette_calculate()
{
    SDL_Color temp_color = {0};

    // fill color palette with sensible grey defaults
    for (int i = 0; i < m_palette_color_count; i++) {
        temp_color.r = (unsigned char)i;
        temp_color.g = (unsigned char)i;
        temp_color.b = (unsigned char)i;
        palette::set_color(i, temp_color);
    }
}

// redraws the current active video overlay buffer (but doesn't blit anything to
// the screen)
// This is a game-specific function
void game::repaint() {}

// allows us to force a resize (game specific) of the main window for HD content
void game::resize()
{
    static bool rs = false;

    if (rs) return;

    if (g_ldp->lock_overlay(1000)) {

        shutdown_video();

        if (!init_video()) {
            LOGW <<
                "Fatal Error trying to re-allocate overlay surface!";
            set_quitflag();
        }

        g_ldp->unlock_overlay(1000);

    } else {
        LOGW << fmt("%s : Timed out trying to get a lock on the yuv "
                   "overlay", m_shortgamename);
    }
    rs = true;
}

void game::set_video_overlay_needs_update(bool value)
{
    m_video_overlay_needs_update = value;
}

Uint8 game::get_overlay_depth() { return m_overlay_depth; }

unsigned int game::get_video_overlay_height() { return m_video_overlay_height; }

unsigned int game::get_video_overlay_width() { return m_video_overlay_width; }

unsigned int game::get_outline_border() { return m_outline_border; }
unsigned int game::get_outline_border_color() { return m_outline_border_color; }

int game::get_stretch_value() { return m_stretch; }

bool game::get_es_flag() { return m_run_on_es; }

bool game::get_dynamic_overlay() { return m_dynamic_overlay; }

#ifndef __ANDROID__
bool game::get_manymouse() { return m_manymouse; }

void game::set_manymouse(bool value) { m_manymouse = value; }
#endif

bool game::get_fastboot() { return m_fastboot; }

void game::set_prefer_samples(bool value) { m_prefer_samples = value; }

void game::set_fastboot(bool value) { m_fastboot = value; }

void game::set_es_flag(bool value) { m_run_on_es = value; }

void game::set_outline_border(int value) { m_outline_border = value; }
void game::set_outline_border_color(int value) { m_outline_border_color = value; }

void game::switch_scoreboard_display() { video::vid_scoreboard_switch(); }

void game::set_dynamic_overlay(bool value) { m_dynamic_overlay = value; }

bool game::has_overlay_upgrade(Uint8 value)
{
    if (value >= 8) return false;
    return (m_overlay_upgrade & (1u << value)) != 0;
}

void game::set_overlay_upgrade(Uint8 value, bool depth)
{
    if (value >= 8) return;

    m_overlay_upgrade = (value == GAME_OVERLAY_DEFAULT)
        ? GAME_OVERLAY_DEFAULT
        : (m_overlay_upgrade | (1u << value));

    m_overlay_depth = depth ? GAME_OVERLAY_FULL : GAME_OVERLAY_STD;
}

void game::set_stretch_value(int value)
{
    if (m_stretch == TMS_VERTICAL_OFFSET)
    {
        if (m_game_type == GAME_CLIFF)
            video::set_yuv_scale(value, YUV_V);

         m_stretch -= value;
    }
}

// generic preset function, does nothing
void game::set_preset(int preset)
{
    LOGI <<
        "There are no presets defined for the game you have chosen!";
}

// generic version function, does nothing
void game::set_version(int version)
{
    LOGI << "There are no alternate versions defined for the game you "
                 "have chosen!";
}

// returns false if there was an error trying to set the bank value (ie if the
// user requested an illegal bank)
bool game::set_bank(unsigned char which_bank, unsigned char value)
{
    bool result = false; // give them an error to help them troubleshoot any
                         // problem they are having with their command line

    LOGW <<
        "ERROR: The ability to set bank values is not supported in this game.";

    return result;
}

// this is called by cmdline.cpp if it gets any cmdline parameters that it
// doesn't recognize
// returns true if this argument was recognized and processed,
// or false is this argument wasn't recognized (and therefore the command line
// is bad on a whole)
bool game::handle_cmdline_arg(const char *arg)
{
    return false; // no extra arguments supported by default
}

// prevents daphne from verifying that the ROM images' CRC values are correct,
// useful when testing new ROMs
void game::disable_crc() { m_crc_disabled = true; }

// Load each required chip into the driver's memory and report checksum mismatches.
bool game::load_roms()
{
    if (!m_rom_set && !m_rom_list) return true;
    RomReader reader([](const string &path) { return g_homedir.get_romfile(path); });
    auto load = [&](const char *filename, const char *archive, unsigned size,
                    Uint32 crc, Uint8 *destination) {
        const char *directory = archive ? archive : m_shortgamename;
        bool check_crc = !m_crc_disabled && crc != 0;
#ifdef __ANDROID__
        // In-memory life patches require the exact program revision.
        if (m_lives >= 0) check_crc = true;
#endif
        const auto result = reader.load(directory, filename, size, destination, check_crc);
        if (!result.loaded) {
            const string dir = g_homedir.get_romdir();
            LOGW << "ROM " << filename << " couldn't be found in "
                 << (dir.empty() ? "roms" : dir) << "/" << directory << "/, or in "
                 << g_homedir.get_romfile(string(directory) + ".zip");
            if (archive) {
                LOGW << "This ROM belongs to " << archive << ". That game's ROM files are also required.";
            }
            return false;
        }

        LOGI << "Loaded ROM " << filename << ", " << size << " bytes read into memory.";
        if (check_crc && !result.matches_checksum(crc)) {
            char message[160];
            snprintf(message, sizeof(message), "ROM CRC checked failed for %s, expected %x, got %x",
                     filename, crc, result.crc);
            LOGW << message;
#ifdef __ANDROID__
            if (m_lives >= 0) return false;
#endif
        }
        return true;
    };

    bool loaded = true;
    if (m_rom_set) {
        for (const auto &group : m_rom_set->groups) {
            RomMemory memory = rom_memory("program", m_cpumem);
            if (strcmp(group.region, memory.region) != 0) {
                const auto match = std::find_if(m_rom_memory.begin(), m_rom_memory.end(),
                    [&](const RomMemory &candidate) { return strcmp(group.region, candidate.region) == 0; });
                if (match == m_rom_memory.end()) {
                    LOGE << "Missing ROM memory region " << group.region << " for " << m_shortgamename;
                    return false;
                }
                memory = *match;
            }
            for (const auto &chip : group.chips) {
                if (chip.offset > memory.size || chip.size > memory.size - chip.offset) {
                    LOGE << "ROM " << chip.filename << " exceeds memory region " << group.region;
                    return false;
                }
                loaded = load(chip.filename, chip.archive, chip.size, chip.crc, memory.bytes + chip.offset);
                if (!loaded) break;
            }
            if (!loaded) break;
        }
    } else {
        for (const auto *rom = m_rom_list; rom->filename; ++rom) {
            loaded = load(rom->filename, rom->dir, rom->size, rom->crc32, rom->buf);
            if (!loaded) break;
        }
    }
    patch_roms();
    return loaded;
}

// returns true if the file in question exists, and has the proper CRC32
// 'gamedir' is which rom directory (or .ZIP file) this file is expected to be
// in
bool game::verify_required_file(const char *filename, const char *gamedir, Uint32 filecrc32)
{
    Uint8 *readme_test = NULL;
    bool passed_test   = false;
    string path        = gamedir;
    path += "/";
    path += filename;

    // TRY UNCOMPRESSED FIRST
    string uncompressed_path = g_homedir.get_romfile(path);

    struct mpo_io *io;

    io = mpo_open(uncompressed_path.c_str(), MPO_OPEN_READONLY);
    // if file is opened successfully
    if (io) {

        readme_test = new Uint8[io->size]; // allocate file buffer

        if (readme_test) {
            unsigned int crc = crc32(0L, Z_NULL, 0); // zlib crc32

            // if we are able to read in
            mpo_read(readme_test, io->size, NULL, io);

            crc = crc32(crc, readme_test, io->size);

            // if the required file has been unaltered, allow user to continue
            if (crc == filecrc32) {
                passed_test = true;
            }

            delete[] readme_test; // free allocated mem
            readme_test = NULL;
        }

        mpo_close(io);
    }

    // IF UNCOMPRESSED TEST FAILED, TRY COMPRESSED TEST ...
    if (!passed_test) {
        string zip_path = gamedir;
        zip_path += ".zip"; // we now have "/gamename.zip"
        zip_path = g_homedir.get_romfile(zip_path);

        unzFile zip_file = NULL; // pointer to open zip file (NULL if file is
                                 // closed)
        zip_file = unzOpen(zip_path.c_str());
        if (zip_file) {
            if (unzLocateFile(zip_file, filename, 2) == UNZ_OK) {
                unz_file_info info;

                // get CRC
                unzGetCurrentFileInfo OF((zip_file, &info, NULL, 0, NULL, 0, NULL, 0));

                if (info.crc == filecrc32) {
                    passed_test = true;
                }
            }
            unzClose(zip_file);
        }
    }

    return passed_test;
}

// modify roms (apply cheats, for example) after they are loaded
// this can also be used for any post-rom-loading procedure, such as verifying
// the existence of readme files for DLE/SAE
void game::patch_roms() {}

// how many pixels down to shift video overlay
int game::get_video_row_offset() { return m_video_row_offset; }

// how many pixels to the right to shift video overlay
int game::get_video_col_offset() { return m_video_col_offset; }

void game::set_video_col_offset(int value)
{
    static int prev = m_video_col_offset;
    if (value != prev)
    {
        video::set_overlay_offset(value, m_video_row_offset);
        prev = value;
    }
}

SDL_Surface *game::get_video_overlay(int index)
{
    SDL_Surface *result = NULL;

    // safety check
    if (index < m_video_overlay_count) {
        result = m_video_overlay[index];
    }

    return result;
}

// gets surface that's being drawn
SDL_Surface *game::get_active_video_overlay()
{
    return m_video_overlay[m_active_video_overlay];
}

// mainly used by ldp-vldp.cpp so it doesn't print a huge warning message if the
// overlay's size is dynamic
bool game::is_overlay_size_dynamic() { return m_overlay_size_is_dynamic; }

// end-add

// enables a cheat (any cheat) in the current game.  Unlimited lives is probably
// the most common.
void game::enable_cheat() { m_cheat_requested = true; }

unsigned int game::get_disc_fpks() { return m_uDiscFPKS; }

// UPDATE : it's too expensive to use floating point on some platforms, so we
// are phasing this function out in favor of integer operations.
// returns how many ms per frame the disc runs at
// double game::get_disc_ms_per_frame()
//{
//	return m_disc_ms_per_frame;
//}

Uint8 game::get_game_type() { return m_game_type; }

Uint32 game::get_num_sounds() { return m_num_sounds; }

const char *game::get_sound_name(int whichone)
{
    return m_sound_name[whichone];
}

// returns a string of text that explains the problems with the game OR else
// null if the game has no problems :)
const char *game::get_issues() { return m_game_issues; }

void game::set_issues(const char *issues) { m_game_issues = issues; }

void game::toggle_game_pause()
{
    // if the game is already paused ...
    if (m_game_paused) {
        cpu::unpause();
        g_ldp->pre_play();
        m_game_paused = false;
    }

    // for now we will only support game pausing if the disc is playing
    else if (g_ldp->get_status() == LDP_PLAYING) {
        //		char frame[6];
        //		Uint16 cur_frame = g_ldp->get_current_frame();

        cpu::pause();
        g_ldp->pre_pause();

        // If seek delay is enabled, we can't search here because the seek delay
        // depends
        //  upon the cpu running (ie pre_think getting called regularly)
        /*
        g_ldp->framenum_to_frame(cur_frame, frame);
        g_ldp->pre_search(frame, false);	// pause the disc on the frame we
        think we're on (not the frame we're actually on)

        // wait for seek to complete
        // (using non-blocking seeking to avoid an extra cpu::pause)
        while (g_ldp->get_status() == LDP_SEARCHING)
        {
            make_delay(1);
        }
        */

        m_game_paused = true;
    }
}

const char *game::get_shortgamename() { return m_shortgamename; }

#ifdef CPU_DEBUG
// returns either a name for the address or else NULL if no name exists
// Used for debugging to improve readability (to assign function and variable
// names)
const char *game::get_address_name(unsigned int addr)
{

    const char *name = NULL;
    int i            = 0;

    // loop until we've hit the end of our memory names or until we've found a
    // match
    for (;;) {
        // if we're at the end of the list
        if (addr_names[i].name == NULL) {
            break;
        } else if (addr_names[i].address == addr) {
            name = addr_names[i].name;
            break;
        }
        i++;
    }

    return (name);
}

#endif //cpu::type::DEBUG

bool game::get_mouse_enabled() { return m_bMouseEnabled; }

int game::get_mice_detected() { return m_miceDetected; }

void game::set_mice_detected(int thisMany) { m_miceDetected = thisMany; }

bool game::getGameNeedsOverlayUpdate() { return m_video_overlay_needs_update; }

void game::setGameNeedsOverlayUpdate(bool val) { m_video_overlay_needs_update = val; }
