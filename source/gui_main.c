/**
 * \file gui_main.c
 * \brief Graphical user interface main functions.
 * \author Alexis Lamotte & Victor Oudin
 * \version 1.0
 * \date October 2025
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include <limits.h>
#include <time.h>
#include <ctype.h>

#include <SDL.h>

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SDL_RENDERER_IMPLEMENTATION
#include "nuklear.h"
#include "nuklear_sdl_renderer.h"

#include "libsudoku.h"
#include "gui_utils.h"
#include "libsudoku_create.h"

#define CELL_W 50
#define CELL_H 50
#define GRIDLEN 81

enum bold_square_sides
{
	BOLD_TOP = 1,
	BOLD_BOTTOM = 2,
	BOLD_LEFT = 4,
	BOLD_RIGHT = 8
};

static nk_bool square_widget_detect_mouse(nk_flags *state, struct nk_input *in,
										  struct nk_rect bounds, int index);
static void square_widget_draw(struct nk_command_buffer *out, nk_flags state,
							   struct nk_rect bounds, int index,
							   const char *text, int text_len,
							   const struct nk_user_font *font,
							   enum bold_square_sides bold);
static nk_bool square_widget(struct nk_context *ctx,
							 enum bold_square_sides bold_sides, int index,
							 struct nk_font *gridfont);
static void sudoku_window(struct nk_context *ctx, struct nk_font *gridfont);
static void file_window(struct nk_context *ctx);

/* globals */
char filenamebuf[256];
char square_values[GRIDLEN][16];
int square_colours[GRIDLEN] = {0};
bool square_disabled[GRIDLEN] = {false};

nk_bool game_assistant_active = nk_true;
nk_bool visual_assistant_active = nk_true;

/* For libsudoku */
struct grid grd;

/*
 * THE WINDOWS
 */

/**
 * \fn static void sudoku_window(struct nk_context *ctx, struct nk_font *gridfont)
 * \brief Function to draw the "Sudoku" window (the one with the grid).
 *
 * \param ctx Nuklear context.
 * \param gridfont The font to be used in the grid (the same as the rest of the UI, but with a larger font size).
 */
static void sudoku_window(struct nk_context *ctx, struct nk_font *gridfont)
{
	if (nk_begin(ctx, "Sudoku",
				 nk_rect(50, 50, CELL_W * 9 + CELL_W / 2, CELL_H * 10 + 65),
				 NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_MINIMIZABLE |
					 NK_WINDOW_TITLE))
	{
		enum bold_square_sides flags = 0;
		struct nk_vec2 former_window_spacing =
			ctx->style.window.spacing;
		ctx->style.window.spacing = nk_vec2(0, 0);
		nk_layout_row_static(ctx, 50, 50, 9);
		for (int i = 0; i < GRIDLEN; i++)
		{
			if (i % 9 != 0 && i % 3 == 0) /* every 3 columns (except the 1st column) */
				flags |= BOLD_LEFT;
			if (i / 9 != 0 && (i / 9) % 3 == 0) /* every 3 rows (except the 1st row) */
				flags |= BOLD_TOP;
			square_widget(ctx, flags, i, gridfont);
			flags = 0;
		}
		ctx->style.window.spacing = former_window_spacing;
		nk_layout_row_dynamic(ctx, 18, 1);
		nk_spacer(ctx);
		nk_label(ctx, "Left-click on a square to enter a value.",
				 NK_LEFT);
		nk_label(ctx, "Right-click on a square to block its value.",
				 NK_LEFT);
	}
	nk_end(ctx);
}

/**
 * \fn static void file_window(struct nk_context *ctx)
 * \brief Function to draw the "File operations" window.
 *
 * \param ctx Nuklear context.
 */
