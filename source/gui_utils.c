/**
 * \file gui_utils.c
 * \brief Graphical user interface additional functions.
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <stdbool.h>
#include "libsudoku.h"

/**
 * \fn void fill_gui_from_grid(struct grid *p_grd, char square_values[][16])
 * \brief Fill the GUI grid from a struct grid.
 * 
 * \param[in] p_grd Pointer to the grid structure (source).
 * \param[out] square_values Array of character strings representing the values in the GUI grid (destination).
 */
void fill_gui_from_grid(struct grid *p_grd, char square_values[][16])
{
	int i = 0;
	char tmp_str[2] = "0";
	for (i = 0; i < p_grd->grid_size; i++) {
		tmp_str[0] = '0' + p_grd->squares[i].value;
		strcpy(square_values[i], tmp_str);
	}
}

/**
 * \fn void fill_grid_from_gui(struct grid *p_grd, char square_values[][16])
 * \brief Fill a struct grid from the GUI grid.
 * 
 * \param[out] p_grd Pointer to the grid structure (destination).
 * \param[in] square_values Array of character strings representing the values in the GUI grid (source).
 */
void fill_grid_from_gui(struct grid *p_grd, char square_values[][16])
{
	int i = 0;
	for (i = 0; i < p_grd->grid_size; i++) {
		p_grd->squares[i].value = square_values[i][0] - '0';
	}
}

/**
 * \fn bool fill_grid_with_hint(struct grid *p_grd, bool (*solving_algo)(struct grid *))
 * \brief Add a hint (one more valid square) to a struct grid using the given solving algorithm.
 * 
 * \param p_grd Pointer to the grid.
 * \param solving_algo Pointer to function to choose the solving algorithm.
 * \return A boolean indicating if the hint could be added.
 */
bool fill_grid_with_hint(struct grid *p_grd,
			 bool (*solving_algo)(struct grid *))
{
	struct grid solved_grid;
	int i = 0;

	/* detect if the grid has already been solved */
	bool already_solved = true;
	for (i = 0; i < p_grd->grid_size; i++) {
		if (p_grd->squares[i].value == 0)
			already_solved = false;
	}
	if (already_solved)
		return true;

	/* there is at least one empty square in the grid */
	srand(time(NULL));
	init_grid(&solved_grid, p_grd->block_side_size);
	for (i = 0; i < p_grd->grid_size; i++)
		solved_grid.squares[i].value = p_grd->squares[i].value;
	if (!solving_algo(&solved_grid)) {
		free_grid(&solved_grid);
		return false;
	}
	do {
		i = rand() % 81;
	} while (p_grd->squares[i].value != 0);
	p_grd->squares[i].value = solved_grid.squares[i].value;
	free_grid(&solved_grid);
	return true;
}
