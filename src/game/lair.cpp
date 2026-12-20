/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* Hypcade modification notice (2026-11-08): modified for Android arcade
 * integration. See android/MODIFICATIONS.md. Original notices are retained below. */
#ifdef __ANDROID__
#include "../../android/app/jni/arcade_guidance.h"
#include "../../android/app/jni/arcade_lives.h"
#endif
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

// Dragon's Lair/Space Ace driver for DAPHNE
// started by Matt Ownby
// contributions made by Mark Broadhead, Robert DiNapoli, Jeff Kulczycki
// If you don't see your name here, feel free to add it =]

#include "config.h"

// Win32 doesn't use strcasecmp, it uses stricmp (lame)
#ifdef WIN32
#define strcasecmp stricmp
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <plog/Log.h>
#include "lair.h"
#include "../ldp-in/ldv1000.h"
#include "../ldp-in/pr7820.h"
#include "../ldp-out/ldp.h"
#include "../scoreboard/scoreboard_collection.h"
#include "../scoreboard/usb_util.h"
#include "../video/led.h"
#include "../video/palette.h"
#include "../io/conout.h"
#include "../io/error.h"
#include "../sound/sound.h"
#include "../cpu/cpu.h"
#include "../cpu/generic_z80.h"

bool g_bUsbAnnunciator = false;
bool g_bBootLog = true;

//////////////////////////////////////////////////////////////////////////

// lair class constructor (default the rev F2 roms)
lair::lair() : m_bUseAnnunciator(false), m_pScoreboard(NULL)
{
    select_roms(roms::lair.initial);
    memset(m_cpumem, 0, cpu::MEM_SIZE);
    m_switchA      = 0x22;
    m_switchB      = 0xD8;
    m_joyskill_val = 0xFF; // all input cleared
    m_misc_val     = 0x7F; // bit 7 and 6 alternated, and bits 0-3 all set (bits 4-5
                           // are unused)

    // Scoreboard starts off being visible
    m_bScoreboardVisibility = true;

    struct cpu::def cpu;
    memset(&cpu, 0, sizeof(struct cpu::def));
    cpu.type          = cpu::type::Z80;
    cpu.hz            = LAIR_CPU_HZ;
    cpu.irq_period[0] = LAIR_IRQ_PERIOD;
    cpu.nmi_period    = (1000.0 / 60.0); // dragon's lair has no NMI.  We use this
                                      // to time the LD-V1000 strobes since it's
                                      // convenient
    cpu.initial_pc        = 0;
    cpu.must_copy_context = false;
    cpu.mem = m_cpumem;
    cpu::add(&cpu); // add this cpu to the list (it will be our only one)

    struct sound::chip soundchip;
    soundchip.type = sound::CHIP_AY_3_8910; // Dragon's Lair hardware uses the
                                          // ay-3-8910
    soundchip.hz = LAIR_CPU_HZ / 2; // DL halves the CPU clock for the sound
                                    // chip
    m_soundchip_id = sound::add_chip(&soundchip);

    m_disc_fps  = 23.976;
    m_game_type = GAME_LAIR;

    m_video_overlay_width  = 320;
    m_video_overlay_height = 240;
    m_palette_color_count  = 256;
    m_overlay_size_is_dynamic = true;
    m_game_uses_video_overlay = true; // this game by default now has
                                       // to use video overlay
    m_video_overlay_needs_update = false;
    m_video_no_overlay = false;

    ldv1000::enable_instant_seeking(); // make the LD-V1000 perform instantaneous
                                      // seeks because we can
    m_status_strobe_timer = 0;
    m_uses_pr7820         = false; // only used by lairalt()
    m_leds_cleared        = false; // hack so we can execute the clear command just
                            // once

    m_num_sounds              = 3;
    m_sound_name[S_DL_CREDIT] = "dl_credit.wav";
    m_sound_name[S_DL_ACCEPT] = "dl_accept.wav";
    m_sound_name[S_DL_BUZZ]   = "dl_buzz.wav";
}

void lair::set_version(int version)
{
    if (m_rom_set == &roms::lair.initial) {
        select_roms(roms::lair.select(*m_rom_set, version).set);
    } else {
        game::set_version(version);
    }
}