static void file_window(struct nk_context *ctx)
{
	static char status[256] = " ";
	if (nk_begin(ctx, "File operations", nk_rect(100 + CELL_W * 10, 50, 300, 200),
				 NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE |
					 NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE))
	{
		/* content */
		nk_layout_row_dynamic(ctx, 20, 1);
		nk_label(ctx, "Path to grid file:", NK_LEFT);
		nk_layout_row_dynamic(ctx, 30, 1);
		nk_edit_string_zero_terminated(ctx,
									   NK_EDIT_BOX |
										   NK_EDIT_AUTO_SELECT,
									   filenamebuf,
									   sizeof filenamebuf,
									   nk_filter_default);
		nk_spacer(ctx);
		nk_layout_row_dynamic(ctx, 25, 2);
		if (nk_button_label(ctx, "Load"))
		{
			/* load file */
			FILE *fp = fopen(filenamebuf, "r");
			if (fp != NULL)
			{
				init_grid_from_file(&grd, fp);
				fill_gui_from_grid(&grd, square_values);
				free_grid(&grd);
				fclose(fp);
				for (int i = 0; i < GRIDLEN; i++)
				{
					square_disabled[i] =
						square_values[i][0] ==
								'0'
							? false
							: true;
				}
				strcpy(status,
					   "Status: file loaded successfully!");
			}
			else
			{
				strcpy(status,
					   "Status: impossible to load file!");
			}
		}
		if (nk_button_label(ctx, "Save"))
		{
			/* save file */
			FILE *fp = fopen(filenamebuf, "w");
			if (fp != NULL)
			{
				init_grid(&grd, 3);
				fill_grid_from_gui(&grd, square_values);
				export_grid(&grd, fp);
				free_grid(&grd);
				fclose(fp);
				strcpy(status,
					   "Status: file saved successfully!");
			}
			else
			{
				strcpy(status,
					   "Status: impossible to save file!");
			}
		}
		nk_layout_row_dynamic(ctx, 20, 1);
		nk_label(ctx, status, NK_LEFT);
	}
	nk_end(ctx);
}

/**
 * \fn static void actions_window(struct nk_context *ctx)
 * \brief Function to draw the "Actions" window.
 *
 * \param ctx Nuklear context.
 */
static void actions_window(struct nk_context *ctx)
{
	static const char *solving_algos[] =
		{"Backtracking (recommended)", "Simple Solve (fastest)"};
	static int selected_algo_index = 0; /* static so that it is initialised only once */
	static int selected_level = 0;
	static char status[256] = " ";
	bool (*solving_algo)(struct grid *) =
		selected_algo_index == 1 ? &simplesolve : &backtracking;
	if (nk_begin(ctx, "Actions", nk_rect(100 + CELL_W * 10, 280, 530, 360),
				 NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE |
					 NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE))
	{
		nk_layout_row_dynamic(ctx, 200, 2);
		if (nk_group_begin(ctx, "Solve", NK_WINDOW_TITLE | NK_WINDOW_BORDER))
		{
			nk_layout_row_dynamic(ctx, 25, 1);
			nk_label(ctx, "Solving algorithm:", NK_TEXT_LEFT);
			nk_combobox(ctx, solving_algos, 2, &selected_algo_index,
						20, nk_vec2(250, 100));
			nk_spacer(ctx);
			if (nk_button_label(ctx, "Show hint"))
			{
				/* do sth to show only one square */
				init_grid(&grd, 3);
				fill_grid_from_gui(&grd, square_values);
				if (fill_grid_with_hint(&grd, solving_algo))
				{
					fill_gui_from_grid(&grd, square_values);
					strcpy(status,
						   "Status: hint shown successfully (if grid not full)!");
				}
				else
				{
					strcpy(status,
						   "Status: hint couldn't be shown because the grid cannot be solved!");
				}
				free_grid(&grd);
			}
			if (nk_button_label(ctx, "Solve"))
			{
				/* do sth to solve the entire grid using the chosen algorithm */
				init_grid(&grd, 3);
				fill_grid_from_gui(&grd, square_values);
				if (solving_algo(&grd))
				{
					fill_gui_from_grid(&grd, square_values);
					strcpy(status,
						   "Status: grid solved with success!");
				}
				else
				{
					strcpy(status,
						   "Status: grid couldn't be solved!");
				}
				free_grid(&grd);
			}
		}
		nk_group_end(ctx);
		if (nk_group_begin(ctx, "Generate", NK_WINDOW_TITLE | NK_WINDOW_BORDER))
		{
			nk_layout_row_dynamic(ctx, 25, 1);
			nk_property_int(ctx, "Difficulty level", 0,
							&selected_level, 3, 1, 1);
			nk_spacer(ctx);
			if (nk_button_label(ctx, "Generate"))
			{
				/* generate the grid, according the difficulty level */
				init_grid(&grd, 3);
				for (int i = 0; i < GRIDLEN; i++)
				{
					square_disabled[i] = false;
					square_colours[i] = 0; /* becomes 1 when the user types a wrong number in the grid */
				}
				create_grid(&grd, selected_level);
				fill_gui_from_grid(&grd, square_values);
				free_grid(&grd);
				for (int i = 0; i < GRIDLEN; i++)
				{
					square_disabled[i] =
						square_values[i][0] ==
								'0'
							? false
							: true;
				}
				strcpy(status,
					   "Status: grid generated successfully!");
			}
		}
		nk_group_end(ctx);
		nk_layout_row_dynamic(ctx, 25, 1);
		if (nk_checkbox_label(ctx,
							  "Alert when filling a square makes the grid unsolvable (game assistant)",
							  &game_assistant_active))
		{
			for (int i = 0; i < grd.grid_size; i++)
			{
				square_colours[i] = 0;
			}
		}
		if (nk_checkbox_label(ctx, "Visual help", &visual_assistant_active))
		{
			for (int i = 0; i < grd.grid_size; i++)
			{
				square_colours[i] = 0;
			}
		}
		nk_label(ctx, status, NK_LEFT);
	}
	nk_end(ctx);
}

