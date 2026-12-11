/* Modal alert / message boxes. */
#ifndef DIALOG_H
#define DIALOG_H

#include <stdint.h>

/* icon: first tile of a 16x16 icon, or 0 for none.
 * button: 1 to show an OK button. Unused lines may be 0. */
void dialog_show(uint8_t icon, const char *l1, const char *l2, const char *l3, uint8_t button);
void dialog_close(void);
uint8_t dialog_is_open(void);
void dialog_draw(void);

#endif