void lair::patch_roms()
{
    // Only F and F2 have both LD A, $F0 startup delays at these offsets.
    if (m_fastboot && m_cpumem[0x121a] == 0x3e && m_cpumem[0x121b] == 0xf0 &&
        m_cpumem[0x1234] == 0x3e && m_cpumem[0x1235] == 0xf0) {
        m_cpumem[0x121b] = 0x00;
        m_cpumem[0x1235] = 0x00;
    }
}

// dragon's lair enhanced class constructor
dle11::dle11()
{
    select_roms(roms::dle11.initial);
    m_game_type     = GAME_DLE1;
}

void dle11::patch_roms()
{
    bool passed_test = false;

    // NOW check to make sure the DLE readme file is present and unaltered
    // Dave Hallock requested this check to make sure sites don't remove his
    // readme file
    // and distribute DLE.

    passed_test = verify_required_file("readme11.txt", "dle11", 0x4BF84551);

    // if they failed the test then exit hypseus
    if (!passed_test) {
        LOGI << "DLE readme11.txt file is missing or altered.";
        LOGI << "Please get the original readme11.txt file from "
                     "www.d-l-p.com, thanks.";
        set_quitflag();
    }

    if (m_fastboot) {
        m_cpumem[0x121b] = 0x00;
        m_cpumem[0x1235] = 0x00;
    }
}

// dragon's lair enhanced v2.x class constructor
dle2::dle2()
{
    // We need to differentiate between GAME_LAIR and GAME_DLE2 because
    //  print_board_info() only works with rev F2 (and probably DLE v1 too).
    // It is known not to work with DLE v2
    m_game_type = GAME_DLE2;

    select_roms(roms::dle2.initial);
}

void dle2::set_version(int version)
{
    const auto selected = roms::dle2.select(*m_rom_set, version);
    if (selected.supported) select_roms(selected.set);
    else LOGW << "Unsupported -version parameter, ignoring...";
}

// DLE v2.x test to make sure readme20.txt file is present and unaltered
void dle2::patch_roms()
{
    bool passed_test = false;

    if (strcasecmp(m_shortgamename, "dle20") == 0) {
        if (!(passed_test = verify_required_file("readme20.txt", "dle20", 0x51C50010))) {
            LOGI << "DLE readme20.txt file is missing or altered.";
            LOGI << "Please get the original file from "
                         "http://www.d-l-p.com.  Thanks.";
            set_quitflag();
        }
    } else {
        if (!(passed_test = verify_required_file("readme21.txt", "dle21", 0xA68F0D21))) {
            LOGI << "DLE readme21.txt file is missing or altered.";
            LOGI << "Please get the original file from "
                         "http://www.d-l-p.com.  Thanks.";
            set_quitflag();
        }
    }

    if (m_fastboot && strcasecmp(m_shortgamename, "dle21") == 0) {
        m_cpumem[0x121b] = 0x00;
        m_cpumem[0x123d] = 0x58;
        g_bBootLog = false;
    }
}

// Space Ace class constructor
ace::ace()
{
    select_roms(roms::ace.initial);
    m_game_type     = GAME_ACE;
    m_switchA       = 0x3D; // 2 coins/credit, attract mode audio always on
    m_switchB       = 0xFE; // 5 lives
}

// ace supports multiple rom revs
void ace::set_version(int version)
{
    const auto selected = roms::ace.select(*m_rom_set, version);
    if (!selected.supported && &selected.set == m_rom_set) {
        LOGW << "Unsupported -version parameter, ignoring...";
    }
    select_roms(selected.set);
}

// Space Ace class constructor
sae::sae()
{
    select_roms(roms::sae.initial);
    m_game_type     = GAME_SAE;
    m_switchA       = 0x66;
    m_switchB       = 0x98;
}

void ace::patch_roms()
{
    if (m_fastboot) {
        m_cpumem[0x121b] = 0x00;
        m_cpumem[0x123a] = 0x00;
    }
}

