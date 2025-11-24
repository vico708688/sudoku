/**
 * \file libsudoku_backtracking.c
 * \brief Backtracking algorithm to solve a grid.
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

#include "libsudoku_backtracking.h"

#define BACKTRACKING_TIMEOUT 30

struct square_wrapper {
	int nb_possibilities;
	struct square *p_s;
};

static int init_backtracking(struct grid *p_grd,
			     struct square_wrapper **p_unknown_squares);
static bool backtracking_solve(struct grid *p_grd,
			       struct square_wrapper *unknown_squares,
			       int index, int unknown_squares_len,
			       time_t start_time, time_t timeout);
static int get_nb_possibilities(struct grid *p_grd, struct square *p_s);
static int compare_square_wrappers(const void *p1, const void *p2);
static bool backtracking_is_value_possible(struct grid *p_grd,
					   struct square *p_s, int value);

/**
 * \fn bool backtracking(struct grid *p_grd)
 * \brief Solve a partially empty sudoku grid using the backtracking algorithm
 * 
 * \param[in,out] p_grd Pointer to the grid to solve. The grid must be initialised.
 * \return true if the grid could be solved using this algorithm, false otherwise.
 */
bool backtracking(struct grid *p_grd)
{
	struct square_wrapper *unknown_squares = NULL;
	int unknown_squares_len = init_backtracking(p_grd, &unknown_squares);
	int i = 0;
	backtracking_solve(p_grd, unknown_squares, 0, unknown_squares_len,
			   time(NULL), BACKTRACKING_TIMEOUT);
	free(unknown_squares);
	for (i = 0; i < p_grd->grid_size; i++) {
		if (p_grd->squares[i].value == 0) {
			return false;
		}
	}
	return true;
}

/**
 * \fn static int init_backtracking(struct grid *p_grd, struct square_wrapper **p_unknown_squares)
 * \brief Initialise the backtracking algorithm by allocating an "unknown_squares" array
 * 
 * The unknown_squares array will contain wrappers to squares that associate a square and the number of possibilities for its value,
 * taking into account the other squares in the grid. The unknown_squares array is sorted from the highest to the lowest number of possibilities.
 * 
 * \param p_grd Pointer to the grid.
 * \param p_unknown_squares Pointer to a NULL pointer that will represent an array of square_wrapper elements.
 * \return The length of the unknown_squares array.
 */
static int init_backtracking(struct grid *p_grd,
			     struct square_wrapper **p_unknown_squares)
{
	*p_unknown_squares = NULL;	/* dynamically-allocated "array" of square wrappers */
	struct square_wrapper *p_square = NULL;	/* to parse unknown_squares using pointer arithmetic */
	int i = 0;
	int unknown_squares_len = 0;

	/* count empty squares in initialised grid */
	for (i = 0; i < p_grd->grid_size; i++) {
		if (p_grd->squares[i].value == 0) {
			unknown_squares_len++;
		}
	}

	/* add empty squares to unknown_squares */
	if ((*p_unknown_squares =
	     malloc(unknown_squares_len * sizeof(struct square_wrapper))) ==
	    NULL) {
		fprintf(stderr, "Memory allocation error.\n");
		exit(EXIT_FAILURE);
	}
	p_square = *p_unknown_squares;	/* contains the address of the first element of unknown_squares */
	for (i = 0; i < p_grd->grid_size; i++) {
		if (p_grd->squares[i].value == 0) {
			p_square->nb_possibilities =
			    get_nb_possibilities(p_grd, &(p_grd->squares[i]));
			p_square->p_s = &(p_grd->squares[i]);
			p_square++;
		}
	}

	/* unknown_squares now contains pointers to every blank square (through wrapper) in the grid */

	/* sort unknown_squares from the squares with the least nb of possibilities to the ones with the most */
	qsort(*p_unknown_squares, unknown_squares_len,
	      sizeof(struct square_wrapper), compare_square_wrappers);
	return unknown_squares_len;
}

