#include <gb/gb.h>
#include <string.h>
#include "finder.h"
#include "gfx.h"
#include "menu.h"
#include "dialog.h"
#include "sound.h"

/* ------------------------------------------------------------ data */

enum { IT_DISK, IT_TRASH, IT_FOLDER, IT_DOC, IT_COMP };
enum { C_DISK, C_SYS, C_TRASH, C_DESK, C_GONE = 0xFF };
enum { W_DISK, W_SYS, W_TRASH, W_README, N_WINDOWS };
enum { I_DISK, I_TRASH, I_SYSFOLDER, I_README, I_SYSTEM, I_FINDER, I_NOTEPAD, I_CLIPBOARD, N_ITEMS };

#define NONE 0xFFu
#define DRAG_NONE 0u
#define DRAG_WIN 1u
#define DRAG_ICON 2u

static const char *const item_name[N_ITEMS] = {
    "GB Disk", "Trash", "System Folder", "Read Me", "System", "Finder", "Note Pad File", "Clipboard"};
static const uint8_t item_type[N_ITEMS] = {
    IT_DISK, IT_TRASH, IT_FOLDER, IT_DOC, IT_COMP, IT_COMP, IT_DOC, IT_DOC};
static const uint8_t item_home[N_ITEMS] = {
    C_DESK, C_DESK, C_DISK, C_DISK, C_SYS, C_SYS, C_SYS, C_SYS};

static uint8_t item_cont[N_ITEMS];
static int8_t item_x[N_ITEMS], item_y[N_ITEMS];
static uint8_t lbl_t[N_ITEMS], lbl_n[N_ITEMS];

static const char *const win_title[N_WINDOWS] = {"GB Disk", "System Folder", "Trash", "Read Me"};
static const int8_t win_x0[N_WINDOWS] = {1, 3, 2, 1};
static const int8_t win_y0[N_WINDOWS] = {2, 4, 7, 3};
static const uint8_t win_w[N_WINDOWS] = {16, 16, 14, 12};
static const uint8_t win_h[N_WINDOWS] = {9, 10, 8, 7};
static int8_t win_x[N_WINDOWS], win_y[N_WINDOWS];
static uint8_t win_list[N_WINDOWS];
static uint8_t ttl_t[N_WINDOWS], ttl_n[N_WINDOWS];
static uint8_t zord[N_WINDOWS], nz;

#define README_LINES 5u
static const char *const readme[README_LINES] = {
    "D-pad: pointer",
    "B: move faster",
    "A: click, drag",
    "Start: menus",
    "Select: windows",
};
static uint8_t rm_t[README_LINES], rm_n[README_LINES];

uint8_t finder_dirty;
uint8_t finder_restart;
uint8_t frame_count;

static uint8_t pattern;
static uint8_t sel;
static uint8_t drag_mode, drag_win, pressed_item;
static int16_t grab_dx, grab_dy;
static uint8_t press_x, press_y;
static uint8_t last_click_item, last_click_frame;

/* ------------------------------------------------------------ helpers */

static uint8_t trash_full(void) {
    uint8_t i;
    for (i = 0; i < N_ITEMS; i++)
        if (item_cont[i] == C_TRASH) return 1;
    return 0;
}

static uint8_t icon_tile(uint8_t i) {
    switch (item_type[i]) {
    case IT_DISK: return T_IC_DISK;
    case IT_TRASH: return trash_full() ? T_IC_TRASHF : T_IC_TRASH;
    case IT_FOLDER: return T_IC_FOLDER;
    case IT_COMP: return T_IC_COMP;
    default: return T_IC_DOC;
    }
}

static uint8_t small_tile(uint8_t i) {
    switch (item_type[i]) {
    case IT_DISK: return T_SM_DISK;
    case IT_TRASH: return T_SM_TRASH;
    case IT_FOLDER: return T_SM_FOLDER;
    case IT_COMP: return T_SM_COMP;
    default: return T_SM_DOC;
    }
}

