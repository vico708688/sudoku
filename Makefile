# Directory in which to build the project
BUILD = build
# Directory containing .c source files
SOURCE = source
# Directory containing .h header files
INCLUDE = include

CLITOOL_MAIN = cli_main.c
GUITOOL_MAIN = gui_main.c

# if DEBUG=yes, will add -g flag to GCC
DEBUG = no
CC = gcc
EXEC_CLI = sudoku-cli
EXEC_GUI = sudoku-gui

# Compile and link flags
ifeq ($(DEBUG),yes)
	CFLAGS_LIB = -g -Wall -Wextra -pedantic -iquote $(INCLUDE)
	CFLAGS_CLITOOL = -g -Wall -Wextra -pedantic -iquote $(INCLUDE)
	CFLAGS_GUITOOL = -g -Wall -O2 -DSDL_DISABLE_IMMINTRIN_H $(shell sdl2-config --cflags) -iquote $(INCLUDE)
	LDFLAGS_CLITOOL = -lm
	LDFLAGS_GUITOOL = $(shell sdl2-config --libs) -lm -ldl
else
	CFLAGS_LIB = -Wall -Wextra -pedantic -iquote $(INCLUDE)
	CFLAGS_CLITOOL = -Wall -Wextra -pedantic -O2 -iquote $(INCLUDE)
	CFLAGS_GUITOOL = -Wall -O2 -DSDL_DISABLE_IMMINTRIN_H $(shell sdl2-config --cflags) -iquote $(INCLUDE)
	LDFLAGS_CLITOOL = -lm
	LDFLAGS_GUITOOL = $(shell sdl2-config --libs) -lm -ldl
endif

# ------------
LIB_CFILES = $(filter libsudoku_%.c, $(notdir $(wildcard $(SOURCE)/*.c)))
CLITOOL_CFILE = $(CLITOOL_MAIN)
GUITOOL_CFILES = $(filter gui_%.c, $(notdir $(wildcard $(SOURCE)/*.c)))

LIB_OFILES = $(addprefix $(BUILD)/, $(LIB_CFILES:.c=.o))
CLITOOL_OFILE = $(addprefix $(BUILD)/, $(CLITOOL_CFILE:.c=.o))
GUITOOL_OFILES = $(addprefix $(BUILD)/, $(GUITOOL_CFILES:.c=.o))
HFILES = $(notdir $(wildcard $(INCLUDE)/*.h))


all: $(BUILD)/$(EXEC_CLI) $(BUILD)/$(EXEC_GUI)
ifeq ($(DEBUG),yes)
	@echo "DEBUG mode"
else
	@echo "RELEASE mode"
endif

# Rules to link the generated .o files into to binaries (CLI and GUI)
$(BUILD)/$(EXEC_CLI): $(LIB_OFILES) $(CLITOOL_OFILE)
	@echo "Linking files to make commandline tool binary: $@"
	@$(CC) -o $@ $^ $(LDFLAGS_CLITOOL)

$(BUILD)/$(EXEC_GUI): $(LIB_OFILES) $(GUITOOL_OFILES)
	@echo "Linking files to make GUI binary: $@"
	@$(CC) -o $@ $^ $(LDFLAGS_GUITOOL)


$(CLITOOL_OFILE): $(INCLUDE)/libsudoku.h
$(BUILD)/gui_main.o: $(INCLUDE)/nuklear.h $(INCLUDE)/nuklear_sdl_renderer.h
$(BUILD)/gui_utils.o: $(INCLUDE)/gui_utils.h

$(BUILD)/libsudoku_grid.o: $(INCLUDE)/libsudoku_grid.h
$(BUILD)/libsudoku_simplesolve.o: $(INCLUDE)/libsudoku_simplesolve.h
$(BUILD)/libsudoku_backtracking.o: $(INCLUDE)/libsudoku_backtracking.h
$(BUILD)/libsudoku_utils.o: $(INCLUDE)/libsudoku_utils.h
$(BUILD)/libsudoku_create.o: $(INCLUDE)/libsudoku_create.h

# Rules to compile all C files into .o object files
$(BUILD)/libsudoku_%.o: $(SOURCE)/libsudoku_%.c
	@mkdir -p $(@D)
	@echo "Compiling library: $< -> $@"
	@$(CC) -o $@ -c $< $(CFLAGS_LIB)

$(BUILD)/cli_%.o: $(SOURCE)/cli_%.c
	@mkdir -p $(@D)
	@echo "Compiling commandline tool binary: $< -> $@"
	@$(CC) -o $@ -c $< $(CFLAGS_CLITOOL)

$(BUILD)/gui_%.o: $(SOURCE)/gui_%.c
	@mkdir -p $(@D)
	@echo "Compiling GUI binary: $< -> $@"
	@$(CC) -o $@ -c $< $(CFLAGS_GUITOOL)

.PHONY: clean mrproper

# Rule to remove (when called) .o files from the build directory
clean:
	rm -rf $(BUILD)/*.o

# Rule to remove (when called) all files from the build directory
mrproper: clean
	rm -rf $(BUILD)/$(EXEC_CLI) $(BUILD)/$(EXEC_GUI)