/*
 * WIDGET REPRESENTING A SQUARE/CELL OF THE SUDOKU GRID
 */
/**
 * \fn static nk_bool square_widget_detect_mouse(nk_flags *state, struct nk_input *in, struct nk_rect bounds, int index)
 * \brief Square widget: mouse detection function.
 *
 * \param state Pointer to the state where the current widget state (clicked, hovered, disabled) will be stored.
 * \param in The structure that handles user action (click, moving the mouse, etc.)
 * \param bounds The bounds in which the widget has been drawn.
 * \param index The index (in range 0-80) of the current square in the grid.
 * \return A boolean indicating if the square is currently active.
 */
static nk_bool square_widget_detect_mouse(nk_flags *state, struct nk_input *in,
										  struct nk_rect bounds, int index)
{
	/* ensure a clean starting state before applying new state flags based on current input conditions */
	nk_bool active = nk_false;
	nk_widget_state_reset(state);

	if (in && !square_disabled[index] && nk_input_has_mouse_click_in_rect(in, NK_BUTTON_LEFT, bounds))
	{
		/*left click detection */
		*state = NK_WIDGET_STATE_ACTIVE;
		active = nk_true;
	}
	else if (in && nk_input_is_mouse_click_in_rect(in, NK_BUTTON_RIGHT,
												   bounds))
	{
		/* right click detection */
		square_disabled[index] = !square_disabled[index];
	}
	else if (in && !square_disabled[index] && nk_input_is_mouse_hovering_rect(in, bounds))
	{
		/* mouseover detection */
		*state = NK_WIDGET_STATE_HOVERED;
	}

	return active;
}

/**
 * \fn static void square_widget_draw(struct nk_command_buffer *out, nk_flags state, struct nk_rect bounds, int index, const char *text, int text_len, const struct nk_user_font *font, enum bold_square_sides bold)
 * \brief Square widget: the drawing function
 *
 * \param out The draw command buffer. To know "where" in the window to draw the widget.
 * \param state Pointer to the state where the current state is stored. Will be used to format the square accordingly.
 * \param bounds The bounds in which to draw the widget. To know "how much room" we have.
 * \param index The index (in range 0-80) of the current square in the grid.
 * \param text The text to print.
 * \param text_len The length of the text. So that we can choose to display less characters than strlen(text).
 * \param font The font to use.
 * \param bold Enum that indicates which sides of the square should be made bold in order to print a properly-styled grid.
 */