/* Upload an inverted copy of the selected item's icon into T_SEL */
static void sel_refresh(void) {
    uint8_t k;
    const uint8_t *src;
    if (sel == NONE) return;
    src = static_tiles + ((uint16_t)icon_tile(sel) << 4);
    for (k = 0; k < 64u; k++) tbuf[k] = src[k] ^ 0xFFu;
    set_bkg_data(T_SEL, 4, tbuf);
}

static void label_render(uint8_t i) {
    text_strip(lbl_t[i], lbl_n[i], item_name[i], i == sel);
}

static void title_render(uint8_t w) {
    uint8_t n = ttl_n[w];
    tbuf_clear(n);
    tbuf_text(n, (uint8_t)(((n << 3) - text_width(win_title[w])) >> 1), win_title[w], 0);
    tbuf_hline(n, 0, n << 3, 0, 3);
    tbuf_hline(n, 0, n << 3, 7, 3);
    tbuf_upload(ttl_t[w], n);
}

static void select_item(uint8_t i) {
    uint8_t old = sel;
    if (old == i) return;
    sel = i;
    if (old != NONE) label_render(old);
    if (i != NONE) {
        sel_refresh();
        label_render(i);
    }
    finder_dirty = 1;
}

/* ------------------------------------------------------------ windows */

static uint8_t win_front(void) {
    return nz ? zord[nz - 1u] : NONE;
}

static int8_t win_index(uint8_t w) {
    uint8_t k;
    for (k = 0; k < nz; k++)
        if (zord[k] == w) return (int8_t)k;
    return -1;
}

static void win_remove(uint8_t w) {
    int8_t k = win_index(w);
    uint8_t j;
    if (k < 0) return;
    for (j = (uint8_t)k; j + 1u < nz; j++) zord[j] = zord[j + 1u];
    nz--;
    finder_dirty = 1;
}

static void win_bring_front(uint8_t w) {
    win_remove(w);
    zord[nz++] = w;
    finder_dirty = 1;
}

static void win_close(uint8_t w) {
    win_remove(w);
}

/* Content geometry of a container: origin, size (tiles) and view mode */
static void cont_geom(uint8_t c, int8_t *ox, int8_t *oy, uint8_t *cw, uint8_t *ch, uint8_t *list) {
    if (c == C_DESK) {
        *ox = 0;
        *oy = 0;
        *cw = SCR_W;
        *ch = SCR_H;
        *list = 0;
    } else {
        *ox = win_x[c] + 1;
        *oy = win_y[c] + 1;
        *cw = win_w[c] - 2u;
        *ch = win_h[c] - 2u;
        *list = win_list[c];
    }
}

/* Grid slot k of a container, in content-relative tiles */
static void slot_pos(uint8_t c, uint8_t k, int8_t *x, int8_t *y) {
    uint8_t ncols, nrows;
    if (c == C_DESK) {
        *x = (int8_t)(16 - 5 * (k >> 2));
        *y = (int8_t)(2 + 3 * (k & 3u));
        return;
    }
    ncols = (uint8_t)((win_w[c] - 2u - 5u) / 7u + 1u);
    nrows = (uint8_t)((win_h[c] - 2u) / 3u);
    if (k >= ncols * nrows) k = ncols * nrows - 1u;
    *x = (int8_t)(3 + 7 * (k % ncols));
    *y = (int8_t)(3 * (k / ncols));
}

static void auto_place(uint8_t i, uint8_t c) {
    uint8_t k, j, taken;
    int8_t x = 0, y = 0;
    for (k = 0; k < 16u; k++) {
        slot_pos(c, k, &x, &y);
        taken = 0;
        for (j = 0; j < N_ITEMS; j++)
            if (j != i && item_cont[j] == c && item_x[j] == x && item_y[j] == y) taken = 1;
        if (!taken) break;
    }
    item_x[i] = x;
    item_y[i] = y;
}

static void clean_up(uint8_t c) {
    uint8_t i, k = 0;
    if (c == C_DESK) {
        item_x[I_TRASH] = 16;
        item_y[I_TRASH] = 14;
    }
    for (i = 0; i < N_ITEMS; i++) {
        if (item_cont[i] != c || (c == C_DESK && i == I_TRASH)) continue;
        slot_pos(c, k++, &item_x[i], &item_y[i]);
    }
    finder_dirty = 1;
}