void sae::patch_roms()
{
    bool passed_test = false;

    // NOW check to make sure the SAE readme file is present and unaltered
    // Dave Hallock requested this check to make sure sites don't remove his
    // readme file
    // and distribute SAE.

    passed_test = verify_required_file("readme.txt", "sae", 0xCA4E20E6);

    // if they failed the test then exit hypseus
    if (!passed_test) {
        LOGI << "The SAE readme.txt file is missing or altered.";
        LOGI << "Please get the original file from www.d-l-p.com, thanks.";
        set_quitflag();
    }

    if (m_fastboot) {
        m_cpumem[0x121b] = 0x00;
        m_cpumem[0x1248] = 0x9d;
        g_bBootLog = false;

        if (get_scoreboard() & 0x02) {
            LOGE << "-fastboot is not compatible with -usbscoreboard";
        }
    }
}

lairalt::lairalt()
{
    select_roms(roms::lairalt.initial);
    m_uses_pr7820   = true;


    // cpu.nmi_period = 0 // dragon's lair has no NMI, and the PR-7820 has
    // no strobes to keep track of.
    // FIXME:  How can we disable the NMI for lairalt()?

    set_bank(0, 0xFF); // set more reasonable defaults for this ROM rev
    set_bank(1, 0xF7);
}

// for lairalt, we support multiple rom revs
void lairalt::set_version(int version)
{
    select_roms(roms::lairalt.select(*m_rom_set, version).set);
    if (version == 4) m_uses_pr7820 = false;
}

// lairalt old revs don't use the LDV1000, so there are no strobe -presets
void lairalt::set_preset(int preset)
{
    LOGI << "lairalt has no presets defined.  The -preset option will "
                 "be ignored.";
}

///////////////////////////////////////////////////////////

// raise IRQ line
void lair::do_irq(unsigned int which_irq)
{
#ifdef __ANDROID__
    if (arcade_guidance_enabled()) {
        unsigned lives0 = 0, lives1 = 0;
        if (m_pScoreboard) {
            m_pScoreboard->pre_get_digit(lives0, IScoreboard::LIVES0);
            m_pScoreboard->pre_get_digit(lives1, IScoreboard::LIVES1);
        }
        if (arcade_watch_mode_enabled()) {
            unsigned credit_tens = 0, credit_ones = 0;
            const bool credits_valid = m_pScoreboard &&
                m_pScoreboard->pre_get_digit(credit_tens, IScoreboard::CREDITS1_0) &&
                m_pScoreboard->pre_get_digit(credit_ones, IScoreboard::CREDITS1_1) &&
                credit_tens <= 9 && credit_ones <= 9;
            arcade_watch_publish_credits(credits_valid ? int(credit_tens * 10 + credit_ones) : -1);
        }
        bool alive = (lives0 > 0 && lives0 <= 9) || (lives1 > 0 && lives1 <= 9);
        if (arcade_watch_mode_enabled())
            arcade_watch_publish_game_started(alive && g_ldp->get_status() == LDP_PLAYING);
        arcade_guidance_cine(m_cpumem, sizeof(m_cpumem), m_shortgamename,
            alive && g_ldp->get_status() == LDP_PLAYING, g_ldp->get_current_frame());
    }
#endif
    // assume that the IRQ is 0 since we only have 1 IRQ
    Z80_ASSERT_IRQ;
}

// Dragon's Lair has no NMI
// We just use the timer as a convenience to keep track of the LD-V1000 status
// strobe
void lair::do_nmi()
{
    if (!m_uses_pr7820) {
        m_status_strobe_timer = cpu::get_total_cycles_executed(0);
    }

    // If the game does not use a video overlay
    if (!m_game_uses_video_overlay) {
        m_pScoreboard->RepaintIfNeeded();
    }

    // else if we are using a video overlay
    else {
        blit();
    }
}