static void square_widget_draw(struct nk_command_buffer *out, nk_flags state,
							   struct nk_rect bounds, int index,
							   const char *text, int text_len,
							   const struct nk_user_font *font,
							   enum bold_square_sides bold)
{
	/* basic styling */
	if (square_disabled[index])
	{
		nk_fill_rect(out, bounds, 0, nk_rgb(173, 216, 230));
	}
	else if (game_assistant_active && square_colours[index] == 1) /* erroneous square */
		nk_fill_rect(out, bounds, 0, nk_red);
	else if (square_colours[index] == 0) /* normal square */
		nk_fill_rect(out, bounds, 0, nk_white);
	else if (visual_assistant_active)
	{
		if (square_colours[index] == 2)
			nk_fill_rect(out, bounds, 0, nk_rgb(255, 255, 224)); /* pale yellow */
		else if (square_colours[index] == 3)
			nk_fill_rect(out, bounds, 0, nk_rgb(211, 211, 211)); /* pale gray */
	}

	nk_stroke_rect(out, bounds, 0, 1.0, nk_black);

	if (bold & BOLD_LEFT)
		nk_stroke_line(out, bounds.x, bounds.y, bounds.x,
					   bounds.y + bounds.h, 3.0, nk_black);
	if (bold & BOLD_RIGHT)
		nk_stroke_line(out, bounds.x + bounds.w, bounds.y,
					   bounds.x + bounds.w, bounds.y + bounds.h, 3.0,
					   nk_black);
	if (bold & BOLD_TOP)
		nk_stroke_line(out, bounds.x, bounds.y, bounds.x + bounds.w,
					   bounds.y, 3.0, nk_black);
	if (bold & BOLD_BOTTOM)
		nk_stroke_line(out, bounds.x, bounds.y + bounds.h,
					   bounds.x + bounds.w, bounds.y + bounds.h, 3.0,
					   nk_black);

	/* padding */
	bounds.x += 3;
	bounds.y += 3;
	bounds.w -= 3 * 2;
	bounds.h -= 3 * 2;

	if (state == NK_WIDGET_STATE_ACTIVE)
	{
		/* inner border black */
		nk_stroke_rect(out, bounds, 0, 2.0, nk_black);
	}
	else if (state == NK_WIDGET_STATE_HOVERED)
	{
		/* inner border grey */
		nk_stroke_rect(out, bounds, 0, 2.0, nk_rgb(128, 128, 128));
	}

	struct nk_text text_style = {.padding = nk_vec2(0, 0), .background = nk_white, .text = square_disabled[index] ? nk_blue : nk_black};

	if (text != NULL)
	{
		nk_widget_text(out, bounds, text, text_len, &text_style,
					   NK_TEXT_ALIGN_MIDDLE | NK_TEXT_ALIGN_CENTERED,
					   font);
	}
}

/* square/cell widget */

/**
 * \fn static nk_bool square_widget(struct nk_context *ctx, enum bold_square_sides bold_sides, int index, struct nk_font *gridfont)
 * \brief The function to be called in a window to create a square_widget.
 *
 * \param ctx The Nuklear context.
 * \param bold_sides Enum that indicates which sides of the square should be made bold in order to print a properly-styled grid.
 * \param index The index (in range 0-80) of the current square in the grid.
 * \param gridfont The font to be used in the grid.
 * \return A boolean indicating whether the widget is currently selected.
 */
static nk_bool square_widget(struct nk_context *ctx,
							 enum bold_square_sides bold_sides, int index,
							 struct nk_font *gridfont)
{
	enum nk_widget_layout_states widget_state;			   /* the layout state of the widget */
	struct nk_rect bounds;								   /* the rectangle allocated for the widget to be drawn to */
	nk_flags interaction_state = NK_WIDGET_STATE_INACTIVE; /* to know whether the widget is clicked, hovered, or neither of those options */
	nk_bool selected = nk_false;
	struct nk_input *in;
	struct nk_command_buffer *canvas = nk_window_get_canvas(ctx); /* the canvas on which to draw */
	nk_bool value_changed = nk_false;

