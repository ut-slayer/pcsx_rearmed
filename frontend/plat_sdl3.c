/*
 * SDL3 platform code for the standalone frontend.
 *
 * Based on plat_sdl.c, (C) Gražvydas "notaz" Ignotas, 2011-2013
 *
 * This work is licensed under the terms of any of these licenses
 * (at your option):
 *  - GNU GPL, version 2 or later.
 *  - GNU LGPL, version 2.1 or later.
 * See the COPYING file in the top-level directory.
 *
 * Video: the emulator and the menu draw RGB565 into plain memory buffers,
 * which are uploaded to an SDL_Texture and scaled by SDL_Renderer (GPU).
 * Input: keyboard and SDL_Gamepad (libpicofe/in_sdl3.c), with hotplug.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>

#include "libpicofe/input.h"
#include "libpicofe/in_sdl3.h"
#include "libpicofe/menu.h"
#include "libpicofe/plat_sdl3.h"
#include "libpicofe/plat.h"
#include "plugin_lib.h"
#include "plugin.h"
#include "menu.h"
#include "main.h"
#include "plat.h"
#include "revision.h"

#ifndef MENU_DEFAULT_FULLSCREEN
#define MENU_DEFAULT_FULLSCREEN 1
#endif

#define GP(b) IN_SDL3_GP_BUTTON(SDL_GAMEPAD_BUTTON_##b)

static const struct in_default_bind in_sdl_defbinds[] = {
  /* keyboard, same keys as the SDL 1.2 frontend */
  { SDL_SCANCODE_UP,     IN_BINDTYPE_PLAYER12, DKEY_UP },
  { SDL_SCANCODE_DOWN,   IN_BINDTYPE_PLAYER12, DKEY_DOWN },
  { SDL_SCANCODE_LEFT,   IN_BINDTYPE_PLAYER12, DKEY_LEFT },
  { SDL_SCANCODE_RIGHT,  IN_BINDTYPE_PLAYER12, DKEY_RIGHT },
  { SDL_SCANCODE_D,      IN_BINDTYPE_PLAYER12, DKEY_TRIANGLE },
  { SDL_SCANCODE_Z,      IN_BINDTYPE_PLAYER12, DKEY_CROSS },
  { SDL_SCANCODE_X,      IN_BINDTYPE_PLAYER12, DKEY_CIRCLE },
  { SDL_SCANCODE_S,      IN_BINDTYPE_PLAYER12, DKEY_SQUARE },
  { SDL_SCANCODE_V,      IN_BINDTYPE_PLAYER12, DKEY_START },
  { SDL_SCANCODE_C,      IN_BINDTYPE_PLAYER12, DKEY_SELECT },
  { SDL_SCANCODE_W,      IN_BINDTYPE_PLAYER12, DKEY_L1 },
  { SDL_SCANCODE_R,      IN_BINDTYPE_PLAYER12, DKEY_R1 },
  { SDL_SCANCODE_E,      IN_BINDTYPE_PLAYER12, DKEY_L2 },
  { SDL_SCANCODE_T,      IN_BINDTYPE_PLAYER12, DKEY_R2 },
  { SDL_SCANCODE_ESCAPE, IN_BINDTYPE_EMU, SACTION_ENTER_MENU },
  { SDL_SCANCODE_F1,     IN_BINDTYPE_EMU, SACTION_SAVE_STATE },
  { SDL_SCANCODE_F2,     IN_BINDTYPE_EMU, SACTION_LOAD_STATE },
  { SDL_SCANCODE_F3,     IN_BINDTYPE_EMU, SACTION_PREV_SSLOT },
  { SDL_SCANCODE_F4,     IN_BINDTYPE_EMU, SACTION_NEXT_SSLOT },
  { SDL_SCANCODE_F5,     IN_BINDTYPE_EMU, SACTION_TOGGLE_FSKIP },
  { SDL_SCANCODE_F6,     IN_BINDTYPE_EMU, SACTION_SCREENSHOT },
  { SDL_SCANCODE_F7,     IN_BINDTYPE_EMU, SACTION_TOGGLE_FPS },
  { SDL_SCANCODE_F8,     IN_BINDTYPE_EMU, SACTION_SWITCH_DISPMODE },
  { SDL_SCANCODE_F11,    IN_BINDTYPE_EMU, SACTION_TOGGLE_FULLSCREEN },
  { SDL_SCANCODE_BACKSPACE, IN_BINDTYPE_EMU, SACTION_FAST_FORWARD },

  /* gamepads, SDL standard layout (positional face buttons) */
  { GP(DPAD_UP),        IN_BINDTYPE_PLAYER12, DKEY_UP },
  { GP(DPAD_DOWN),      IN_BINDTYPE_PLAYER12, DKEY_DOWN },
  { GP(DPAD_LEFT),      IN_BINDTYPE_PLAYER12, DKEY_LEFT },
  { GP(DPAD_RIGHT),     IN_BINDTYPE_PLAYER12, DKEY_RIGHT },
  /* the left stick doubles as the d-pad, so pads without one (or users
   * who prefer the stick) can play digital-only games out of the box */
  { IN_SDL3_GP_LS_UP,    IN_BINDTYPE_PLAYER12, DKEY_UP },
  { IN_SDL3_GP_LS_DOWN,  IN_BINDTYPE_PLAYER12, DKEY_DOWN },
  { IN_SDL3_GP_LS_LEFT,  IN_BINDTYPE_PLAYER12, DKEY_LEFT },
  { IN_SDL3_GP_LS_RIGHT, IN_BINDTYPE_PLAYER12, DKEY_RIGHT },
  { GP(SOUTH),         IN_BINDTYPE_PLAYER12, DKEY_CROSS },
  { GP(EAST),           IN_BINDTYPE_PLAYER12, DKEY_CIRCLE },
  { GP(WEST),           IN_BINDTYPE_PLAYER12, DKEY_SQUARE },
  { GP(NORTH),          IN_BINDTYPE_PLAYER12, DKEY_TRIANGLE },
  { GP(LEFT_SHOULDER),  IN_BINDTYPE_PLAYER12, DKEY_L1 },
  { GP(RIGHT_SHOULDER), IN_BINDTYPE_PLAYER12, DKEY_R1 },
  { IN_SDL3_GP_LTRIGGER, IN_BINDTYPE_PLAYER12, DKEY_L2 },
  { IN_SDL3_GP_RTRIGGER, IN_BINDTYPE_PLAYER12, DKEY_R2 },
  { GP(LEFT_STICK),     IN_BINDTYPE_PLAYER12, DKEY_L3 },
  { GP(RIGHT_STICK),    IN_BINDTYPE_PLAYER12, DKEY_R3 },
  { GP(START),          IN_BINDTYPE_PLAYER12, DKEY_START },
  { GP(BACK),           IN_BINDTYPE_PLAYER12, DKEY_SELECT },
  { GP(GUIDE),          IN_BINDTYPE_EMU, SACTION_ENTER_MENU },
  { IN_SDL3_GP_BACK_START, IN_BINDTYPE_EMU, SACTION_ENTER_MENU },
  { 0, 0, 0 }
};