void lair::cpu_mem_write(Uint16 Addr, Uint8 Value)
// Called whenever the Z80 emulator wants to write to memory
{
    static uint8_t g_skill = 0;

    // if we're writing to RAM or hardware
    if (Addr >= 0xA000) {
        // if we're writing to RAM
        if (Addr < 0xB000) {
            switch (Addr) {
            // We do not emulate the sound chip correctly.  Instead we do a
            // cheat which gives us the benefit
            // of less CPU cycles and also better quality sound.
            // A01C gets written to every time a beep is supposed to be played,
            // and A01D gets the memory location where
            // the beep data is, so whenever A01C gets a 1 written to it, we
            // check the value of A01D to see which type
            // of beep we are supposed to play.  If anyone ever re-assembled the
            // Dragon's Lair ROM, this scheme would
            // likely break.
            case 0xA01C:
                if (Value & 1) {
                    int index = m_cpumem[0xA01D] | (m_cpumem[0xA01E] << 8); // pointer to audio data

                    if (m_prefer_samples) {
                        // only the 'accept' sound data has a D5 as the second
                        // byte
                        if (m_cpumem[index + 1] == 0xD5) {
                            sound::play(S_DL_ACCEPT);
                        }
                        // only the 'credit' sound data has a 0x66 as the second
                        // byte
                        else if (m_cpumem[index + 1] == 0x66) {
                            sound::play(S_DL_CREDIT);
                        }
                        // only the 'buzz' sound data has a 0x99 as its third
                        // byte
                        else if (m_cpumem[index + 1] == 0x99) {
                            sound::play(S_DL_BUZZ);
                        }
                        // else unknown sound, play an error
                        else {
                            LOGW << "Unknown dragon's lair sound!";
                        }
                    }
                }
                break;
            } // end switch

            m_cpumem[Addr] = Value; // always store to RAM if we write to it
        }

        // ROM
        else {
            switch (Addr) {
            // real sound chip data is sent here
            case 0xE000:
                if (!m_prefer_samples)
                    sound::write_ctrl_data(m_soundchip_address_latch, Value, m_soundchip_id);
                break;

            // I believe this controlled whether the bus was in input or output
            // mode but it is not important
            // for emulation
            case 0xE008:
                // it seems to be safe to totally ignore this =]
                break;

            // sound chip I/O (also controls dip switches)
            case 0xE010:
                m_soundchip_address_latch = Value;
                switch (Value) {
                case 0x0E:
                    // read dip-switch 1 and put result at 0xC000
                    m_cpumem[0xC000] = m_switchA;
                    break;
                case 0x0F:
                    // read dip-switch 2 and put result at 0xC000
                    m_cpumem[0xC000] = m_switchB;
                    break;
                default:
                    break;
                }
                break;

            // laserdisc control
            case 0xE020:
                if (m_uses_pr7820) {
                    pr7820::write(Value);
                } else {
                    ldv1000::write(Value);
                }
                break;

            // E030-E03F are all LED's on the Dragon's Lair scoreboard
            case 0xE030:
            case 0xE031:
            case 0xE032:
            case 0xE033:
            case 0xE034:
            case 0xE035:
                m_pScoreboard->update_player_score(Addr & 7, Value & 0x0F, 1);
                break;

            case 0xE036: // 10's position of how many credits are deposited
            case 0xE037: // 1's position of how many credits are deposited
                m_pScoreboard->update_credits(Addr & 1, Value & 0x0F);
                break;

            case 0xE038:
            case 0xE039:
            case 0xE03A:
            case 0xE03B:
            case 0xE03C:
            case 0xE03D:
                // if this isn't an annunciator command or if we are using an
                // annunciator
                if ((Value != 0xCC) || (m_bUseAnnunciator)) {
                    m_pScoreboard->update_player_score(Addr & 7, (Value & 0x0F), 0);
                }
                // else do something with the LED's
                else {
                    if (Addr == 0xE03B) {
                        g_skill = 0x1;
                        change_led(false, false, true); // ACE SKILL
		    } else if (Addr == 0xE03D) {
                        g_skill = 0x2;
                        change_led(false, true, false); // CAPTAIN SKILL
		    }
                }
                if (g_bUsbAnnunciator) {
                    switch (g_skill) {
                    case 0x1: // Ace
                        change_led(false, false, true);
                        break;
                    case 0x2: // Captain
                        change_led(false, true, false);
                        break;
                    case 0x3: // Cadet
                        change_led(true, false, false);
                        break;
                    }
                }
                break;

            // lives of player 1
            case 0xE03E:
                if ((Value != 0xCC) || (m_bUseAnnunciator)) {
                    m_pScoreboard->update_player_lives(Value & 0x0F, 0);
                } else {
                    // show cadet skill LED
                    g_skill = 0x3;
                    change_led(true, false, false);
                }
                break;
            // lives of player 2
            case 0xE03F:
                // Clears LEDs
                if (Value == 0xCC) {
                    if (g_bUsbAnnunciator) {
                        change_led(false, false, false);
                    } else
                    // not needed for emulation
                    // change_led(false, false, false);
                    if (m_bUseAnnunciator) {
                        // WDO: For some reason, this causes the annunciator
                        // LEDs
                        // to flash too quickly, so they are just barely
                        // visible.
                        // Therefore, we are executing it just on the first
                        // call,
                        // so the initial state will be all LEDs off when the
                        // game boots.
                        if (!m_leds_cleared) {
                            m_leds_cleared = true;
                            m_pScoreboard->update_player_lives(Value & 0x0F, 1);
                        }
                    }
                } else {
                    m_pScoreboard->update_player_lives(Value & 0x0F, 1);
                }
                break;
            default: {
                if (!g_bBootLog) return;
                LOGW << fmt("Unknown hardware output at %x, value of %x, PC %x",
                        Addr, Value, Z80_GET_PC);
            } break;
            } // end switch

            // update overlay if a repaint is needed
            m_video_overlay_needs_update = m_pScoreboard->is_repaint_needed();

        } // end writing to E000
    }     // end if writing at an address >= A000

    // if we are trying to write below 0xA000, it means we are trying to write
    // to ROM
    else {
        if (!g_bBootLog) return;
        LOGW << fmt("Error, program attempting to write to ROM (%x), PC is %x", Addr, Z80_GET_PC);
    }

    if (!g_bBootLog) { // enhanced fastboot attract mode hacks

        int a_frame = g_ldp->get_current_frame();

        if (m_game_type == GAME_DLE2) {

            if (a_frame == (stoi(LAIR_BOOTFRAME))) {
                if (g_ldp->pre_search(LAIR_SPLASHFRAME, true)) {
                    m_cpumem[0x121b] = 0xF0;
                    m_cpumem[0x123d] = 0xC5;
                    g_ldp->pre_pause();
                    g_bBootLog = true;
                } else set_quitflag();
            }

        } else {

            if (a_frame == (stoi(ACE_BOOTFRAME))) {
                if (g_ldp->pre_search(ACE_SPLASHFRAME, true)) {
                    m_cpumem[0x121b] = 0xF0;
                    m_cpumem[0x1248] = 0x07;
                    g_ldp->pre_pause();
                    g_bBootLog = true;
                } else set_quitflag();
            }
        }
    }
}

