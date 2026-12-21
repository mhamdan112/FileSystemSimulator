CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude

CORE = src/disk.cpp src/bitmap.cpp src/allocation.cpp src/directory.cpp \
       src/filesystem.cpp src/compare.cpp
HEADERS = $(wildcard include/*.h)

# ---- GUI (Dear ImGui + SDL2) ----
IMGUI_DIR  = third_party/imgui
IMGUI_NAMES = imgui imgui_draw imgui_tables imgui_widgets imgui_stdlib \
              imgui_impl_sdl2 imgui_impl_sdlrenderer2
IMGUI_OBJS = $(patsubst %,build/%.o,$(IMGUI_NAMES))
SDL_FOUND := $(shell sdl2-config --version 2>/dev/null)
SDL_CFLAGS = $(shell sdl2-config --cflags 2>/dev/null)
SDL_LIBS   = $(shell sdl2-config --libs 2>/dev/null)

ifeq ($(SDL_FOUND),)
all: fs_sim
	@echo "Note: SDL2 not found, so the GUI was not built."
	@echo "Install it with: sudo apt install libsdl2-dev   then run: make"
fs_gui:
	@echo "SDL2 not found. Install it with: sudo apt install libsdl2-dev"
	@false
else
all: fs_sim fs_gui
endif

# ---- text menu version ----
fs_sim: src/main.cpp $(CORE) $(HEADERS)
	$(CXX) $(CXXFLAGS) src/main.cpp $(CORE) -o $@

# ---- GUI version ----
build/%.o: $(IMGUI_DIR)/%.cpp
	@mkdir -p build
	$(CXX) -std=c++17 -O1 -I$(IMGUI_DIR) $(SDL_CFLAGS) -c $< -o $@

ifneq ($(SDL_FOUND),)
fs_gui: src/gui_main.cpp src/gui_app.cpp $(CORE) $(HEADERS) $(IMGUI_OBJS)
	$(CXX) $(CXXFLAGS) -I$(IMGUI_DIR) $(SDL_CFLAGS) \
	    src/gui_main.cpp src/gui_app.cpp $(CORE) $(IMGUI_OBJS) \
	    $(SDL_LIBS) -o $@
endif

gui: fs_gui

# ---- tests ----
test_core: tests/test_core.cpp $(CORE) $(HEADERS)
	$(CXX) $(CXXFLAGS) tests/test_core.cpp $(CORE) -o $@

run: fs_sim
	./fs_sim

run-gui: fs_gui
	./fs_gui

test: test_core fs_sim
	./test_core
	bash tests/cli_test.sh

demo: fs_sim
	./fs_sim < samples/demo_input.txt

clean:
	rm -rf fs_sim fs_gui test_core build

.PHONY: all gui run run-gui test demo clean
