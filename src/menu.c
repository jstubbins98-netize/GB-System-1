#include <gb/gb.h>
#include "menu.h"
#include "gfx.h"

static const char *const titles[NMENUS] = {"\x01", "File", "Edit", "View", "Special"};

static const char *const items_sys[] = {"About GB System..."};
static const char *const items_file[] = {"Open", "Close"};
static const char *const items_edit[] = {"Undo", "Cut", "Copy", "Paste"};
static const char *const items_view[] = {"by Icon", "by Name"};
static const char *const items_special[] = {"Clean Up", "Empty Trash", "Desktop Pattern", "Restart"};

static const char *const *const items[NMENUS] = {items_sys, items_file, items_edit, items_view,
                                                  items_special};
static const uint8_t counts[NMENUS] = {1, 2, 4, 2, 4};

static uint8_t mx[NMENUS];  /* title x in pixels */
static uint8_t mw[NMENUS];  /* title width in pixels */

static uint8_t dd_col, dd_w, dd_n;

void menu_init(void) {
    uint8_t m, x = 8;
    for (m = 0; m < NMENUS; m++) {
        mx[m] = x;
        mw[m] = text_width(titles[m]);
        x += mw[m] + 10u;
    }
}

uint8_t menu_count(uint8_t m) {
    return counts[m];
}

void menubar_render(int8_t open_menu) {
    uint8_t m;
    tbuf_clear(SCR_W);
    for (m = 0; m < NMENUS; m++) tbuf_text(SCR_W, mx[m], titles[m], 0);
    if (open_menu >= 0) {
        m = (uint8_t)open_menu;
        tbuf_invert(SCR_W, mx[m] - 4u, mx[m] + mw[m] + 4u, 0, 6);
    }
    tbuf_hline(SCR_W, 0, 160, 7, 3);
    tbuf_upload(MENU_BASE, SCR_W);
}

int8_t menu_at_px(uint8_t px) {
    uint8_t m;
    for (m = 0; m < NMENUS; m++)
        if (px + 4u >= mx[m] && px < mx[m] + mw[m] + 5u) return (int8_t)m;
    return -1;
}

void dropdown_open(uint8_t m, uint8_t sel) {
    uint8_t i, wpx = 0, px;
    for (i = 0; i < counts[m]; i++) {
        uint8_t w = text_width(items[m][i]);
        if (w > wpx) wpx = w;
    }
    dd_w = (uint8_t)((wpx + 16u + 7u) >> 3);
    dd_n = counts[m];
    dd_col = (uint8_t)((mx[m] - 4u) >> 3);
    if (dd_col + dd_w > SCR_W) dd_col = SCR_W - dd_w;
    px = dd_w << 3;
    for (i = 0; i < dd_n; i++) {
        uint8_t en = menu_enabled(m, i);
        tbuf_clear(dd_w);
        if (menu_checked(m, i)) tbuf_text(dd_w, 2, "\x02", !en);
        tbuf_text(dd_w, 10, items[m][i], !en);
        if (i == sel && en) tbuf_invert(dd_w, 1, px - 2u, 0, 7);
        tbuf_vline(dd_w, 0, 0, 7, 3);
        tbuf_vline(dd_w, px - 2u, 0, 7, 3);
        tbuf_vline(dd_w, px - 1u, 0, 7, 2);
        tbuf_upload(SCRATCH + i * dd_w, dd_w);
    }
}

void dropdown_draw(void) {
    uint8_t i, j;
    clip_set(0, 0, SCR_W, SCR_H);
    for (i = 0; i < dd_n; i++)
        for (j = 0; j < dd_w; j++)
            put(dd_col + j, 1 + i, SCRATCH + i * dd_w + j, OWN_MODAL);
    put(dd_col, 1 + dd_n, T_BL, OWN_MODAL);
    for (j = 1; j + 1u < dd_w; j++) put(dd_col + j, 1 + dd_n, T_B, OWN_MODAL);
    put(dd_col + dd_w - 1u, 1 + dd_n, T_BR, OWN_MODAL);
}