// Called whenever the Z80 emulator wants to read from memory
Uint8 lair::cpu_mem_read(Uint16 Addr)
{

    Uint8 result; // I intentionally left this uninitialized for speed

    // RAM/ROM
    if (Addr < 0xC000) {
        result = m_cpumem[Addr];
    }

    // the memory range of 0xC000 to somewhere less than 0xE000 is used by
    // Lair/Ace to read external input
    // such as the joystick, the dip switches, or the laserdisc player
    else {
        switch (Addr) {
        case 0xC008: // joystick/spaceace skill query ...
            result = m_joyskill_val;
            break;
        case 0xC010:
            result = read_C010();
            break;
        case 0xC020:
            result = ldv1000::read();
            break;
        default:
            result = m_cpumem[Addr];
            break;
        } // end switch
    }     // end if addr > 0xC000 ...

    return (result);
}

// this is necessary so that we can use it as a function pointer
SDL_Surface *lair_get_active_overlay()
{
    return g_game->get_active_video_overlay();
}

bool lair::init()
{
#ifdef __ANDROID__
    if (m_lives >= 0)
        arcade_lives::classic(m_switchA, m_switchB, m_game_type == GAME_ACE, m_lives);
#endif
    bool bResult = true;

    cpu::init();

    IScoreboard *pScoreboard =
        ScoreboardCollection::GetInstance(lair_get_active_overlay,
                                          false, // we aren't thayer's quest
                                          m_bUseAnnunciator, get_scoreboard_port());

    if (pScoreboard) {
        // We want software scoreboard, display the image scoreboard
        if (g_game->m_software_scoreboard) {
            ScoreboardCollection::AddType(pScoreboard, ScoreboardFactory::IMAGE);
        }
        else if (m_video_no_overlay) {
            ScoreboardCollection::AddType(pScoreboard, ScoreboardFactory::NONE);
        }
        // if video overlay is enabled, it means we're using an overlay scoreboard
        else if (m_game_uses_video_overlay && g_ldp->is_vldp()) {
            ScoreboardCollection::AddType(pScoreboard, ScoreboardFactory::OVERLAY);
        }

        // if user has also requested a hardware scoreboard, then enable that
        // too
        if (get_scoreboard() & 0x01) {
            ScoreboardCollection::AddType(pScoreboard, ScoreboardFactory::HARDWARE);
        }
	
	// if user has also requested a USB scoreboard, then enable that too
	else if (get_scoreboard() & 0x02) {
	    ScoreboardCollection::AddType(pScoreboard, ScoreboardFactory::USB);
	    if (m_bUseAnnunciator) {
		g_bUsbAnnunciator = true;
		m_bUseAnnunciator = false;
	    }
	}

        m_pScoreboard = pScoreboard;
    } else {
        bResult = false;
    }

    return bResult;
}

