/**
 * \file libsudoku_grid.c
 * \brief Grid modelling
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 * 
 * File within libsudoku responsible for modelling Sudoku grids.
 * 
 */

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include "libsudoku_grid.h"
#include "libsudoku_utils.h"

static bool are_neighbours(struct grid *p_grd, struct square *p_s1,
			   struct square *p_s2);

/**
 * \fn void init_grid(struct grid *p_grd, int block_side_size)
 * \brief Initialise a grid from a pointer to an empty struct grid. Each call to this function must have a corresponding call to free_grid.
 * 
 * \param p_grd Pointer to an empty struct grid, to be allocated. It will need to be freed after use with free_grid.
 * \param block_side_size Square root of the number of possible values in the grid (must be set to 3 for a 9x9 sudoku grid).
 */
void init_grid(struct grid *p_grd, int block_side_size)
{
	const int row_col_size = block_side_size * block_side_size;
	const int grid_size = row_col_size * row_col_size;
	const int degree = (row_col_size - 1) * 3 - 2 * block_side_size + 2;

	p_grd->block_side_size = block_side_size;
	p_grd->row_col_size = row_col_size;
	p_grd->grid_size = grid_size;
	p_grd->square_degree = degree;
	p_grd->squares = NULL;

	struct square **p_cursor = NULL;

	int i = 0, j = 0;
	if ((p_grd->squares =
	     malloc(grid_size * sizeof(struct square))) == NULL) {
		fprintf(stderr, "Memory allocation error.\n");
		exit(EXIT_FAILURE);
	}

	for (i = 0; i < row_col_size; i++) {
		for (j = 0; j < row_col_size; j++) {
			p_grd->squares[i * row_col_size + j].col = j;
			p_grd->squares[i * row_col_size + j].row = i;
			p_grd->squares[i * row_col_size + j].value = 0;
			p_grd->squares[i * row_col_size + j].initially_filled =
			    false;
			p_grd->squares[i * row_col_size + j].neighbours =
			    malloc(degree * sizeof(struct square *));
			if (p_grd->squares[i * row_col_size + j].neighbours ==
			    NULL) {
				fprintf(stderr, "Memory allocation error.\n");
				exit(EXIT_FAILURE);
			}
		}
	}

	/* Add the list of neighbours to each square */
	for (i = 0; i < grid_size; i++) {
		/* p_grd->squares[i]: the square to which to add neighbours */
		p_cursor = p_grd->squares[i].neighbours;
		for (j = 0; j < grid_size; j++) {
			/* p_grd->squares[j]: the potential neighbour */
			if (j != i
			    && are_neighbours(p_grd, &p_grd->squares[i],
					      &p_grd->squares[j])) {
				/* There is no need to test if there are more neighbours than the length of the neighbours "array" since it has already been properly sized with malloc. */
				*(p_cursor++) = p_grd->squares + j;
			}
		}
	}
}

/**
 * \fn static bool are_neighbours(struct grid *p_grd, struct square *p_s1, struct square *p_s2)
 * \brief Check whether two squares belong to the same row, column or 3x3 block.
 * 
 * \param p_grd Pointer to a grid previously initialised using init_grid or init_grid_from_file.
 * \param p_s1 Pointer to the first square.
 * \param p_s1 Pointer to the second square.
 * \return Boolean indicating whether both squares are neighbours.
 */
static bool are_neighbours(struct grid *p_grd, struct square *p_s1,
			   struct square *p_s2)
{
	if (p_s1->col == p_s2->col || p_s1->row == p_s2->row
	    || get_block(p_grd, p_s1) == get_block(p_grd, p_s2))
		return 1;
	else
		return 0;
}

/**
 * \fn void free_grid(struct grid *p_grd)
 * \brief Free a grid that was previously initialised by init_grid or init_grid_from_file.
 * 
 * \param p_grd Pointer to the initialised grid to be freed.
 */
void free_grid(struct grid *p_grd)
{
	int i = 0;
	for (i = 0; i < p_grd->grid_size; i++) {
		free(p_grd->squares[i].neighbours);
	}
	free(p_grd->squares);
}

/**
 * \fn bool init_grid_from_file(struct grid *p_grd, FILE *fp)
 * \brief Initialise a grid from a FILE*
 * 
 * \param p_grd Pointer to an empty struct grid, to be allocated. It will need to be freed after use with free_grid.
 * \param fp Stream from which to read grid values. The values in each column must be separated by a space. Each row must be on its own line.
 * \return false if an error has happened reading the file and the grid has not been initialised, true otherwise.
 */