static const struct menu_keymap in_sdl_key_map[] =
{
  { SDL_SCANCODE_UP,           PBTN_UP },
  { SDL_SCANCODE_DOWN,         PBTN_DOWN },
  { SDL_SCANCODE_LEFT,         PBTN_LEFT },
  { SDL_SCANCODE_RIGHT,        PBTN_RIGHT },
  { SDL_SCANCODE_RETURN,       PBTN_MOK },
  { SDL_SCANCODE_ESCAPE,       PBTN_MBACK },
  { SDL_SCANCODE_SEMICOLON,    PBTN_MA2 },
  { SDL_SCANCODE_APOSTROPHE,   PBTN_MA3 },
  { SDL_SCANCODE_LEFTBRACKET,  PBTN_L },
  { SDL_SCANCODE_RIGHTBRACKET, PBTN_R },
};

static const struct menu_keymap in_sdl_joy_map[] =
{
  { GP(DPAD_UP),        PBTN_UP },
  { GP(DPAD_DOWN),      PBTN_DOWN },
  { GP(DPAD_LEFT),      PBTN_LEFT },
  { GP(DPAD_RIGHT),     PBTN_RIGHT },
  { GP(SOUTH),          PBTN_MOK },
  { GP(EAST),           PBTN_MBACK },
  { GP(WEST),           PBTN_MA2 },
  { GP(NORTH),          PBTN_MA3 },
  { GP(LEFT_SHOULDER),  PBTN_L },
  { GP(RIGHT_SHOULDER), PBTN_R },
  { GP(GUIDE),          PBTN_MENU },
  { IN_SDL3_GP_BACK_START, PBTN_MENU },
};

static const struct in_pdata in_sdl_platform_data = {
  .defbinds  = in_sdl_defbinds,
  .key_map   = in_sdl_key_map,
  .kmap_size = sizeof(in_sdl_key_map) / sizeof(in_sdl_key_map[0]),
  .joy_map   = in_sdl_joy_map,
  .jmap_size = sizeof(in_sdl_joy_map) / sizeof(in_sdl_joy_map[0]),
};

static int psx_w = 256, psx_h = 240;
static unsigned short *game_fb, *menu_fb;
static size_t game_fb_size;
static int in_menu;