/* ------------------------------------------------------------ drawing */

static void draw_items(uint8_t c, int8_t ox, int8_t oy, uint8_t list, uint8_t o) {
    uint8_t i, j, k = 0;
    for (i = 0; i < N_ITEMS; i++) {
        if (item_cont[i] != c) continue;
        if (list) {
            put(ox + 1, oy + (int8_t)k, small_tile(i), o);
            for (j = 0; j < lbl_n[i]; j++) put(ox + 2 + (int8_t)j, oy + (int8_t)k, lbl_t[i] + j, o);
            k++;
        } else {
            int8_t x = ox + item_x[i], y = oy + item_y[i];
            int8_t lx = x + 1 - (int8_t)(lbl_n[i] >> 1);
            uint8_t t = (i == sel) ? T_SEL : icon_tile(i);
            put(x, y, t, o);
            put(x + 1, y, t + 1u, o);
            put(x, y + 1, t + 2u, o);
            put(x + 1, y + 1, t + 3u, o);
            for (j = 0; j < lbl_n[i]; j++) put(lx + (int8_t)j, y + 2, lbl_t[i] + j, o);
        }
    }
}

static void draw_window(uint8_t w, uint8_t active) {
    int8_t x = win_x[w], y = win_y[w];
    int8_t W = (int8_t)win_w[w], H = (int8_t)win_h[w];
    int8_t i, start;
    uint8_t j;

    clip_set(0, 1, SCR_W, SCR_H);
    put(x, y, active ? T_TL_A : T_TL_I, w);
    fill(x + 1, y, W - 2, 1, active ? T_TS : T_TP, w);
    put(x + W - 1, y, active ? T_TR_A : T_TR_I, w);
    if (active) put(x + 1, y, T_CLOSE, w);
    start = x + (W - (int8_t)ttl_n[w]) / 2;
    for (j = 0; j < ttl_n[w]; j++) put(start + (int8_t)j, y, ttl_t[w] + j, w);

    fill(x, y + 1, 1, H - 2, T_L, w);
    fill(x + 1, y + 1, W - 2, H - 2, T_WHITE, w);
    fill(x + W - 1, y + 1, 1, H - 2, T_R, w);
    put(x, y + H - 1, T_BL, w);
    fill(x + 1, y + H - 1, W - 2, 1, T_B, w);
    put(x + W - 1, y + H - 1, T_BR, w);

    clip_set(x + 1, y + 1 < 1 ? 1 : y + 1, x + W - 1, y + H - 1);
    if (w == W_README) {
        for (i = 0; i < (int8_t)README_LINES; i++)
            for (j = 0; j < rm_n[i]; j++) put(x + 1 + (int8_t)j, y + 1 + i, rm_t[i] + j, w);
    } else {
        draw_items(w, x + 1, y + 1, win_list[w], w);
    }
}

void finder_compose(int8_t open_menu) {
    uint8_t k;
    clip_set(0, 1, SCR_W, SCR_H);
    fill(0, 1, SCR_W, SCR_H - 1, T_PAT0 + pattern, OWN_DESK);
    draw_items(C_DESK, 0, 0, 0, OWN_DESK);
    for (k = 0; k < nz; k++) draw_window(zord[k], k + 1u == nz);
    clip_set(0, 0, SCR_W, 1);
    for (k = 0; k < SCR_W; k++) put((int8_t)k, 0, MENU_BASE + k, OWN_MENU);
    if (open_menu >= 0) dropdown_draw();
    dialog_draw();
    present();
    finder_dirty = 0;
}

/* ------------------------------------------------------------ hit testing */