// Initialize overlay scoreboard if -useroverlaysb command line switch used.
void lair::init_overlay_scoreboard()
{

    // Now enabled by default in class constructor
    // otherwise we don't get video

    m_game_uses_video_overlay = true;
    //m_overlay_size_is_dynamic = true;

    // note : in the past, m_video_overlay_count was set to 1 because the
    // overlay scoreboard would update only part of the SDL surface
    //  with changes and leave the rest intact.
    // While this was more efficient, it also made the new IScoreboard interface
    // more difficult to design,
    //  so I've decided that the entire scoreboard overlay will be redrawn any
    //  time there is a change.
    // I am hoping that today's faster cpu's will make this choice a win for
    // everyone.

    //m_video_overlay_width  = 320;
    //m_video_overlay_height = 240;
    //m_palette_color_count  = 256;

    // this is used to enable visibility on the overlay scoreboard, which is now
    // enabled by default
    //    set_overlay_scoreboard(true);
}

void lair::palette_calculate()
{
    SDL_Color temp_color;

    // fill color palette with sensible grey defaults
    for (int i = 0; i < 256; i++) {
        temp_color.r = (unsigned char)i;
        temp_color.g = (unsigned char)i;
        temp_color.b = (unsigned char)i;

        palette::set_color(i, temp_color);
    }
}

// frees any images we loaded in, etc
void lair::shutdown()
{
    if (g_bUsbAnnunciator) {
        change_led(false, false, false);
        struct timespec delta = {0, 300000};
        nanosleep(&delta, &delta); // Let serial flush
    }

    // IMPORTANT: the scoreboard must always be shut down even if in VLDP mode,
    //  because it closes the parallel port.
    if (m_pScoreboard) {
        m_pScoreboard->PreDeleteInstance();
    }

    cpu::shutdown();
}

// redraws the scoreboard on the screen
void lair::repaint()
{
    // if there is an overlay (for overlay scoreboard)
    if (m_video_overlay[m_active_video_overlay]) {
        Uint32 cur_w = g_ldp->get_discvideo_width() >> 1;  // width overlay
                                                           // should be
        Uint32 cur_h = g_ldp->get_discvideo_height() >> 1; // height overlay
                                                           // should be
        // if the width or height of the mpeg video has changed since we last
        // were here (ie, opening a new mpeg)
        // then reallocate the video overlay buffer
        if ((cur_w != m_video_overlay_width) || (cur_h != m_video_overlay_height)) {
            if (g_ldp->lock_overlay(1000)) {
                m_video_overlay_width  = cur_w;
                m_video_overlay_height = cur_h;

                LOGD << fmt("%s : Re-allocated overlay surface (%d x %d)...",
                        m_shortgamename, m_video_overlay_width, m_video_overlay_height);

                shutdown_video();

                const bool ready = init_video();
                g_ldp->unlock_overlay(1000);
                if (!ready) {
                    LOGW <<
                        "Fatal Error trying to re-allocate overlay surface!";
                    set_quitflag();
                    return;
                }
            } else {
                LOGW << fmt("%s : Timed out trying to get a lock on the yuv "
                           "overlay", m_shortgamename);
            }
        } // end if dimensions are incorrect
    }

    // we invalidate to force a repaint, because this function should _always_
    // repaint
    m_pScoreboard->Invalidate();
    m_pScoreboard->RepaintIfNeeded();
}

