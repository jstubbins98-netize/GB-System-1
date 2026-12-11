#include <gb/gb.h>
#include <string.h>
#include "gfx.h"

uint8_t scr[SCR_W * SCR_H];
uint8_t own[SCR_W * SCR_H];
uint8_t tbuf[TBUF_TILES * 16u];

static int8_t cx0, cy0, cx1, cy1;
static uint8_t next_tile;

static const uint16_t row_off[SCR_H] = {0,   20,  40,  60,  80,  100, 120, 140, 160,
                                         180, 200, 220, 240, 260, 280, 300, 320, 340};

#define idx(x, y) (row_off[(y)] + (x))

void clip_set(int8_t x0, int8_t y0, int8_t x1, int8_t y1) {
    cx0 = x0 < 0 ? 0 : x0;
    cy0 = y0 < 0 ? 0 : y0;
    cx1 = x1 > SCR_W ? SCR_W : x1;
    cy1 = y1 > SCR_H ? SCR_H : y1;
}

void put(int8_t x, int8_t y, uint8_t t, uint8_t o) {
    uint16_t i;
    if (x < cx0 || x >= cx1 || y < cy0 || y >= cy1) return;
    i = idx((uint8_t)x, (uint8_t)y);
    scr[i] = t;
    own[i] = o;
}

void fill(int8_t x, int8_t y, int8_t w, int8_t h, uint8_t t, uint8_t o) {
    int8_t x1 = x + w, y1 = y + h;
    uint8_t n;
    if (x < cx0) x = cx0;
    if (y < cy0) y = cy0;
    if (x1 > cx1) x1 = cx1;
    if (y1 > cy1) y1 = cy1;
    if (x >= x1 || y >= y1) return;
    n = (uint8_t)(x1 - x);
    for (; y < y1; y++) {
        uint16_t i = idx((uint8_t)x, (uint8_t)y);
        memset(scr + i, t, n);
        memset(own + i, o, n);
    }
}

void present(void) {
    set_bkg_tiles(0, 0, SCR_W, SCR_H, scr);
}

uint8_t owner_at(uint8_t tx, uint8_t ty) {
    if (tx >= SCR_W || ty >= SCR_H) return OWN_DESK;
    return own[idx(tx, ty)];
}

void tiles_reset(void) {
    next_tile = DYN_BASE;
}

uint8_t tiles_alloc(uint8_t n) {
    uint8_t t = next_tile;
    if ((uint16_t)next_tile + n > MENU_BASE) return DYN_BASE; /* out of tiles */
    next_tile += n;
    return t;
}

/* ------------------------------------------------------------ text */

static uint8_t glyph(char c) {
    uint8_t u = (uint8_t)c;
    if (u < 32u) return (uint8_t)(94u + u); /* \x01, \x02 custom glyphs */
    if (u > 126u) return (uint8_t)('?' - 32);
    return (uint8_t)(u - 32u);
}

uint8_t text_width(const char *s) {
    uint8_t w = 0;
    while (*s) {
        w += font_w[glyph(*s)] + 1u;
        s++;
    }
    return w ? w - 1u : 0;
}

uint8_t text_tiles(const char *s, uint8_t pad) {
    return (uint8_t)((text_width(s) + pad + pad + 7u) >> 3);
}

void tbuf_clear(uint8_t n) {
    memset(tbuf, 0, (uint16_t)n << 4);
}

static void plot(uint8_t n, uint8_t x, uint8_t y, uint8_t color) {
    uint8_t t = x >> 3;
    uint8_t bit = 0x80u >> (x & 7u);
    uint8_t *p;
    if (t >= n || y > 7u) return;
    p = tbuf + ((uint16_t)t << 4) + (y << 1);
    if (color & 1u) p[0] |= bit; else p[0] &= (uint8_t)~bit;
    if (color & 2u) p[1] |= bit; else p[1] &= (uint8_t)~bit;
}

void tbuf_text(uint8_t n, uint8_t x, const char *s, uint8_t gray) {
    while (*s) {
        uint8_t g = glyph(*s);
        const uint8_t *bits = font_bits + ((uint16_t)g << 3);
        uint8_t t = x >> 3, sh = x & 7u, r;
        for (r = 0; r < 8u; r++) {
            uint8_t b = bits[r];
            uint8_t *p;
            if (!b) continue;
            if (t < n) {
                p = tbuf + ((uint16_t)t << 4) + (r << 1);
                if (!gray) p[0] |= (uint8_t)(b >> sh);
                p[1] |= (uint8_t)(b >> sh);
            }
            if (sh && (uint8_t)(t + 1u) < n) {
                p = tbuf + ((uint16_t)(t + 1u) << 4) + (r << 1);
                if (!gray) p[0] |= (uint8_t)(b << (8u - sh));
                p[1] |= (uint8_t)(b << (8u - sh));
            }
        }
        x += font_w[g] + 1u;
        s++;
    }
}

void tbuf_invert(uint8_t n, uint8_t x0, uint8_t x1, uint8_t r0, uint8_t r1) {
    uint8_t x, y;
    for (y = r0; y <= r1; y++)
        for (x = x0; x < x1; x++) {
            uint8_t t = x >> 3;
            uint8_t bit = 0x80u >> (x & 7u);
            uint8_t *p;
            if (t >= n) break;
            p = tbuf + ((uint16_t)t << 4) + (y << 1);
            p[0] ^= bit;
            p[1] ^= bit;
        }
}

void tbuf_hline(uint8_t n, uint8_t x0, uint8_t x1, uint8_t row, uint8_t color) {
    uint8_t x;
    for (x = x0; x < x1; x++) plot(n, x, row, color);
}

void tbuf_vline(uint8_t n, uint8_t x, uint8_t r0, uint8_t r1, uint8_t color) {
    uint8_t y;
    for (y = r0; y <= r1; y++) plot(n, x, y, color);
}

void tbuf_upload(uint8_t first, uint8_t n) {
    set_bkg_data(first, n, tbuf);
}

void text_strip(uint8_t first, uint8_t n, const char *s, uint8_t inverted) {
    uint8_t w = text_width(s);
    uint8_t x = (uint8_t)(((n << 3) - w) >> 1);
    tbuf_clear(n);
    tbuf_text(n, x, s, 0);
    if (inverted) tbuf_invert(n, 0, n << 3, 0, 7);
    tbuf_upload(first, n);
}
