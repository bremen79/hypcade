/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
/* Android video adaptation of Hypseus Singe; original video code copyright
 * (C) 2001 Matt Ownby, 2026 DirtBagXon. Original notices remain in video.cpp. */
// SPDX-License-Identifier: GPL-3.0-or-later
#include "video_android.h"
#include "../../android/app/jni/android_crt.h"
#include "../../android/app/jni/android_ldp1450_text.h"
#include "../../android/app/jni/arcade_guidance.h"
#include <plog/Log.h>
#include <vector>
#include <cstring>
#include <cstdio>

namespace video {
namespace {
enum class ScoreLayout { Native, Left, Right, Center };
ScoreLayout score_layout = ScoreLayout::Native;
bool skill_right = false, skill_enabled = false;
bool mobile = false;
SDL_Texture *g_ldp1450_font = nullptr;
const char *move_button = nullptr;
unsigned previous_controls = 0;
Ldp1450Text g_ldp1450_lines[27];
bool rom_text_active = false;
std::recursive_mutex yuv_mutex;
std::vector<SDL_Texture *> retired_textures;
SDL_Texture *crt_texture = nullptr;
int crt_width = 0, crt_height = 0, failed_width = 0, failed_height = 0;
static bool g_show_fps = false;
static Uint64 g_fps_start = 0;
static unsigned g_fps_frames = 0;
static char g_fps_label[64] = "FPS: --";

}

void set_android_mobile_display(bool enabled) { mobile = enabled; }

void set_show_fps(bool enabled)
{
    g_show_fps = enabled;
    g_fps_start = 0;
    g_fps_frames = 0;
}

namespace android_video {

bool set_scoreboard_layout(const char *layout)
{
    if (!strcmp(layout, "left")) score_layout = ScoreLayout::Left;
    else if (!strcmp(layout, "right")) score_layout = ScoreLayout::Right;
    else if (!strcmp(layout, "center")) score_layout = ScoreLayout::Center;
    else return false;
    return true;
}

bool horizontal_scoreboard() { return score_layout == ScoreLayout::Center; }

SDL_Point scoreboard_size()
{
    return horizontal_scoreboard() ? SDL_Point{320, 32} : SDL_Point{340, 480};
}

bool upload_scoreboard(SDL_Renderer *renderer, SDL_Surface *surface, SDL_Texture *&texture)
{
    // Both upstream painters use the same canvas and retain one texture.
    const bool updated = texture
        ? SDL_UpdateTexture(texture, nullptr, surface->pixels, surface->pitch)
        : (texture = SDL_CreateTextureFromSurface(renderer, surface)) != nullptr;
    if (!updated) {
        LOGE << "Could not update scoreboard: " << SDL_GetError();
    }
    return updated;
}

void place_scoreboard(SDL_Rect &rect, int output_width)
{
    if (score_layout == ScoreLayout::Native) return;
    rect.x = rect.y = 0;
    if (score_layout == ScoreLayout::Right) rect.x = output_width - rect.w;
    else if (horizontal_scoreboard()) {
        const SDL_Point size = scoreboard_size();
        rect = {0, 0, output_width, output_width * size.y / size.x};
    }
}

bool set_skill_layout(const char *layout)
{
    if (strcmp(layout, "left") && strcmp(layout, "right")) return false;
    skill_enabled = true;
    skill_right = !strcmp(layout, "right");
    return true;
}

bool show_skill() { return skill_enabled; }

void place_annunciator(SDL_Rect &rect, int output_width, int output_height)
{
    rect.x = skill_right ? output_width - rect.w : 0;
    rect.y = output_height - rect.h;
}

void place_annunciator(SDL_Rect &rect, SDL_Renderer *renderer)
{
    int width, height;
    if (SDL_GetRenderOutputSize(renderer, &width, &height))
        place_annunciator(rect, width, height);
}

void draw_hud(SDL_Renderer *renderer, int height, double maximum)
{
    if (!g_show_fps) return;
    const Uint64 now = SDL_GetTicks();
    if (!g_fps_start || now - g_fps_start > 2000) {
        g_fps_start = now;
        g_fps_frames = 0;
    }
    if (now - g_fps_start >= 1000) {
        const double fps = g_fps_frames * 1000.0 / (now - g_fps_start);
        if (maximum > 0.0)
            snprintf(g_fps_label, sizeof(g_fps_label), "FPS: %.1f (max %.1f)", fps, maximum);
        else
            snprintf(g_fps_label, sizeof(g_fps_label), "FPS: %.1f", fps);
        g_fps_frames = 0;
        g_fps_start = now;
    }
    ++g_fps_frames;
    float sx, sy;
    Uint8 r, g, b, a;
    SDL_GetRenderScale(renderer, &sx, &sy);
    SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);
    const float scale = height >= 1080 ? 3.0f : height >= 600 ? 2.0f : 1.0f;
    SDL_SetRenderScale(renderer, sx * scale, sy * scale);
    const float y = height / scale - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDebugText(renderer, 5, y + 1, g_fps_label);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, 4, y, g_fps_label);
    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    SDL_SetRenderScale(renderer, sx, sy);
}

static void draw_recorded_move(SDL_Renderer *renderer, const SDL_FRect &picture)
{
    if (!move_button || !g_ldp1450_font) return;
    const unsigned controls = arcade_visual_controls();
    if (!controls) return;
    static char text[64] = {};
    if (controls != previous_controls) {
        const char *names[] = {"UP", "DOWN", "LEFT", "RIGHT", move_button};
        text[0] = 0;
        for (unsigned i = 0; i < 5; ++i) if (controls & (1u << i)) {
            if (text[0]) strcat(text, " + ");
            strcat(text, names[i]);
        }
        previous_controls = controls;
    }
    static Ldp1450Text line;
    line.set(text, 86, 200);
    draw_singleline_LDP1450(renderer, g_ldp1450_font, line, {0,0,320,240}, picture, true);
}