// basically 'preset' is a macro to set a bunch of other options; useful as a
// good shortcut
void lair::set_preset(int preset)
{
    if (preset == 1) {
        LOGD << "LD-V1000 strobes enabled!";
    } else if (preset == 2) {
        LOGW << "WARNING: You've requested that the LD-V1000 strobes be "
                  "disabled, but this option has been removed!"
                  "(instant strobes were incompatible with seek delay, and not "
                  "accurate emulation anyway)";
    }
}

// used to set dip switch values
bool lair::set_bank(unsigned char which_bank, unsigned char value)
{
    bool result = true;

    switch (which_bank) {
    case 0:                                        // bank A
        m_switchA = (unsigned char)(value ^ 0xFF); // in dragon's lair, dip
                                                   // switches are active low
        break;
    case 1:                                        // bank B
        m_switchB = (unsigned char)(value ^ 0xFF); // switches are active low
        break;
    default:
        printline("ERROR: Bank specified is out of range!");
        result = false;
        break;
    }

    return result;
}

bool lair::handle_cmdline_arg(const char *arg)
{
    bool bRes = false;

    if (strcasecmp(arg, "-noscoreboard") == 0) {
        m_video_no_overlay = true;
        bRes               = true;
    }

    return bRes;
}

bool ace::handle_cmdline_arg(const char *arg)
{
    bool bRes = false;

    if (strcasecmp(arg, "-noscoreboard") == 0) {
        m_video_no_overlay = true;
        bRes               = true;
    }

    // annunciator only supported on space ace
    if (strcasecmp(arg, "-use_annunciator") == 0) {
        m_bUseAnnunciator = true;
        bRes              = true;
    }

    return bRes;
}

Uint8 lair::read_C010()
// emulates the C010 memory location
// bit 0 = player 1 button, bit 1 = player 2 button (clear = button is
// depressed)
// bit 2 = coin 1 inserted, bit 3 = coin 2 inserted
// bit 6 = status strobe, bit 7 = command strobe
{
    // Are we using the LD-V1000 ?
    if (!m_uses_pr7820) {
        // Nothing to do for LD-V1000 strobes.
        // (it's now handled in the OnLDV1000LineChange function).

        // Why is the 'instant strobe' option gone?
        // It's because instant strobes will only work with instant seeking, so
        // if the user uses seek delay,
        //  the ROM will cause the seek to 'time out' almost instantly instead
        //  of waiting a decent amount of time.
        // Accurate strobes are better anyway because they are.. well..
        // accurate, and that's one of Daphne's goals.
    } else // pr-7820 handler
    {
        // the PR-7820 doesn't generate strobes, so this function is much
        // simpler.
        // all it does is set bit 7 (READY) low when it's not busy searching
        // (if the game CPU is halted during searches, then this will never be
        //  set high anyway.  Maybe in the future...)

        if (pr7820::read_ready()) {
            m_misc_val |= 0x80;
        } else {
            m_misc_val &= ~0x80;
        }
    }

    return (m_misc_val);
}

