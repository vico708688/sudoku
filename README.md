# SUDOKU Project in C: solve, generate, play grids. {#mainpage}

**To be built on macOS or GNU/Linux.**

## How to read the documentation
Inside the docs/html subfolder, open index.html. Then click on "Files" in the menu.

## Dependencies
This programme relies on SDL2 (through Nuklear) for its GUI part. While Nuklear is included with the project, SDL2 is not.
It must then be installed for the building process to work.
### Install SDL2 on macOS
SDL2 can be installed on macOS via Homebrew:

`brew install sdl2`

Then, make sure it is properly installed by running:
`sdl2-config --version`

### Install SDL2 on Debian-based distros
On Debian-based GNU/Linux distributions that come with the APT package manager, SDL2 can often be installed with a command similar to the one above (package naming could change depending on your actual distribution).

`sudo apt install libsdl2-2.0-0 libsdl2-dev`

Then, make sure it is properly installed by running:
`sdl2-config --version`


## How to build the programme
Inside the root directory, simply run `make` on **macOS** or **GNU/Linux**. Both binaries (**sudoku-cli** and **sudoku-gui**) will be built to the _build_ directory.

Use `make clean` to clear the object files (.o) in the build directory.

Run `make mrproper` to delete all the contents of the build directory.

## How to run
After building, run: `./build/sudoku-gui` from the root directory of the project to launch the GUI.
You can also choose to launch the CLI with : `./build/sudoku-cli` (to get an overview of available options, run `./build/sudoku-cli -h`).

## Folder structure
- C source files (\*.c): ./source directory
- Header files (\*.h): ./include directory
- Built binaries: ./build directory (automatically created by make)

## Development comments
To start coding, open _sudoku.code-workspace_ with VS Code.

All function and variable names, as well as comments, shall be written in British English, to ensure consistent naming.

All C source files and header files shall follow the [Linux kernel coding style](https://www.kernel.org/doc/html/latest/process/coding-style.html). It is possible to use _GNU indent_ to format code easily: `indent -linux <file.c>`
Try not to exceed 80 characters per line.
Use tabs for indentation, not spaces!

The following C coding standard shall be used: [Standards and Style for Coding in ANSI C](http://web.archive.org/web/20110624025547/http://www.jetcafe.org/~jim/c-style.html)