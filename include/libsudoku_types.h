#ifndef LIBSUDOKU_TYPES_H
#define LIBSUDOKU_TYPES_H

/**
 * \file libsudoku_types.h
 * \brief Types related to grid modelling
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 */

#include <stdbool.h>

/**
 * \struct square
 * \brief Structure for an individual square in a grid.
 */
struct square {
	int col; /**< Column number for the square in its grid (starts at 0). */
	int row; /**< Row number for the square in its grid (starts at 0). */
	int value; /**< Value for the square (0 if no value). */
	bool initially_filled; /**< Boolean indicating if that square has an initial value. */
	struct square **neighbours; /**< Array of pointers to the squares in the same row, column, or small block. */
};

struct grid {
	int block_side_size; /**< Fourth square of the number of squares in the grid. */
	int row_col_size; /**< Square root of the number of squares in the grid. Number of different possible values. */
	int grid_size; /**< Number of squares in the grid. */
	int square_degree; /**< Number of neighbours each square has. */
	struct square *squares;	/**< Array of all the squares in the grid. */
};

/**
 * \fn static inline int get_block(struct grid *p_grd, struct square *p_s)
 * \brief Get the index of the small block in the grid in which the given square is.
 * 
 * \note When GCC optimisations are enabled, a static inline function will be linearised, exactly like a macro.
 *       It's why we have decided to put it in a header file.
 * 
 * \param p_grd Pointer to an initialised grid.
 * \param p_s Pointer to the square.
 * \return The block index (from left to right and top to bottom: 0 to 8 in a 9x9 grid)
 */
static inline int get_block(struct grid *p_grd, struct square *p_s)
{
	return p_s->row / p_grd->block_side_size * p_grd->block_side_size +
	    p_s->col / p_grd->block_side_size;
}

#endif