std::recursive_mutex &mutex() { return yuv_mutex; }
void retire_texture(SDL_Texture *texture) { retired_textures.push_back(texture); }
void release_retired_textures() {
    for (auto *texture : retired_textures) SDL_DestroyTexture(texture);
    retired_textures.clear();
}
void release_renderer(SDL_Renderer *renderer) {
    SDL_DestroyTexture(g_ldp1450_font); g_ldp1450_font = nullptr;
    move_button = nullptr;
    for (auto &line : g_ldp1450_lines) line.dirty = true;
    SDL_DestroyTexture(crt_texture); crt_texture = nullptr;
    crt_width = crt_height = failed_width = failed_height = 0;
    android_crt_reset(renderer);
}

bool mobile_display() { return mobile; }
void drawable_size(SDL_Window *window, SDL_Rect &size) {
    if (mobile) SDL_GetWindowSizeInPixels(window, &size.w, &size.h);
}
bool resized(SDL_Window *window, bool fullscreen, SDL_Rect &size) {
    int w = 0, h = 0;
    if (!mobile || !window || !fullscreen ||
            !SDL_GetWindowSizeInPixels(window, &w, &h) || w <= 0 || h <= 0 ||
            (size.w == w && size.h == h)) return false;
    size = {0,0,w,h};
    LOGI << "Android mobile drawable resized: " << w << "x" << h;
    return true;
}
bool direct_render(SDL_Renderer *renderer, const SDL_Rect &output,
                   const SDL_Rect &picture, bool rotated) {
    const bool direct = !rotated && picture.x >= 0 && picture.y >= 0 &&
        picture.x+picture.w <= output.w && picture.y+picture.h <= output.h;
    static int previous = -1;
    if (previous != static_cast<int>(direct)) {
        LOGI << "Android rendering: " << (direct ? "direct" : "intermediate texture")
             << " (" << SDL_GetRendererName(renderer) << ", " << output.w << "x" << output.h << ")";
        previous = static_cast<int>(direct);
    }
    return direct;
}
SDL_Texture *game_target(SDL_Renderer *renderer, const SDL_Rect &output,
                         bool crt, bool linear) {
    if (!crt) failed_width = failed_height = 0;
    if (crt && android_crt_available(renderer) &&
            (failed_width != output.w || failed_height != output.h)) {
        if (!crt_texture || crt_width != output.w || crt_height != output.h) {
            SDL_Texture *next = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                SDL_TEXTUREACCESS_TARGET, output.w, output.h);
            if (next) {
                SDL_SetTextureBlendMode(next, SDL_BLENDMODE_NONE);
                SDL_SetTextureScaleMode(next, linear ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
                SDL_DestroyTexture(crt_texture); crt_texture = next;
                crt_width = output.w; crt_height = output.h;
            } else {
                LOGW << "CRT texture creation failed: " << SDL_GetError();
                failed_width = output.w; failed_height = output.h;
                SDL_DestroyTexture(crt_texture); crt_texture = nullptr;
            }
        }
        return crt_texture;
    }
    if (crt_texture) { SDL_DestroyTexture(crt_texture); crt_texture = nullptr; }
    return nullptr;
}
void present_game(SDL_Renderer *renderer, SDL_Texture *target) {
    if (!target) return;
    SDL_SetRenderTarget(renderer, nullptr);
    SDL_SetRenderClipRect(renderer, nullptr);
    SDL_RenderClear(renderer);
    if (!android_crt_present(renderer, target))
        SDL_RenderTexture(renderer, target, nullptr, nullptr);
}

bool init_text(SDL_Renderer *renderer, SDL_Surface *font, bool linear,
               const char *game, bool has_native_text) {
    // Native ROM text needs the font independently of calculated guidance.
    // Ace91 has native score text and calculated moves; older DL2 ROMs
    // share this font for labels decoded directly from their live move records.
    previous_controls = 0;
    move_button = nullptr;
    if (arcade_has_move_overlay(game)) {
        const bool dragons_lair = !std::strncmp(game, "lair", 4) || !std::strncmp(game, "dle", 3);
        move_button = dragons_lair ? "SWORD" : "BUTTON";
    }
    if (!has_native_text && !(arcade_visual_moves_enabled() && move_button)) return true;
    g_ldp1450_font = SDL_CreateTextureFromSurface(renderer, font);
    if (!g_ldp1450_font) {
        LOGE << "Cannot create LDP1450 font: " << SDL_GetError();
        return false;
    }
    SDL_SetTextureBlendMode(g_ldp1450_font, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(g_ldp1450_font, linear ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
    return true;
}
void queue_text(unsigned slot, const char *text, int x, int y) {
    if (slot >= sizeof(g_ldp1450_lines)/sizeof(*g_ldp1450_lines)) return;
    rom_text_active = true;
    g_ldp1450_lines[slot].set(text, x, y);
}
bool has_rom_text() { return rom_text_active; }
void draw_game_text(SDL_Renderer *renderer, const SDL_FRect &canvas,
                    const SDL_FRect &picture) {
    for (auto &line : g_ldp1450_lines)
        draw_singleline_LDP1450(renderer, g_ldp1450_font, line, canvas, picture);
    draw_recorded_move(renderer, picture);
}
} } // namespace video::android_video
