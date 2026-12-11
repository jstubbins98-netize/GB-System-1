#include <gb/gb.h>
#include "dialog.h"
#include "gfx.h"

#define DX 2
#define DY 5
#define DW 16
#define DH 7

static uint8_t open_, icon_, button_, text_col, text_w;
static uint8_t nlines;

uint8_t dialog_is_open(void) {
    return open_;
}

void dialog_close(void) {
    open_ = 0;
}

static void render_button(uint8_t first) {
    /* 4-tile rounded button, label "OK" */
    tbuf_clear(4);
    tbuf_text(4, (uint8_t)((32u - text_width("OK")) >> 1), "OK", 0);
    tbuf_hline(4, 2, 30, 0, 3);
    tbuf_hline(4, 2, 30, 7, 3);
    tbuf_vline(4, 0, 2, 5, 3);
    tbuf_vline(4, 31, 2, 5, 3);
    tbuf_vline(4, 1, 1, 1, 3);
    tbuf_vline(4, 1, 6, 6, 3);
    tbuf_vline(4, 30, 1, 1, 3);
    tbuf_vline(4, 30, 6, 6, 3);
    tbuf_upload(first, 4);
}

void dialog_show(uint8_t icon, const char *l1, const char *l2, const char *l3, uint8_t button) {
    const char *lines[3];
    uint8_t i;
    lines[0] = l1;
    lines[1] = l2;
    lines[2] = l3;
    icon_ = icon;
    button_ = button;
    text_col = icon ? DX + 4 : DX + 1;
    text_w = (uint8_t)(DX + DW - 1 - text_col);
    nlines = 0;
    for (i = 0; i < 3u; i++) {
        tbuf_clear(text_w);
        if (lines[i]) {
            uint8_t w = text_width(lines[i]);
            uint8_t x = icon ? 0 : (uint8_t)(((text_w << 3) - w) >> 1);
            tbuf_text(text_w, x, lines[i], 0);
            nlines = i + 1u;
        }
        tbuf_upload(SCRATCH + i * text_w, text_w);
    }
    if (button) render_button(SCRATCH + 3u * text_w);
    open_ = 1;
}

void dialog_draw(void) {
    uint8_t i, j, h, top;
    if (!open_) return;
    clip_set(0, 0, SCR_W, SCR_H);
    h = button_ ? DH : (uint8_t)(nlines + 2u);
    top = button_ ? DY : (uint8_t)(DY + 1u);
    put(DX, top, T_DTL, OWN_MODAL);
    put(DX + DW - 1, top, T_DTR, OWN_MODAL);
    put(DX, top + h - 1, T_DBL, OWN_MODAL);
    put(DX + DW - 1, top + h - 1, T_DBR, OWN_MODAL);
    for (j = 1; j < DW - 1; j++) {
        put(DX + j, top, T_DT, OWN_MODAL);
        put(DX + j, top + h - 1, T_DB, OWN_MODAL);
    }
    for (i = 1; i + 1u < h; i++) {
        put(DX, top + i, T_DL, OWN_MODAL);
        put(DX + DW - 1, top + i, T_DR, OWN_MODAL);
        fill(DX + 1, top + i, DW - 2, 1, T_WHITE, OWN_MODAL);
    }
    if (icon_) {
        put(DX + 1, top + 1, icon_, OWN_MODAL);
        put(DX + 2, top + 1, icon_ + 1u, OWN_MODAL);
        put(DX + 1, top + 2, icon_ + 2u, OWN_MODAL);
        put(DX + 2, top + 2, icon_ + 3u, OWN_MODAL);
    }
    for (i = 0; i < nlines; i++)
        for (j = 0; j < text_w; j++)
            put(text_col + j, top + 1 + i, SCRATCH + i * text_w + j, OWN_MODAL);
    if (button_)
        for (j = 0; j < 4u; j++)
            put(DX + DW - 6 + j, top + h - 2, SCRATCH + 3u * text_w + j, OWN_MODAL);
}