/**
 * \fn static bool backtracking_solve(struct grid *p_grd, struct square_wrapper *unknown_squares, int index, int unknown_squares_len, time_t start_time, time_t timeout)
 * \brief Recursive function that solves a grid through an unknown_squares array, after backtracking has been initialised.
 * 
 * \param p_grd Pointer to the grid.
 * \param unknown_squares Array of wrappers to squares that associate a square and the number of possibilities for its value.
 * \param index The index in unknown_squares of the square currently being processed.
 * \param unknown_squares_len Length of the unknown_squares array
 * \param start_time Start time for the counter
 * \param timeout Number of seconds after start_time after which the function will be exited even if no solution has been found.
 * \return true if the algorithm could solve the grid, false otherwise (in recursive calls, false means that there is a need to go back - "backtrack")
 */
static bool backtracking_solve(struct grid *p_grd,
			       struct square_wrapper *unknown_squares,
			       int index, int unknown_squares_len,
			       time_t start_time, time_t timeout)
{
	if (index == unknown_squares_len)
		return true;
	int i = 0;
	if (time(NULL) - start_time >= timeout) {
		return false;
	}

	for (i = 1; i <= p_grd->row_col_size; i++) {
		if (backtracking_is_value_possible
		    (p_grd, unknown_squares[index].p_s, i)) {
			/* i is a valid value for square pointed by unknown_squares[index].p_s */
			unknown_squares[index].p_s->value = i;
			unknown_squares[index].p_s->initially_filled = true;

			/* process the next square */
			if (backtracking_solve
			    (p_grd, unknown_squares, index + 1,
			     unknown_squares_len, start_time, timeout))
				return true;
			/* prepare to backtrack */
			unknown_squares[index].p_s->value = 0;
			unknown_squares[index].p_s->initially_filled = false;
		}
	}
	/* backtrack */
	return false;
}

/**
 * \fn static int get_nb_possibilities(struct grid *p_grd, struct square *p_s)
 * \brief Get the number of possibilities for the value of a square in the grid.
 * 
 * \param p_grd Pointer to the grid.
 * \param p_s Pointer to the square.
 * \return Number of possibilities for the value of *p_s in *p_grd.
 */
static int get_nb_possibilities(struct grid *p_grd, struct square *p_s)
{
	int i = 0;
	int nb_possibilities = 0;
	for (i = 1; i <= p_grd->row_col_size; i++) {
		if (backtracking_is_value_possible(p_grd, p_s, i)) {
			nb_possibilities++;
		}
	}
	return nb_possibilities;
}

/**
 * \fn static int compare_square_wrappers(const void *p1, const void *p2)
 * \brief Compare square wrappers by numbers of possibilities. Is used with qsort to sort unknown_squares in init_backtracking.
 * 
 * \param p1 Pointer to the first square wrapper.
 * \param p2 Pointer to the second square wrapper.
 * \return integer < 0 if the number of possibilities for p1 is lower than the one for p2; > 0 if higher; = 0 if the numbers of possibilities are the same.
 */
static int compare_square_wrappers(const void *p1, const void *p2)
{
	return ((const struct square_wrapper *)p1)->nb_possibilities -
	    ((const struct square_wrapper *)p2)->nb_possibilities;
}

/**
 * \fn static bool backtracking_is_value_possible(struct grid *p_grd, struct square *p_s, int value)
 * \brief Check whether a value can be assigned to a square.
 * 
 * \param p_grd Pointer to the grid.
 * \param p_s Pointer to the square.
 * \param value Value to be checked.
 * \return true if the value is legit, false otherwise.
 */
static bool backtracking_is_value_possible(struct grid *p_grd,
					   struct square *p_s, int value)
{
	if (value <= 0 || value > p_grd->row_col_size)
		return false;

	int *values_in_neighbours = NULL;	/* values seen in neighbours of s */
	const int values_in_neighbours_len = p_grd->row_col_size + 1;
	int current_neighbour_value = 0;
	int i = 0;
	bool value_detected = false;

	if ((values_in_neighbours =
	     calloc(values_in_neighbours_len, sizeof(int))) == NULL) {
		fprintf(stderr, "Calloc error.");
		exit(EXIT_FAILURE);
	}

	for (i = 0; i < p_grd->square_degree; i++) {
		current_neighbour_value = p_s->neighbours[i]->value;
		if (current_neighbour_value >= 0
		    && current_neighbour_value < values_in_neighbours_len)
			values_in_neighbours[current_neighbour_value]++;
	}

	value_detected = values_in_neighbours[value];
	free(values_in_neighbours);
	return !value_detected;	/* return true if the value hasn't been detected among neighbours, false otherwise */
}
