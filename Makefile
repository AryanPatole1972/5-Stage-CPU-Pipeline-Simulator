# ──────────────────────────────────────────────────────────────────
#  Makefile — 5-Stage RISC-V Pipeline Simulator
#
#  Targets:
#    make           Build the simulator
#    make run       Build and run all tests
#    make debug     Build with debug symbols (GDB-ready)
#    make clean     Remove build artefacts
# ──────────────────────────────────────────────────────────────────

CXX       := g++
CXXFLAGS  := -std=c++17 -Wall -Wextra -Wpedantic -O2
DBGFLAGS  := -std=c++17 -Wall -Wextra -Wpedantic -g -O0 -DDEBUG
INCDIR    := include
SRCDIR    := src
BUILDDIR  := build
TARGET    := $(BUILDDIR)/pipeline_sim

SOURCES   := $(wildcard $(SRCDIR)/*.cpp)
OBJECTS   := $(patsubst $(SRCDIR)/%.cpp, $(BUILDDIR)/%.o, $(SOURCES))

# ──────── default target ──────────────────────────────────────────
all: $(TARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -I$(INCDIR) -o $@ $^

$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -I$(INCDIR) -c $< -o $@

# ──────── run ─────────────────────────────────────────────────────
run: all
	./$(TARGET)

# ──────── debug build ─────────────────────────────────────────────
debug: CXXFLAGS := $(DBGFLAGS)
debug: clean all
	@echo "Debug build ready — run with: gdb ./$(TARGET)"

# ──────── clean ───────────────────────────────────────────────────
clean:
	rm -rf $(BUILDDIR)

.PHONY: all run debug clean
