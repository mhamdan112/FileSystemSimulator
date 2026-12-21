# File System Simulator (with GUI)

Operating Systems semester project, written in C++17.
It simulates a small disk (100 blocks of 512 bytes) in memory and shows
how a file system stores files. There are two ways to use it:

- **GUI version** (Dear ImGui + SDL2) - colorful, shows the disk blocks
- **Text menu version** - the same file system, used from the terminal

![GUI](docs/gui_screenshot.png)

## Group members

| Name | Roll number |
|------|-------------|
| Hamdan |01-134242-078 |
| Mahad  |01-134242-084 |

## Features

- Create, write, read, rename and delete files
- Directory tree: create, open, go up (`..`) and remove folders
- Three allocation methods: **contiguous**, **linked** and **indexed**
- Free-space management with a **bitmap**
- Disk map showing which block belongs to which file
- Statistics: used/free blocks, largest free run, fragmentation warning
- Comparison of the three allocation methods on the same workload
- Tests and a ready-made demo

All file system logic is in C++ (`src/` and `include/`). The GUI only
draws the screen and calls the same `FileSystem` class as the text menu.

## How to run

### 1. Install what you need (Ubuntu 22.04 or later, also WSL2)

```bash
sudo apt update
sudo apt install build-essential libsdl2-dev
```

`build-essential` gives you `g++` and `make`. `libsdl2-dev` is only needed
for the GUI.

### 2. Build

```bash
make
```

This builds both programs: `fs_gui` (GUI) and `fs_sim` (text menu).
The first build takes about 20 seconds because Dear ImGui is compiled too.
If SDL2 is missing, only the text version is built and a note is printed.

### 3. Start

```bash
make run-gui              # GUI, starts empty
./fs_gui --demo           # GUI, starts with example files
make run                  # text menu
```

Run the GUI from the project folder (the one with the `Makefile`), because
it loads the font from `assets/`. If the font is not found it still works,
just with a plainer font.

**WSL2 note:** the GUI needs Windows 11 (WSLg) or Windows 10 with an X server.
If no window opens, use the text version or run it on a normal Ubuntu install
or VM.

## Using the GUI

1. **Pick an allocation method** at the top right (Contiguous / Linked /
   Indexed). Hover over a button to read how the method works.
2. **Create things** in the left panel: type a name, press *New File* or
   *New Folder*. Double-click a folder to open it, press *Up* to go back.
3. **Write data** in the right panel: type text and press *Save to disk*,
   or use the slider and *Write test data* to fill many blocks quickly.
4. **Watch the disk map** in the middle. Each file has its own color. The
   selected file gets a white outline. For linked files, lines show the
   chain from block to block. For indexed files, lines go from the index
   block to the data blocks. Hover a block to see who owns it.
5. **Try fragmentation:** press *Load demo data*, delete a file, then write
   a bigger file with Contiguous and then with Linked. Contiguous may fail
   even though enough blocks are free.
6. **Press *Compare allocation methods*** to see a table with the results.

The *Activity log* at the bottom shows what happened and any error messages.

## Using the text menu

Run `make run` and choose a number from the menu. Example:

1. Choose `12`, then `2` (linked allocation).
2. Choose `1` and create `big.txt`.
3. Choose `16` and write 5 blocks of test data.
4. Choose `15` to see the chain of blocks.

`make demo` runs a ready-made session from `samples/demo_input.txt`.

## Tests

```bash
make test
```

Runs two checks: a C++ test program (`tests/test_core.cpp`) and a text-menu
run compared with `tests/cli_expected.txt`.

## Folder structure

```
include/        header files
src/            C++ source: file system core, text menu, GUI
tests/          test program, test input, expected output, script
docs/           design notes and screenshot
samples/        sample input and output
assets/         font used by the GUI
third_party/    Dear ImGui source (MIT license, included so no download is needed)
Makefile
```

Main files:

| File | What it does |
|------|--------------|
| `disk.cpp` | virtual disk, blocks and next-block pointers |
| `bitmap.cpp` | free-space bitmap |
| `allocation.cpp` | contiguous, linked and indexed block allocation |
| `directory.cpp` | directory tree |
| `filesystem.cpp` | file operations, ties everything together |
| `compare.cpp` | comparison of the allocation methods |
| `main.cpp` | text menu |
| `gui_main.cpp`, `gui_app.cpp` | GUI window and screen layout |

## Limitations

- Everything is kept in memory, so data is lost when the program closes.
- Folders cannot be renamed, and a folder can only be removed when empty.
- The GUI editor does not wrap long lines.
