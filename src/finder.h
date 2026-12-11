/* Desktop, Finder windows, icons and the Trash. */
#ifndef FINDER_H
#define FINDER_H

#include <stdint.h>

extern uint8_t finder_dirty;        /* screen needs recomposing */
extern uint8_t finder_restart;      /* Special > Restart was chosen */
extern uint8_t frame_count;         /* incremented once per frame by main */

void finder_reset(void);
void finder_compose(int8_t open_menu);

/* Pointer events (pixel coordinates of the pointer hotspot) */
void finder_press(uint8_t px, uint8_t py);
void finder_drag(uint8_t px, uint8_t py);
void finder_release(uint8_t px, uint8_t py);
uint8_t finder_dragging_icon(void);

void finder_cycle_windows(void);

#endif
