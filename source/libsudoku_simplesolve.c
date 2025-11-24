/**
 * \file libsudoku_simplesolve.c
 * \brief Simple Solve algorithm to solve a grid.
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "libsudoku_simplesolve.h"

static int assign_value(struct grid *p_grd, struct square *p_s);

/**
 * \fn bool simplesolve(struct grid *p_grd)
 * \brief Solve a partially empty sudoku grid using the Simple Solve algorithm
 * 
 * \param[in,out] p_grd Pointer to the grid to solve
 * \return true if the grid could be solved using this algorithm, false otherwise.
 */
bool simplesolve(struct grid *p_grd)
{
	int i = 0, j = 0;
	for (i = 0; i < p_grd->grid_size; i++) {
		while (j < p_grd->grid_size
		       && assign_value(p_grd, &p_grd->squares[j++]) == 0) ;
		j = 0;
	}
	for (i = 0; i < p_grd->grid_size; i++) {
		if (p_grd->squares[i].value == 0)
			return false;	/* the grid couldn't be solved */
	}
	return true;
}

/**
 * \fn static int assign_value(struct grid *p_grd, struct square *p_s)
 * \brief Assign a value to a square if it is the only possible value (by looking at the neighbourhood).
 * 
 * \param p_grd Pointer to the grid.
 * \param[in,out] p_s Pointer to the square in the grid. Will be changed if possible.
 * \return The assigned value if it is the only possible value, otherwise 0 if no changes were made.
 */
static int assign_value(struct grid *p_grd, struct square *p_s)
{
	int i = 0;
	int *values_in_neighbours;	/* values seen in neighbours of s */
	int value = 0;		/* possible value for s */
	int count = 0;		/* counter for the number of possible values for s */

	/* do not change the value if it has already been assigned, just return 0 */
	if (p_s->value)
		return 0;

	if ((values_in_neighbours =
	     calloc(p_grd->row_col_size + 1, sizeof(int))) == NULL) {
		fprintf(stderr, "Calloc error.");
		exit(EXIT_FAILURE);
	}

	/* Count the number of times each value is seen in the neighbours of s */
	for (i = 0; i < p_grd->square_degree; i++) {
		if (p_s->neighbours[i]->value >= 1
		    && p_s->neighbours[i]->value <= p_grd->row_col_size) {
			values_in_neighbours[p_s->neighbours[i]->value]++;
		}
	}

	/* Check which values from 1 to row_col_size are missing */
	for (i = 1; i < p_grd->row_col_size + 1; i++) {
		if (values_in_neighbours[i] == 0) {
			count++;
			value = i;
		}
	}

	/* If more than one value is missing, this means that s cannot be assigned yet */
	if (count != 1) {
		value = 0;
	}

	p_s->value = value;
	free(values_in_neighbours);
	return p_s->value;
}
