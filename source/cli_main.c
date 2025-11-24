/**
 * \file cli_main.c
 * \brief Command line interface.
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <getopt.h>
#include "libsudoku.h"
#include <ctype.h> /* for isprint (debug) */

#define printable(ch) (isprint((unsigned char)ch) ? ch : '#')

#define BLOCKSIDESIZ 3

static void display_help(char *prg_name);
static void process_solve(struct grid *p_grd, char *s_str, char *o_str);
static void process_create(struct grid *p_grd, char *l_str, char *o_str);

/**
 * \fn static void display_help(char *prg_name)
 * \brief Display help for the CLI.
 *
 * \param prg_name Name of the binary, for formatting.
 */
static void display_help(char *prg_name)
{
	printf("Usage: %s [options]\n\n"
		   "Main options:\n"
		   "-s <input>     Solve the grid in <input> file\n"
		   "-c             Create a grid\n"
		   "-o <output>    Specify file <output> as output. Otherwise stdout is used. Can only be used in conjuction with -s or -c\n\n"
		   "Options to be used with -c:\n"
		   "-l <number>    Select <number> (in range 0-3) as difficulty level for the generated grid. Default is 0\n\n"
		   "Examples:\n"
		   "'%s -s input.txt -o output.txt'    Solve the grid stored in input.txt and put the result in output.txt\n"
		   "'%s -c -o output.txt'              Create a 9x9 sudoku grid with default difficulty level and store it in output.txt\n",
		   prg_name, prg_name, prg_name);
}

/**
 * \fn static void process_solve(struct grid *p_grd, char *s_str, char *o_str)
 * \brief Process solve action.
 *
 * \param p_grd Pointer to an uninitialised grid.
 * \param s_str The argument of the -s option.
 * \param o_str The argument of the -o option.
 */
static void process_solve(struct grid *p_grd, char *s_str, char *o_str)
{
	FILE *fp_in;
	FILE *fp_out = stdout;
	if ((fp_in = fopen(s_str, "r")) == NULL)
	{
		fprintf(stderr, "Error opening the input file\n");
		exit(EXIT_FAILURE);
	}

	if (!init_grid_from_file(p_grd, fp_in))
	{
		fprintf(stderr, "Wrong structure for input file\n");
		exit(EXIT_FAILURE);
	}
	if (o_str != NULL && (fp_out = fopen(o_str, "w")) == NULL)
	{
		fprintf(stderr, "Error opening the output file\n");
		exit(EXIT_FAILURE);
	}
	if (backtracking(p_grd))
	{ /* the grid has been solved */
		if (o_str != NULL)
			export_grid(p_grd, fp_out);
		else
			print_grid(p_grd, fp_out);
	}
	else
	{
		/* the grid cannot be solved, thus it hasn't been solved ;) */
		fprintf(stderr, "Unsolvable grid!\n");
	}
	free_grid(p_grd);
}

/**
 * \fn static void process_create(struct grid *p_grd, char *n_str, char *l_str, char *o_str)
 * \brief Process create action.
 *
 * \param p_grd Pointer to an uninitialised grid.
 * \param l_str The argument of the -l option: difficulty level.
 * \param o_str The argument of the -o option: output file filename. If NULL, stdout will be used.
 */
static void process_create(struct grid *p_grd, char *l_str, char *o_str)
{
	int difficulty_level = l_str != NULL ? atoi(l_str) : 0;
	int block_side_size = 3;
	FILE *fp_out = stdout;

	if (difficulty_level < 0 || difficulty_level > 3)
	{
		fprintf(stderr,
				"Invalid difficulty level. It must be in range 0-3.\n");
		exit(EXIT_FAILURE);
	}
	init_grid(p_grd, block_side_size);
	create_grid(p_grd, difficulty_level);

	if (o_str != NULL && (fp_out = fopen(o_str, "w")) == NULL)
	{
		fprintf(stderr, "Error opening the output file\n");
		exit(EXIT_FAILURE);
	}
	if (o_str != NULL)
		export_grid(p_grd, fp_out);
	else
		print_grid(p_grd, fp_out);
	free_grid(p_grd);
}

int main(int argc, char *argv[])
{
	int opt;
	bool c_found = false;
	char *s_str = NULL;
	char *o_str = NULL;
	char *l_str = NULL;

	struct grid grd;

	if (argc == 1)
	{
		printf("SUDOKU CLI (version 1): terminal client for libsudoku\n"
			   "For both libsudoku and SUDOKU:\n\t"
			   "Copyright 2025 Alexis Lamotte & Victor Oudin\n"
			   "This is free software; see the source for copying conditions.\n"
			   "Type '%s -h' for a list of available options.\n",
			   argv[0]);
		return EXIT_SUCCESS;
	}

	while ((opt = getopt(argc, argv, ":s:o:l:hc")) != -1)
	{
		if (opt == ':')
			printf("sudoku-cli: option requires an argument -- '%c'\n",
				   printable(optopt));
		else if (opt == '?')
			printf("sudoku-cli: invalid option -- '%c'\n",
				   printable(optopt));
		if (opt == ':' || opt == '?')
		{
			printf("Type '%s -h' for a list of available options.\n",
				   argv[0]);
			return EXIT_FAILURE;
		}

		switch (opt)
		{
		case 'h':
			display_help(argv[0]);
			return EXIT_SUCCESS;
		case 'c':
			c_found = true;
			break;
		case 's':
			s_str = optarg;
			break;
		case 'o':
			o_str = optarg;
			break;
		case 'l':
			l_str = optarg;
			break;
		}
	}

	if (c_found && s_str != NULL)
	{
		printf("sudoku-cli: incompatible options -- 'c' and 's'\n"
			   "Type '%s -h' for a list of available options.\n",
			   argv[0]);
		return EXIT_FAILURE;
	}
	if (!c_found && l_str != NULL)
	{
		printf("sudoku-cli: incompatible options -- 'l' can only be used with 'c'\n"
			   "Type '%s -h' for a list of available options.\n",
			   argv[0]);
		return EXIT_FAILURE;
	}

	if (c_found)
	{
		/* CREATE GRID */
		process_create(&grd, l_str, o_str);
	}
	else if (s_str != NULL)
	{
		/* SOLVE GRID */
		process_solve(&grd, s_str, o_str);
	}

	return EXIT_SUCCESS;
}