	struct nk_window *win = ctx->current;
	widget_state = nk_widget(&bounds, ctx);

	if (!widget_state)
		return nk_false; /* widget has invalid layout state, it couldn't have been drawn */
	in = (widget_state == NK_WIDGET_DISABLED || win->layout->flags & NK_WINDOW_ROM) ? 0 : &ctx->input;

	/* interaction handling */
	selected =
		square_widget_detect_mouse(&interaction_state, in, bounds, index);
	if (selected && visual_assistant_active)
	{
		int i;
		/* reset all square colours */
		for (i = 0; i < GRIDLEN; i++)
		{
			if (square_colours[i] != 1)
				square_colours[i] = 0;
		}

		/* highlight all square which are in the same row, column or block */
		int row = index / 9;
		int col = index % 9;
		int box_row_start = (row / 3) * 3;
		int box_col_start = (col / 3) * 3;

		for (i = 0; i < 9; i++)
		{
			if (square_colours[row * 9 + i] != 1) /* do not change erroneous squares */
				square_colours[row * 9 + i] = 3;  /* same row */
			if (square_colours[i * 9 + col] != 1) /* do not change erroneous squares */
				square_colours[i * 9 + col] = 3;  /* same column */
		}
		for (int r = box_row_start; r < box_row_start + 3; r++)
		{
			for (int c = box_col_start; c < box_col_start + 3; c++)
			{
				if (square_colours[r * 9 + c] != 1) /* do not change erroneous squares */
					square_colours[r * 9 + c] = 3;	/* same block */
			}
		}

		/* highlight all squares with the same value as the selected square */
		if (square_values[index][0] != '0')
		{
			for (i = 0; i < GRIDLEN; i++)
			{
				if (square_colours[i] != 1)
				{ /* do not change erroneous squares */
					if (square_values[i][0] ==
						square_values[index][0])
						square_colours[i] = 2;
				}
			}
		}
	}
	if (selected && in && in->keyboard.text_len)
	{
		if (isdigit(in->keyboard.text[0]))
		{
			strncpy(square_values[index], in->keyboard.text, 16);
			value_changed = nk_true;
		}
	}
	if (selected && in && (in->keyboard.keys[NK_KEY_BACKSPACE].clicked || in->keyboard.keys[NK_KEY_DEL].clicked))
	{
		strcpy(square_values[index], "0");
		square_colours[index] = 0;
		value_changed = nk_true;
	}
	if (value_changed && game_assistant_active)
	{
		init_grid(&grd, 3);
		fill_grid_from_gui(&grd, square_values);

		/* ignore any square that has a wrong value if it isn't the square currently selected */
		for (int i = 0; i < grd.grid_size; i++)
		{
			if (square_colours[i] == 1)
				grd.squares[i].value = 0;
		}

		/* check whether the current square with its new value makes an unsolvable grid, or not */
		grd.squares[index].value = 0;

		/* the value of the user is the same as the value of the solution (thanks to unicity !) */
		if (square_values[index][0] - '0' != 0 && grd.squares[index].value !=
													  square_values[index][0] - '0')
		{
			square_colours[index] = 1; /* mark current square as erroneous */
		}
		else
		{
			square_colours[index] = 0;
		}
		free_grid(&grd);
	}
	/* draw function */
	square_widget_draw(canvas, interaction_state, bounds, index,
					   square_values[index][0] ==
							   '0'
						   ? " "
						   : square_values[index],
					   1,
					   &gridfont->handle, bold_sides);
	return selected;
}