static uint8_t item_at(uint8_t c, int8_t tx, int8_t ty, uint8_t exclude) {
    int8_t ox, oy;
    uint8_t cw, ch, list, i, k = 0, hit = NONE;
    cont_geom(c, &ox, &oy, &cw, &ch, &list);
    for (i = 0; i < N_ITEMS; i++) {
        if (item_cont[i] != c) continue;
        if (list) {
            if (i != exclude && ty == oy + (int8_t)k && tx >= ox + 1 && tx < ox + 2 + (int8_t)lbl_n[i])
                hit = i;
            k++;
        } else if (i != exclude) {
            int8_t x = ox + item_x[i], y = oy + item_y[i];
            int8_t lx = x + 1 - (int8_t)(lbl_n[i] >> 1);
            if ((tx >= x && tx < x + 2 && ty >= y && ty < y + 2) ||
                (ty == y + 2 && tx >= lx && tx < lx + (int8_t)lbl_n[i]))
                hit = i;
        }
    }
    return hit;
}

/* Position (pixels) of the item's icon, used as the drag grab origin */
static void item_px(uint8_t c, uint8_t item, int16_t *x, int16_t *y) {
    int8_t ox, oy;
    uint8_t cw, ch, list, i, k = 0;
    cont_geom(c, &ox, &oy, &cw, &ch, &list);
    if (!list) {
        *x = (int16_t)(ox + item_x[item]) * 8;
        *y = (int16_t)(oy + item_y[item]) * 8;
        return;
    }
    for (i = 0; i < item; i++)
        if (item_cont[i] == c) k++;
    *x = (int16_t)(ox + 1) * 8 - 4;
    *y = (int16_t)(oy + (int8_t)k) * 8 - 4;
}

/* ------------------------------------------------------------ actions */

static void open_item(uint8_t i) {
    sound_click();
    switch (i) {
    case I_DISK: win_bring_front(W_DISK); break;
    case I_TRASH: win_bring_front(W_TRASH); break;
    case I_SYSFOLDER: win_bring_front(W_SYS); break;
    case I_README: win_bring_front(W_README); break;
    case I_SYSTEM:
    case I_FINDER:
        dialog_show(T_IC_ALERT, "This file belongs to", "the system and can't", "be opened.", 1);
        break;
    case I_NOTEPAD: dialog_show(T_IC_DOC, "The Note Pad is", "empty.", 0, 1); break;
    default: dialog_show(T_IC_DOC, "The Clipboard is", "empty.", 0, 1); break;
    }
    finder_dirty = 1;
}

static uint8_t item_as_container(uint8_t i) {
    switch (i) {
    case I_DISK: return C_DISK;
    case I_TRASH: return C_TRASH;
    case I_SYSFOLDER: return C_SYS;
    default: return NONE;
    }
}

/* Validate and perform a move. Returns 1 if the item moved. */
static uint8_t move_item(uint8_t i, uint8_t dest) {
    if ((i == I_DISK || i == I_TRASH) && dest != C_DESK) return 0;
    if (i == I_SYSFOLDER && dest == C_SYS) return 0;
    if (dest == C_TRASH && (i == I_SYSFOLDER || i == I_SYSTEM || i == I_FINDER)) {
        dialog_show(T_IC_ALERT, "That item is in use", "and can't be put in", "the Trash.", 1);
        finder_dirty = 1;
        return 0;
    }
    if (dest == C_TRASH) {
        if (i == I_README) win_close(W_README);
    }
    item_cont[i] = dest;
    sel_refresh();
    finder_dirty = 1;
    return 1;
}

static void drop_icon(uint8_t px, uint8_t py) {
    uint8_t i = pressed_item;
    int8_t tx = (int8_t)(px >> 3), ty = (int8_t)(py >> 3);
    uint8_t o = owner_at((uint8_t)tx, (uint8_t)ty);
    uint8_t c, t, dest, cw, ch, list;
    int8_t ox, oy, nx, ny;
    int16_t ix, iy;

    finder_dirty = 1;
    if (o == OWN_DESK) c = C_DESK;
    else if (o < W_README) c = o;
    else return;

    t = item_at(c, tx, ty, i);
    if (t != NONE) {
        dest = item_as_container(t);
        if (dest != NONE && dest != item_cont[i]) {
            if (move_item(i, dest)) {
                auto_place(i, dest);
                select_item(NONE);
                sound_click();
            }
            return;
        }
    }

    /* Drop at the pointer position inside container c */
    cont_geom(c, &ox, &oy, &cw, &ch, &list);
    ix = ((int16_t)px - grab_dx + 4 + 256) / 8 - 32;
    iy = ((int16_t)py - grab_dy + 4 + 256) / 8 - 32;
    nx = (int8_t)(ix - ox);
    ny = (int8_t)(iy - oy);
    if (c == C_DESK) {
        if (ny < 1) ny = 1;
    } else if (ny < 0) ny = 0;
    if (nx < 0) nx = 0;
    if (nx > (int8_t)cw - 2) nx = (int8_t)cw - 2;
    if (ny > (int8_t)ch - 3) ny = (int8_t)ch - 3;

    if (c != item_cont[i] && !move_item(i, c)) return;
    if (list) {
        auto_place(i, c);
    } else {
        item_x[i] = nx;
        item_y[i] = ny;
    }
}

