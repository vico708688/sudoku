#ifndef LIBSUDOKU_GRID_H
#define LIBSUDOKU_GRID_H

#include <stdio.h>
#include <stdbool.h>
#include "libsudoku_types.h"
void init_grid(struct grid *p_grd, int block_side_size);
void free_grid(struct grid *p_grd);
void print_grid(struct grid *p_grd, FILE * dest);
void export_grid(struct grid *p_grd, FILE * dest);
bool init_grid_from_file(struct grid *p_grd, FILE * fp);
struct grid copy_grid(const struct grid *src);

#endif
