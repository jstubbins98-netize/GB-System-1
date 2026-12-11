/*
 * GB System 1 - a System 1-style desktop for the original Game Boy (DMG).
 *
 * D-pad   move the pointer (hold B to move faster)
 * A       click / hold to drag (double-click opens)
 * Start   open the menu bar (D-pad to navigate, A to choose, B to cancel)
 * Select  bring the backmost window to the front
 */
#include <gb/gb.h>
#include <gb/hardware.h>
#include "assets.h"
#include "gfx.h"
#include "menu.h"
#include "dialog.h"
#include "finder.h"
#include "sound.h"

#define BOOT_ICON_TILE DYN_BASE

static uint8_t cx, cy;
static int8_t open_menu;
static uint8_t menu_sel;

static void wait_frames(uint8_t n, uint8_t skippable) {
    while (n--) {
        wait_vbl_done();
        if (skippable && (joypad() & (J_A | J_START))) break;
    }
}

static void boot_screen(void) {
    uint8_t i;
    move_sprite(0, 0, 0);
    set_bkg_data(BOOT_ICON_TILE, BOOT_TILES, boot_tiles);

    /* Grey screen with the smiling handheld */
    clip_set(0, 0, SCR_W, SCR_H);
    fill(0, 0, SCR_W, SCR_H, T_PAT0, OWN_DESK);
    for (i = 0; i < 16u; i++) put(8 + (i & 3u), 7 + (i >> 2), BOOT_ICON_TILE + i, OWN_DESK);
    present();
    sound_chime();
    wait_frames(110, 0);

    /* Welcome box */
    clip_set(0, 0, SCR_W, SCR_H);
    fill(0, 0, SCR_W, SCR_H, T_PAT0, OWN_DESK);
    dialog_show(0, 0, "Welcome to GB System 1.", 0, 0);
    dialog_draw();
    present();
    wait_frames(140, 1);
    dialog_close();
}

static void menu_open(uint8_t m) {
    open_menu = (int8_t)m;
    menu_sel = 0;
    menubar_render(open_menu);
    dropdown_open(m, menu_sel);
    finder_dirty = 1;
}

static void menu_close(void) {
    open_menu = -1;
    menubar_render(-1);
    finder_dirty = 1;
}

static void handle_menu(uint8_t pressed) {
    uint8_t m = (uint8_t)open_menu;
    uint8_t n = menu_count(m);
    if (pressed & J_LEFT) {
        menu_open(m ? m - 1u : NMENUS - 1u);
    } else if (pressed & J_RIGHT) {
        menu_open(m + 1u < NMENUS ? m + 1u : 0);
    } else if (pressed & (J_UP | J_DOWN)) {
        if (pressed & J_UP) menu_sel = menu_sel ? menu_sel - 1u : n - 1u;
        else menu_sel = menu_sel + 1u < n ? menu_sel + 1u : 0;
        dropdown_open(m, menu_sel);
        finder_dirty = 1;
    } else if (pressed & J_A) {
        uint8_t i = menu_sel;
        menu_close();
        menu_action(m, i);
    } else if (pressed & (J_B | J_START)) {
        menu_close();
    }
}

static void move_pointer(uint8_t keys, uint8_t *hold) {
    uint8_t speed;
    if (!(keys & (J_LEFT | J_RIGHT | J_UP | J_DOWN))) {
        *hold = 0;
        return;
    }
    if (*hold < 255u) (*hold)++;
    speed = (keys & J_B) ? 3u : (*hold > 24u ? 2u : 1u);
    if (keys & J_LEFT) cx = cx > speed ? cx - speed : 0;
    if (keys & J_RIGHT) cx = cx + speed < 159u ? cx + speed : 159u;
    if (keys & J_UP) cy = cy > speed ? cy - speed : 0;
    if (keys & J_DOWN) cy = cy + speed < 143u ? cy + speed : 143u;
}

static void desktop_loop(void) {
    uint8_t keys, prev, pressed, released, hold = 0;
    prev = joypad();
    while (!finder_restart) {
        wait_vbl_done();
        frame_count++;
        keys = joypad();
        pressed = keys & (uint8_t)~prev;
        released = prev & (uint8_t)~keys;
        prev = keys;

        if (dialog_is_open()) {
            if (pressed & (J_A | J_B | J_START)) {
                dialog_close();
                sound_click();
                finder_dirty = 1;
            }
        } else if (open_menu >= 0) {
            handle_menu(pressed);
        } else {
            move_pointer(keys, &hold);
            if (pressed & J_START) {
                menu_open(M_SYSTEM);
            } else if (pressed & J_SELECT) {
                finder_cycle_windows();
            } else if (pressed & J_A) {
                int8_t m = cy < 8u ? menu_at_px(cx) : -1;
                if (m >= 0) menu_open((uint8_t)m);
                else if (cy >= 8u) finder_press(cx, cy);
            } else if (keys & J_A) {
                finder_drag(cx, cy);
            }
            if (released & J_A) finder_release(cx, cy);
        }

        move_sprite(0, cx + 8u, cy + 16u);
        if (finder_dirty) finder_compose(open_menu);
    }
}

void main(void) {
    DISPLAY_OFF;
    BGP_REG = 0xE4;  /* 0 white, 1 light, 2 dark, 3 black */
    OBP0_REG = 0xE0; /* sprites: colour 1 renders white */
    sound_init();
    set_bkg_data(0, N_STATIC_TILES, static_tiles);
    set_sprite_data(0, N_STATIC_TILES, static_tiles);
    set_sprite_tile(0, T_CURSOR);
    SPRITES_8x8;
    SHOW_BKG;
    SHOW_SPRITES;
    DISPLAY_ON;

    while (1) {
        boot_screen();
        finder_reset();
        cx = 80;
        cy = 72;
        open_menu = -1;
        finder_compose(-1);
        desktop_loop();
    }
}