void lair::input_enable(Uint8 move, Sint8 mouseID)
{

    switch (move) {
    case SWITCH_UP:
        m_joyskill_val &= (unsigned char)~1; // clear bit 0
        break;
    case SWITCH_DOWN:
        m_joyskill_val &= (unsigned char)~2; // clear bit 1
        break;
    case SWITCH_LEFT:
        m_joyskill_val &= (unsigned char)~4; // clear bit 2
        break;
    case SWITCH_RIGHT:
        m_joyskill_val &= (unsigned char)~8; // clear bit 3
        break;
    case SWITCH_START1:   // PLAYER 1
        m_misc_val &= ~1; // clear bit 0 ...
        break;
    case SWITCH_START2:
        m_misc_val &= ~2; // clear bit 1
        break;
    case SWITCH_BUTTON1:                        // SWORD
        m_joyskill_val &= (unsigned char)~0x10; // clear bit 4
        break;
    case SWITCH_BUTTON2:
        break;
    case SWITCH_BUTTON3:
        if (m_pScoreboard) {
            m_bScoreboardVisibility = !m_bScoreboardVisibility;
            m_pScoreboard->ChangeVisibility(m_bScoreboardVisibility);
            m_video_overlay_needs_update |= m_pScoreboard->is_repaint_needed();
        }
        break;
    case SWITCH_COIN1:
        m_misc_val &= (unsigned char)~0x04;
        break;
    case SWITCH_COIN2:
        m_misc_val &= (unsigned char)~0x08;
        break;
    case SWITCH_SKILL1:                         // cadet
        m_joyskill_val &= (unsigned char)~0x20; // clear bit 5
        break;
    case SWITCH_SKILL2:                         // captain
        m_joyskill_val &= (unsigned char)~0x40; // clear bit 6
        break;
    case SWITCH_SKILL3:                         // space ace
        m_joyskill_val &= (unsigned char)~0x80; // clear bit 7
        break;
    case SWITCH_SERVICE:
        if (m_game_type == GAME_LAIR) {
            m_switchA ^= 0x80; // toggle diagnostics switch (to start/stop
                               // diagnostics)
        } else if (m_game_type == GAME_ACE) {
            m_switchB ^= 0x80; // toggle diagnostics switch (to start/stop
                               // diagnostics)
        }
        break;
    case SWITCH_TILT:
        game::switch_scoreboard_display();
        break;
    default:
        // unused key, take no action

        LOGD << "Error, bug in Dragon's Lair's input enable";
        break;
    }
}

void lair::input_disable(Uint8 move, Sint8 mouseID)
{

    switch (move) {
    case SWITCH_UP:
        m_joyskill_val |= 1; // set bit 0
        break;
    case SWITCH_DOWN:
        m_joyskill_val |= 2; // set bit 1
        break;
    case SWITCH_LEFT:
        m_joyskill_val |= 4; // set bit 2
        break;
    case SWITCH_RIGHT:
        m_joyskill_val |= 8; // set bit 3
        break;
    case SWITCH_START1:
        m_misc_val |= 1; // PLAYER 1
        break;
    case SWITCH_START2:
        m_misc_val |= 2; // set bit 1
        break;
    case SWITCH_BUTTON1:        // SWORD
        m_joyskill_val |= 0x10; // set bit 4
        break;
    case SWITCH_BUTTON2:
    case SWITCH_BUTTON3:
        break;
    case SWITCH_COIN1:
        m_misc_val |= 0x04;
        break;
    case SWITCH_COIN2:
        m_misc_val |= 0x08;
        break;
    case SWITCH_SKILL1:                        // cadet
        m_joyskill_val |= (unsigned char)0x20; // set bit 5
        break;
    case SWITCH_SKILL2:                        // captain
        m_joyskill_val |= (unsigned char)0x40; // set bit 6
        break;
    case SWITCH_SKILL3:                        // space ace
        m_joyskill_val |= (unsigned char)0x80; // set bit 7
        break;
    case SWITCH_TILT:
        break;
    default:
        // unused key, take no action

        LOGD << "Error, bug in Dragon's Lair's move disable";
        break;
    }
}

void lair::OnVblank()
{
    // in order to make OnLDV1000LineChange work
    ldv1000::report_vsync();
}

void lair::OnLDV1000LineChange(bool bIsStatus, bool bIsEnabled)
{
    m_misc_val &= 0x3F; // clear all strobes to initialize

    // if the status strobe has changed
    if (bIsStatus) {
        if (bIsEnabled) {
            m_misc_val |= 0x40; // set status strobe
        }
        // else no strobes are active
    }
    // else the command strobe has changed
    else {
        if (bIsEnabled) {
            m_misc_val |= 0x80; // set command strobe
        }
    }
}

bool g_game_sae()
{
        if (g_game->get_game_type() == GAME_SAE)
            return true;
        else
            return false;
}

bool g_game_annun() { return g_bUsbAnnunciator; }

bool g_game_fastboot() { return g_game->get_fastboot(); }