int main(int argc, char *argv[])
{
	/* Platform */
	SDL_Window *win;
	SDL_Renderer *renderer;
	int running = 1;
	int flags = 0;
	float font_scale = 1;

	/* GUI */
	struct nk_context *ctx;
	struct nk_colorf bg;

	/* setup for the array keeping track of the values of the squares in the grid */
	int i = 0;
	for (i = 0; i < GRIDLEN; i++)
	{
		strcpy(square_values[i], "0");
	}
	strcpy(filenamebuf, "Type a path...");

	/* SDL setup */
	SDL_SetHint(SDL_HINT_VIDEO_HIGHDPI_DISABLED, "0");

	SDL_Init(SDL_INIT_VIDEO);

	/* query screen width and height */
	SDL_DisplayMode dm;
	if (SDL_GetCurrentDisplayMode(0, &dm) != 0)
	{
		fprintf(stderr, "ERROR\n");
		SDL_Log("Error SDL_GetCurrentDisplayMode %s", SDL_GetError());
		exit(-1);
	}
	int winWidth = dm.w * 0.75;
	int winHeight = dm.h * 0.75;

	win = SDL_CreateWindow("SUDOKU-GUI",
						   SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
						   winWidth, winHeight,
						   SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI |
							   SDL_WINDOW_RESIZABLE);

	if (win == NULL)
	{
		SDL_Log("Error SDL_CreateWindow %s", SDL_GetError());
		exit(-1);
	}

	flags |= SDL_RENDERER_ACCELERATED;
	flags |= SDL_RENDERER_PRESENTVSYNC;

	renderer = SDL_CreateRenderer(win, -1, flags);

	if (renderer == NULL)
	{
		SDL_Log("Error SDL_CreateRenderer %s", SDL_GetError());
		exit(-1);
	}
	/* scale the renderer output for High-DPI displays */
	{
		int render_w, render_h;
		int window_w, window_h;
		float scale_x, scale_y;
		SDL_GetRendererOutputSize(renderer, &render_w, &render_h);
		SDL_GetWindowSize(win, &window_w, &window_h);
		scale_x = (float)(render_w) / (float)(window_w);
		scale_y = (float)(render_h) / (float)(window_h);
		SDL_RenderSetScale(renderer, scale_x, scale_y);
		font_scale = scale_y;
	}

	/* GUI */
	ctx = nk_sdl_init(win, renderer);
	/* Load Fonts: if none of these are loaded a default font will be used  */
	/* Load Cursor: if you uncomment cursor loading please hide the cursor */
	struct nk_font *gridfont;
	{
		struct nk_font_atlas *atlas;
		struct nk_font_config config = nk_font_config(0);
		struct nk_font *font;

		/* set up the font atlas and add desired font; note that font sizes are
		 * multiplied by font_scale to produce better results at higher DPIs */
		nk_sdl_font_stash_begin(&atlas);
		font =
			nk_font_atlas_add_default(atlas, 13 * font_scale, &config);
		gridfont =
			nk_font_atlas_add_default(atlas, 20 * font_scale, &config);
		nk_sdl_font_stash_end();

		/* this hack makes the font appear to be scaled down to the desired
		 * size and is only necessary when font_scale > 1 */
		font->handle.height /= font_scale;
		gridfont->handle.height /= font_scale;
		nk_style_set_font(ctx, &font->handle);
	}

	bg.r = 0.8f, bg.g = 0.9f, bg.b = 0.8f, bg.a = 1.0f;
	while (running)
	{
		/* Input */
		SDL_Event evt;
		nk_input_begin(ctx);
		while (SDL_PollEvent(&evt))
		{
			if (evt.type == SDL_QUIT)
				goto cleanup;
			nk_sdl_handle_event(&evt);
		}
		nk_sdl_handle_grab(); /* optional grabbing behaviour - needed by Nuklear */
		nk_input_end(ctx);

		/* GUI */
		sudoku_window(ctx, gridfont);
		file_window(ctx);
		actions_window(ctx);

		SDL_SetRenderDrawColor(renderer, bg.r * 255, bg.g * 255,
							   bg.b * 255, bg.a * 255);
		SDL_RenderClear(renderer);

		nk_sdl_render(NK_ANTI_ALIASING_ON);

		SDL_RenderPresent(renderer);
	}

cleanup:
	nk_sdl_shutdown();
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(win);
	SDL_Quit();
	return 0;
}