static void show_drag_sprites(uint8_t show, uint8_t px, uint8_t py) {
    uint8_t k;
    int16_t sx = (int16_t)px - grab_dx + 8, sy = (int16_t)py - grab_dy + 16;
    for (k = 0; k < 4u; k++) {
        int16_t x = sx + ((k & 1u) ? 8 : 0);
        int16_t y = sy + ((k & 2u) ? 8 : 0);
        if (!show || x < 0 || y < 0 || x > 167 || y > 159) {
            move_sprite(1 + k, 0, 0);
        } else {
            move_sprite(1 + k, (uint8_t)x, (uint8_t)y);
        }
    }
}

/* ------------------------------------------------------------ pointer events */

void finder_press(uint8_t px, uint8_t py) {
    int8_t tx = (int8_t)(px >> 3), ty = (int8_t)(py >> 3);
    uint8_t o = owner_at((uint8_t)tx, (uint8_t)ty);
    uint8_t c, i;
    int16_t ix, iy;

    pressed_item = NONE;
    drag_mode = DRAG_NONE;
    press_x = px;
    press_y = py;

    if (o == OWN_DESK) {
        c = C_DESK;
    } else if (o < N_WINDOWS) {
        if (win_front() != o) win_bring_front(o);
        if (ty == win_y[o]) {
            if (tx == win_x[o] + 1) {
                sound_click();
                win_close(o);
                return;
            }
            drag_mode = DRAG_WIN;
            drag_win = o;
            grab_dx = (int16_t)px - (int16_t)win_x[o] * 8;
            grab_dy = (int16_t)py - (int16_t)win_y[o] * 8;
            return;
        }
        if (o == W_README) return;
        c = o;
    } else {
        return;
    }

    i = item_at(c, tx, ty, NONE);
    if (i == NONE) {
        select_item(NONE);
        return;
    }
    if (i == sel && last_click_item == i && (uint8_t)(frame_count - last_click_frame) < 30u) {
        last_click_item = NONE;
        open_item(i);
        return;
    }
    select_item(i);
    last_click_item = i;
    last_click_frame = frame_count;
    pressed_item = i;
    item_px(c, i, &ix, &iy);
    grab_dx = (int16_t)px - ix;
    grab_dy = (int16_t)py - iy;
}

void finder_drag(uint8_t px, uint8_t py) {
    if (drag_mode == DRAG_WIN) {
        int8_t nx = (int8_t)(((int16_t)px - grab_dx + 4 + 256) / 8 - 32);
        int8_t ny = (int8_t)(((int16_t)py - grab_dy + 4 + 256) / 8 - 32);
        int8_t W = (int8_t)win_w[drag_win];
        if (nx < 3 - W) nx = 3 - W;
        if (nx > SCR_W - 3) nx = SCR_W - 3;
        if (ny < 1) ny = 1;
        if (ny > SCR_H - 2) ny = SCR_H - 2;
        if (nx != win_x[drag_win] || ny != win_y[drag_win]) {
            win_x[drag_win] = nx;
            win_y[drag_win] = ny;
            finder_dirty = 1;
        }
        return;
    }
    if (pressed_item == NONE) return;
    if (drag_mode == DRAG_NONE) {
        uint8_t dx = px > press_x ? px - press_x : press_x - px;
        uint8_t dy = py > press_y ? py - press_y : press_y - py;
        if (dx + dy < 3u) return;
        {
            uint8_t t = icon_tile(pressed_item), k;
            for (k = 0; k < 4u; k++) set_sprite_tile(1 + k, t + k);
        }
        drag_mode = DRAG_ICON;
        last_click_item = NONE;
    }
    show_drag_sprites(1, px, py);
}

