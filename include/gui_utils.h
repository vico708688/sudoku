#ifndef GUI_MAIN_H
#define GUI_MAIN_H

#include <stdbool.h>
#include "libsudoku.h"

void fill_gui_from_grid(struct grid *p_grd, char square_values[][16]);
void fill_grid_from_gui(struct grid *p_grd, char square_values[][16]);
bool fill_grid_with_hint(struct grid *p_grd,
			 bool (*solving_algo)(struct grid *));

#endif
