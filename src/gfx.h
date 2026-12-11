/* Screen composition (shadow tile map + owner map) and text rendering. */
#ifndef GFX_H
#define GFX_H

#include <stdint.h>
#include "assets.h"

#define SCR_W 20
#define SCR_H 18

/* Tile layout in VRAM (256 BG tiles shared with sprites):
 *   0 .. N_STATIC_TILES-1   static UI tiles and icons (from assets.c)
 *   T_SEL .. T_SEL+3        inverted copy of the selected icon
 *   DYN_BASE .. SCRATCH-1   per-object text (labels, titles, Read Me)
 *   MENU_BASE .. +19        menu bar strip
 *   SCRATCH .. 255          dropdown menu or dialog contents
 */
#define T_SEL      N_STATIC_TILES
#define DYN_BASE   (N_STATIC_TILES + 4u)
#define MENU_BASE  188u
#define SCRATCH    208u
#define SCRATCH_N  48u

/* Owner ids written into own[] while composing, used for hit testing.
 * Window ids are 0..N_WINDOWS-1. */
#define OWN_DESK  0xFFu
#define OWN_MENU  0xFEu
#define OWN_MODAL 0xFDu

extern uint8_t scr[SCR_W * SCR_H];
extern uint8_t own[SCR_W * SCR_H];

void clip_set(int8_t x0, int8_t y0, int8_t x1, int8_t y1);
void put(int8_t x, int8_t y, uint8_t t, uint8_t o);
void fill(int8_t x, int8_t y, int8_t w, int8_t h, uint8_t t, uint8_t o);
void present(void);
uint8_t owner_at(uint8_t tx, uint8_t ty);

/* Dynamic tile allocator for text strips */
void tiles_reset(void);
uint8_t tiles_alloc(uint8_t n);

/* Text strip buffer: up to 20 tiles in a single 8px row */
#define TBUF_TILES 20u
extern uint8_t tbuf[TBUF_TILES * 16u];
uint8_t text_width(const char *s);
uint8_t text_tiles(const char *s, uint8_t pad);
void tbuf_clear(uint8_t n);
void tbuf_text(uint8_t n, uint8_t x, const char *s, uint8_t gray);
void tbuf_invert(uint8_t n, uint8_t x0, uint8_t x1, uint8_t r0, uint8_t r1);
void tbuf_hline(uint8_t n, uint8_t x0, uint8_t x1, uint8_t row, uint8_t color);
void tbuf_vline(uint8_t n, uint8_t x, uint8_t r0, uint8_t r1, uint8_t color);
void tbuf_upload(uint8_t first, uint8_t n);

/* Render s centred into a fresh strip of n tiles and upload it */
void text_strip(uint8_t first, uint8_t n, const char *s, uint8_t inverted);

#endif