/* rumble: PSX motor state per port, re-sent periodically because SDL
 * rumble always has a duration; it stops by itself if we stop flipping */
#define RUMBLE_MS         1000
#define RUMBLE_RESEND_MS  500
static struct {
  int low, high;
  Uint64 sent;
} vib[2];

// -novid mode
static void novid_clear(void)
{
}

static void novid_blit(int doffs, const void *src, int w, int h,
  int sstride, int bgr24)
{
}

static void novid_hud_print(int x, int y, const char *str, int bpp)
{
}

static void plugin_update(void)
{
  int w, h;

  // used by some plugins...
  plat_sdl3_get_output_size(&w, &h);
  pl_rearmed_cbs.screen_w = w;
  pl_rearmed_cbs.screen_h = h;
  pl_rearmed_cbs.gles_display = NULL;
  pl_rearmed_cbs.gles_surface = NULL;
  plugin_call_rearmed_cbs();
}

static void quit_cb(void)
{
  emu_core_ask_exit();
}

static void get_layer_pos(int *x, int *y, int *w, int *h)
{
  // always fill entire SDL window
  *x = *y = 0;
  *w = pl_rearmed_cbs.screen_w;
  *h = pl_rearmed_cbs.screen_h;
}

/* apply options that may have been changed in the menu or by hotkeys */
static void apply_settings(void)
{
  plat_sdl3_set_fullscreen(plat_target.vout_fullscreen);
  plat_sdl3_set_vsync(g_opts & OPT_VSYNC);
  plat_sdl3_set_filter(plat_target.hwfilter == 0);
}

/* where a w x h image goes on the output, according to the scaler option */
static void calc_layer(int w, int h, SDL_Rect *r)
{
  int ow, oh;

  plat_sdl3_get_output_size(&ow, &oh);
  if (g_scaler != SCALE_CUSTOM)
    pl_update_layer_size(w, h, ow, oh);
  r->w = g_layer_w;
  r->h = g_layer_h;
  r->x = (ow - g_layer_w) / 2;
  r->y = (oh - g_layer_h) / 2;

  if (pl_rearmed_cbs.screen_w != (unsigned int)ow ||
      pl_rearmed_cbs.screen_h != (unsigned int)oh)
    plugin_update();
}

static void set_analog_menu_mode(int on)
{
  int d;

  for (d = 0; d < IN_MAX_DEVS; d++)
    in_set_config_int(d, IN_CFG_ANALOG_MAP_ULDR, on);
}

/* use the first gamepad for the analog sticks unless configured otherwise */
static void pick_analog_devs(void)
{
  int i, dev = in_sdl3_gamepad_dev_id(0);

  if (dev < 0)
    return;
  for (i = 0; i < 2; i++)
    if (in_adev[i] < 0 || in_get_dev_name(in_adev[i], 1, 0) == NULL)
      in_adev[i] = dev;
}

static void check_hotplug(void)
{
  if (!in_sdl3_hotplug_pending())
    return;
  // safe here: no in_update*() is running
  in_probe();
  pick_analog_devs();
  set_analog_menu_mode(in_menu);
  memset(vib, 0, sizeof(vib));
}

static void rumble_send(int pad, int low, int high)
{
  // PSX: motor 0 (small, high freq.) is on/off, motor 1 (large) 0-255
  Uint16 lo_freq = high > 0 ? (high & 0xff) * 257 : 0;
  Uint16 hi_freq = low ? 0xffff : 0;

  in_sdl3_rumble(pad, lo_freq, hi_freq,
    (lo_freq || hi_freq) ? RUMBLE_MS : 0);
  vib[pad].sent = SDL_GetTicks();
}

static void rumble_refresh(void)
{
  Uint64 now = SDL_GetTicks();
  int i;

  if (!in_enable_vibration)
    return;
  for (i = 0; i < 2; i++)
    if ((vib[i].low || vib[i].high) && now - vib[i].sent >= RUMBLE_RESEND_MS)
      rumble_send(i, vib[i].low, vib[i].high);
}

static void rumble_stop_all(void)
{
  int i;
  for (i = 0; i < 2; i++)
    in_sdl3_rumble(i, 0, 0, 0);
}

void plat_trigger_vibrate(int pad, int low, int high)
{
  if (g_novideo || (unsigned int)pad >= 2)
    return;
  vib[pad].low = low;
  vib[pad].high = high;
  if (in_enable_vibration)
    rumble_send(pad, low, high);
}