void finder_release(uint8_t px, uint8_t py) {
    if (drag_mode == DRAG_ICON) {
        show_drag_sprites(0, px, py);
        drop_icon(px, py);
    }
    drag_mode = DRAG_NONE;
    pressed_item = NONE;
}

uint8_t finder_dragging_icon(void) {
    return drag_mode == DRAG_ICON;
}

void finder_cycle_windows(void) {
    if (nz > 1u) {
        win_bring_front(zord[0]);
        sound_click();
    }
}

/* ------------------------------------------------------------ menus */

uint8_t menu_enabled(uint8_t m, uint8_t i) {
    uint8_t f = win_front();
    switch (m) {
    case M_FILE: return i == 0 ? sel != NONE : nz != 0;
    case M_EDIT: return 0;
    case M_VIEW: return f < W_README;
    case M_SPECIAL: return i == 1 ? trash_full() : 1;
    default: return 1;
    }
}

uint8_t menu_checked(uint8_t m, uint8_t i) {
    uint8_t f = win_front();
    return m == M_VIEW && f < W_README && win_list[f] == i;
}

void menu_action(uint8_t m, uint8_t i) {
    uint8_t f = win_front(), k;
    if (!menu_enabled(m, i)) return;
    finder_dirty = 1;
    switch (m) {
    case M_SYSTEM:
        dialog_show(T_IC_COMP, "GB System 1.0", "A desktop for the", "original Game Boy.", 1);
        break;
    case M_FILE:
        if (i == 0) open_item(sel);
        else win_close(f);
        break;
    case M_VIEW:
        win_list[f] = i;
        break;
    case M_SPECIAL:
        if (i == 0) {
            clean_up(f < W_README ? f : C_DESK);
        } else if (i == 1) {
            for (k = 0; k < N_ITEMS; k++)
                if (item_cont[k] == C_TRASH) {
                    item_cont[k] = C_GONE;
                    if (sel == k) select_item(NONE);
                }
            sel_refresh();
            sound_click();
        } else if (i == 2) {
            pattern = (pattern + 1u) & 3u;
        } else {
            finder_restart = 1;
        }
        break;
    }
}

/* ------------------------------------------------------------ reset */

void finder_reset(void) {
    uint8_t i;
    tiles_reset();
    pattern = 0;
    sel = NONE;
    nz = 0;
    drag_mode = DRAG_NONE;
    pressed_item = NONE;
    last_click_item = NONE;
    finder_restart = 0;

    for (i = 0; i < N_WINDOWS; i++) {
        win_x[i] = win_x0[i];
        win_y[i] = win_y0[i];
        win_list[i] = 0;
        ttl_n[i] = text_tiles(win_title[i], 4);
        ttl_t[i] = tiles_alloc(ttl_n[i]);
        title_render(i);
    }
    for (i = 0; i < N_ITEMS; i++) {
        item_cont[i] = item_home[i];
        lbl_n[i] = text_tiles(item_name[i], 2);
        lbl_t[i] = tiles_alloc(lbl_n[i]);
        label_render(i);
    }
    for (i = 0; i < README_LINES; i++) {
        rm_n[i] = text_tiles(readme[i], 3);
        rm_t[i] = tiles_alloc(rm_n[i]);
        tbuf_clear(rm_n[i]);
        tbuf_text(rm_n[i], 4, readme[i], 0);
        tbuf_upload(rm_t[i], rm_n[i]);
    }
    clean_up(C_DESK);
    clean_up(C_DISK);
    clean_up(C_SYS);

    menu_init();
    menubar_render(-1);
    win_bring_front(W_DISK);
    finder_dirty = 1;
}
