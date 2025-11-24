/**
 * \file libsudoku_utils.c
 * \brief General standalone functions used by the project
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 */

#include <stdio.h>
#include <stdlib.h>

#include "libsudoku_types.h"

#define EXTRACT_LINE_BUFSIZE 100

/**
 * \fn int extract_line(char **buf, FILE *fp)
 * \brief Allocate memory for the current line in stream fp and puts the memory block address in buf
 * 
 * \param buf Pointer to an unallocated array of char which will be used as a malloc-allocated buffer.
 * \param fp File from which to extract the character string.
 * \return The length of the line, or EOF if end of file.
 */
int extract_line(char **buf, FILE *fp)
{
	int n = EXTRACT_LINE_BUFSIZE;
	int i = 0;
	if ((*buf = malloc(n * sizeof(char))) == NULL) {
		fprintf(stderr, "Malloc error\n");
		exit(EXIT_FAILURE);
	}
	char *tmp;		/* used as temporary buffer for realloc */
	char c;
	while ((c = fgetc(fp)) != '\n' && c != EOF) {
		if (i + 1 >= n) {	/* i+1 to leave space for '\0' */
			n += EXTRACT_LINE_BUFSIZE;
			tmp = realloc(*buf, n * sizeof(char));
			if (tmp == NULL) {
				free(*buf);
				fprintf(stderr, "Realloc error\n");
				exit(EXIT_FAILURE);
			}
			*buf = tmp;
		}
		(*buf)[i++] = c;
	}

	if (c == '\n') {
		if (i + 1 >= n) {
			n += EXTRACT_LINE_BUFSIZE;
			tmp = realloc(*buf, n * sizeof(char));
			if (tmp == NULL) {
				free(*buf);
				fprintf(stderr, "Realloc error\n");
				exit(EXIT_FAILURE);
			}
			*buf = tmp;
		}
		(*buf)[i++] = '\n';
	}
	(*buf)[i] = '\0';

	if (c == EOF && i == 0) {	/* the file has been parsed entirely */
		free(*buf);
		*buf = NULL;
		return EOF;
	}

	/* free unused bytes */
	tmp = realloc(*buf, (i + 1) * sizeof(char));
	if (tmp == NULL) {
		free(*buf);
		fprintf(stderr, "Realloc error\n");
		exit(EXIT_FAILURE);
	}
	*buf = tmp;

	return i;
}