void plat_init(void)
{
  int ret;

  // names the window class and the audio stream (e.g. in PipeWire),
  // which would otherwise show up as "SDL Application"
  SDL_SetAppMetadata("PCSX-ReARMed", REV, "pcsx_rearmed");

  if (g_novideo) {
    g_menuscreen_w = 640;
    g_menuscreen_h = 480;
    g_menuscreen_pp = g_menuscreen_w;
    pl_plat_clear = novid_clear;
    pl_plat_blit = novid_blit;
    pl_plat_hud_print = novid_hud_print;
    in_probe();
    pl_rearmed_cbs.only_16bpp = 1;
    return;
  }

  plat_sdl3_quit_cb = quit_cb;
  plat_target.vout_fullscreen = MENU_DEFAULT_FULLSCREEN;
  ret = plat_sdl3_init("PCSX-ReARMed " REV, plat_target.vout_fullscreen);
  if (ret != 0)
    exit(1);

  {
    int v = SDL_GetVersion();
    printf("SDL %d.%d.%d\n", SDL_VERSIONNUM_MAJOR(v),
      SDL_VERSIONNUM_MINOR(v), SDL_VERSIONNUM_MICRO(v));
  }

  // enough for double res. rendering, grown in plat_gvideo_set_mode()
  game_fb_size = 1024 * 512 * 2;
  game_fb = calloc(1, game_fb_size);
  menu_fb = calloc(g_menuscreen_w * g_menuscreen_h, 2);
  if (game_fb == NULL || menu_fb == NULL) {
    fprintf(stderr, "OOM\n");
    exit(1);
  }

  in_menu = 1;
  in_sdl_init(&in_sdl_platform_data, plat_sdl3_event_handler);
  in_probe();
  pick_analog_devs();
  in_enable_vibration = 1; // default, config may override

  pl_rearmed_cbs.only_16bpp = 1;
  pl_rearmed_cbs.pl_get_layer_pos = get_layer_pos;

  plugin_update();
}

void plat_finish(void)
{
  if (!g_novideo) {
    rumble_stop_all();
    plat_sdl3_finish();
    SDL_Quit();
  }
  free(game_fb);
  game_fb = NULL;
  free(menu_fb);
  menu_fb = NULL;
}

void plat_gvideo_open(int is_pal)
{
}

void *plat_gvideo_set_mode(int *w, int *h, int *bpp)
{
  size_t size;

  psx_w = *w;
  psx_h = *h;

  if (g_novideo)
    return NULL;

  size = (size_t)psx_w * psx_h * 2;
  if (size > game_fb_size) {
    void *tmp = realloc(game_fb, size);
    if (tmp == NULL) {
      fprintf(stderr, "OOM for %dx%d\n", psx_w, psx_h);
      return NULL;
    }
    game_fb = tmp;
    game_fb_size = size;
  }
  memset(game_fb, 0, size);
  return game_fb;
}

void *plat_gvideo_flip(void)
{
  SDL_Rect r;

  if (g_novideo)
    return NULL;

  apply_settings();
  calc_layer(psx_w, psx_h, &r);
  plat_sdl3_present(game_fb, psx_w, psx_h, psx_w * 2, &r);

  check_hotplug();
  rumble_refresh();
  return game_fb;
}

void plat_gvideo_close(void)
{
}

void plat_video_menu_enter(int is_rom_loaded)
{
  in_menu = 1;

  if (g_novideo)
    return;

  // pl_vout_buf (game_fb) is left alone and serves as menu background
  rumble_stop_all();
  set_analog_menu_mode(1);
}

void plat_video_menu_begin(void)
{
  if (g_novideo)
    return;

  apply_settings();
  g_menuscreen_ptr = menu_fb;
}

void plat_video_menu_end(void)
{
  SDL_Rect r;

  if (g_novideo)
    return;

  calc_layer(g_menuscreen_w, g_menuscreen_h, &r);
  plat_sdl3_present(menu_fb, g_menuscreen_w, g_menuscreen_h,
    g_menuscreen_pp * 2, &r);
  g_menuscreen_ptr = NULL;

  check_hotplug();
}

void plat_video_menu_leave(void)
{
  int i;

  in_menu = 0;

  if (g_novideo)
    return;

  apply_settings();
  set_analog_menu_mode(0);

  // resume rumble the game had going
  for (i = 0; i < 2 && in_enable_vibration; i++)
    if (vib[i].low || vib[i].high)
      rumble_send(i, vib[i].low, vib[i].high);
}

void *plat_prepare_screenshot(int *w, int *h, int *bpp)
{
  if (g_novideo || game_fb == NULL)
    return NULL;

  *w = psx_w;
  *h = psx_h;
  *bpp = 16;
  return game_fb;
}

void plat_minimize(void)
{
  if (plat_sdl3_window != NULL)
    SDL_MinimizeWindow(plat_sdl3_window);
}

// vim:shiftwidth=2:expandtab