bool init_grid_from_file(struct grid *p_grd, FILE *fp)
{
	char *line = NULL;
	char *nb_s = NULL;
	int row_col_size = 0;
	int block_side_size = 0;
	int i = 0, j = 0;
	int nb_i = 0;
	int line_len = 0;
	/* get row_col_size from the first line of the stream */
	line_len = extract_line(&line, fp);
	if (line_len == EOF) {
		return false;	/* file is empty! */
	} else {
		if (strtok(line, " \t\n") != NULL)	/* no need to store the result */
			row_col_size++;
		else
			return false;
		while (strtok(NULL, " \t\n") != NULL) {
			row_col_size++;
		}
	}
	free(line);
	/* rewind file */
	rewind(fp);

	/* create grid */
	block_side_size = sqrt(row_col_size);
	if (row_col_size != block_side_size * block_side_size)
		return false;	/* if row_col_size is not a square number (i.e. not a "perfect square") */

	init_grid(p_grd, block_side_size);
	for (i = 0; i < p_grd->row_col_size; i++) {	/* i is the row index in the grid */
		if (extract_line(&line, fp) != EOF
		    && (nb_s = strtok(line, " \t\n")) != NULL) {
			nb_i = atoi(nb_s);
			p_grd->squares[i * p_grd->row_col_size].value =
			    (nb_i >= 0
			     && nb_i <= p_grd->row_col_size) ? nb_i : 0;
			for (j = 1; j < p_grd->row_col_size; j++) {	/* j is the column index in the grid */
				if ((nb_s = strtok(NULL, " \t\n")) != NULL) {
					nb_i = atoi(nb_s);
					p_grd->squares[i * p_grd->row_col_size +
						       j].value = (nb_i >= 0
								   && nb_i <=
								   p_grd->row_col_size)
					    ? nb_i : 0;
				}
			}
			free(line);
		}
	}
	return true;
}

/**
 * \fn void print_grid(struct grid *p_grd, FILE *dest)
 * \brief Print a grid to dest, in a stylised manner.
 * 
 * \param p_grd Pointer to the grid to print.
 * \param dest Stream to which the grid will be printed.
 */
void print_grid(struct grid *p_grd, FILE *dest)
{
	/*
	   ┌───┬─┬─┬─┬─┬─┬─┬─┬─┐
	   │ 1 │
	   ├───┼
	 */
	int i = 0, j = 0;
	fputs("┌", dest);
	for (i = 0; i < p_grd->row_col_size - 1; i++)
		fputs("───┬", dest);
	fputs("───┐\n", dest);
	for (i = 0; i < p_grd->row_col_size; i++) {
		for (j = 0; j < p_grd->row_col_size; j++) {
			if (p_grd->squares[i * p_grd->row_col_size + j].value) {
				fprintf(dest, "│ %d ",
					p_grd->squares[i * p_grd->row_col_size +
						       j].value);
			} else {
				fputs("│   ", dest);
			}
		}
		fputs("│\n", dest);
		if (i < p_grd->row_col_size - 1) {
			fputs("├", dest);
			for (j = 0; j < p_grd->row_col_size - 1; j++) {
				fputs("───┼", dest);
			}
			fputs("───┤\n", dest);
		} else {
			fputs("└", dest);
			for (j = 0; j < p_grd->row_col_size - 1; j++) {
				fputs("───┴", dest);
			}
			fputs("───┘\n", dest);
		}
	}
}

/**
 * \fn void export_grid(struct grid *p_grd, FILE *dest)
 * \brief Export a grid to dest, in a form that can be processed by init_grid_from_file.
 * 
 * \param p_grd Pointer to the grid to export.
 * \param dest Stream to which the grid will be exported.
 */
void export_grid(struct grid *p_grd, FILE *dest)
{
	int i = 0, j = 0;
	for (i = 0; i < p_grd->row_col_size; i++) {
		for (j = 0; j < p_grd->row_col_size; j++) {
			fprintf(dest, "%d ",
				p_grd->squares[i * p_grd->row_col_size +
					       j].value);
		}
		fputs("\n", dest);
	}
}

/**
 * \fn struct grid copy_grid(const struct grid *src)
 * \brief Get a copy of a grid.
 * 
 * \param src The source grid.
 * \return The destination grid (the copy).
 */
struct grid copy_grid(const struct grid *src)
{
	struct grid dst;
	init_grid(&dst, src->block_side_size);
	for (int i = 0; i < dst.block_side_size; i++) {
		dst.squares[i].initially_filled =
		    src->squares[i].initially_filled;
		dst.squares[i].value = src->squares[i].value;
	}
	return dst;
}
