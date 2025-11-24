/**
 * \file libsudoku_create.c
 * \brief Functions to create a grid.
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#include "libsudoku_create.h"
#include "libsudoku_utils.h"

static int generate_grid(struct grid *p_grd, int nb_values);
static bool nb_in_neighbourhood(struct grid *p_grd, struct square *cell,
				int value);
static void shuffle(int *arr, int len);
static int *select_random_indexes(int len, int n);
static bool remove_values(struct grid *p_grd, int nb_to_remove);

/**
 * \fn static void shuffle(int *arr, int len)
 * \brief Shuffle len elements from an array arr
 *
 * \param arr Pointer to the array to shuffle.
 * \param len Number of elements to shuffle.
 */
static void shuffle(int *arr, int len)
{
	for (int i = len - 1; i > 0; i--) {
		int j = rand() % (i + 1);
		int tmp = arr[i];
		arr[i] = arr[j];
		arr[j] = tmp;
	}
}

/**
 * \fn static int *select_random_indexes(int len, int n)
 * \brief Select n indexes from an array of length len.
 *
 * \param len Total number of indexes.
 * \param n Number of indexes to select.
 * \return Array of n random indexes
 */
static int *select_random_indexes(int len, int n)
{
	if (n > len) {
		fprintf(stderr,
			"Error: n is greater than the length of the array.\n");
		exit(EXIT_FAILURE);
	}

	int *list_indexes;
	if ((list_indexes = malloc(len * sizeof(int))) == NULL) {
		fprintf(stderr, "Memory allocation error.\n");
		exit(EXIT_FAILURE);
	}

	for (int i = 0; i < len; i++) {
		list_indexes[i] = i;
	}

	shuffle(list_indexes, len);

	int *selected;
	if ((selected = malloc(n * sizeof(int))) == NULL) {
		fprintf(stderr, "Memory allocation error.\n");
		exit(EXIT_FAILURE);
	}

	for (int i = 0; i < n; i++) {
		selected[i] = list_indexes[i];
	}

	free(list_indexes);

	return selected;
}

/**
 * \fn static int generate_grid(struct grid *p_grd, int nb_values)
 * \brief
 *
 * \param p_grd Pointer to an already initialised grid (but empty).
 * \param nb_values Number of values to be used to initialise the generation algorithm.
 * \return true if the grid could be generated successfully, false otherwise.
 */
static int generate_grid(struct grid *p_grd, int nb_values)
{
	/* clean the grid (necessary when using regenerating the grid) */
	for (int i = 0; i < p_grd->grid_size; i++) {
		p_grd->squares[i].initially_filled = false;
		p_grd->squares[i].value = 0;
	}

	/* seed the random number generator (can change every ms) */
	struct timespec ts;
#ifndef CLOCK_REALTIME
#define CLOCK_REALTIME 0
#endif
	clock_gettime(CLOCK_REALTIME, &ts);
	srand(ts.tv_nsec ^ ts.tv_sec);

	int *indexes_selected =
	    select_random_indexes(p_grd->grid_size, nb_values);

	/* fill nb_values random squares with random values */
	/* ensure that no two squares in the same neighbourhood have the same value */

	for (int k = 0; k < nb_values; k++) {
		int index = indexes_selected[k];
		/* assign a random value to the square at index */

		p_grd->squares[index].value = rand() % p_grd->row_col_size + 1;
		p_grd->squares[index].initially_filled = true;

		while (nb_in_neighbourhood(p_grd, &(p_grd->squares[index]),
					   p_grd->squares[index].value)) {
			p_grd->squares[index].value =
			    rand() % p_grd->row_col_size + 1;
		}
	}
	free(indexes_selected);

	return backtracking(p_grd);	/* fill the grid completely */
}

/**
 * \fn void create_grid(struct grid *p_grd)
 * \brief Create a random grid that has a unique solution.
 *
 * \param p_grd Pointer to an already initialised grid (using init_grid or init_grid_from_file)
 * \param difficulty_level Difficulty level (in range 0-3, 0 being the easiest).
 */
void create_grid(struct grid *p_grd, int difficulty_level)
{
	int nb_initial_values = 20;
	int nb_to_remove;

	switch (difficulty_level) {
	case 0:		/* easy */
		nb_to_remove = p_grd->grid_size * 0.3;
		break;
	case 1:		/* medium */
		nb_to_remove = p_grd->grid_size * 0.4;
		break;
	case 2:		/* hard */
		nb_to_remove = p_grd->grid_size * 0.6;
		break;
	case 3:		/* very hard */
		nb_to_remove = p_grd->grid_size * 0.7;
		break;
	default:
		break;
	}

	/* generate a full grid (without blanks) */
	while (generate_grid(p_grd, nb_initial_values) == 0) {
		printf("Regenerating grid...\n");
	}			/* try again until a valid grid is generated */
	printf("Grid generated!\n");

	/* remove some values from that grid to create the puzzle, ensuring it can still be solved */
	if (!remove_values(p_grd, nb_to_remove)) {
		create_grid(p_grd, difficulty_level);
	}
}

/**
 * \fn static bool remove_values(struct grid *p_grd, int nb_to_remove)
 * \brief Remove values from a full grid, to leave blanks for the player to complete, ensuring the grid can still be solved.
 *
 * \param p_grd Pointer to an already initialised grid (using init_grid or init_grid_from_file)
 * \param nb_to_remove Number of squares to clear.
 * \return Boolean indicating if the removal worked within 1s per square to remove.
 */
static bool remove_values(struct grid *p_grd, int nb_to_remove)
{
	int nb_removed = 0;
	long start;

	start = clock();

	while (nb_removed < nb_to_remove) {
		int index = rand() % p_grd->grid_size;

		if (clock() - start > CLOCKS_PER_SEC * 1) {
			printf("Stopping removal after 1 seconds...\n");
			return false;
		}

		while (p_grd->squares[index].value == 0) {
			index = rand() % p_grd->grid_size;
		}

		/* remove the value at index and check that the grid still has a unique solution */
		int previous_value = p_grd->squares[index].value;
		p_grd->squares[index].value = 0;
		p_grd->squares[index].initially_filled = false;

		/* make a copy of the grid */
		struct grid tmp = copy_grid(p_grd);
		int nb_solutions = backtracking(&tmp);
		free_grid(&tmp);

		if (nb_solutions == 1) {
			nb_removed++;
		} else {
			// Restore previous value
			p_grd->squares[index].value = previous_value;
			p_grd->squares[index].initially_filled = true;
		}
	}
	return true;
}

/**
 * \fn static bool nb_in_neighbourhood(struct grid *p_grd, struct square *cell, int value)
 * \brief Count the number of occurence of the value 'value' in the neighbourhood of the cell 'cell'
 *
 * \param p_grd Pointer to an already initialised grid (using init_grid or init_grid_from_file)
 * \param cell Pointer to the cell to check
 * \param value Value to test
 * \return Number of occurence of the value 'value' in the neighbourhood of the cell 'cell'
 */
static bool nb_in_neighbourhood(struct grid *p_grd, struct square *cell,
				int value)
{
	struct square **neighbours = cell->neighbours;

	int nb_value_seen = 0;

	for (int index = 0; index < p_grd->square_degree; index++) {
		struct square *neighbour = neighbours[index];

		if (neighbour->value == value) {
			nb_value_seen++;
		}
	}

	return nb_value_seen;
}
