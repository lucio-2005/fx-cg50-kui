# Name of the module, used in Python as "import kui"
MOD = kui

# Source files. port_mpy.c is replaced to run kui on a computer: see tests/pc.
PORT ?= port/port_mpy.c
SRC_TEX = $(wildcard tex/*.c)
SRC = module.c form.c dialog.c files.c graph.c eng.c table.c matmath.c schema.c editor.c netlist.c $(PORT) port/memory.c port/libc.c $(wildcard core/*.c) $(wildcard plot/*.c) $(wildcard circuit/*.c) $(SRC_TEX)

# Version of PythonExtra+ to build for. The module works with this version and
# later ones.
PYTHONEXTRA = v1.0.0

#---

ARCH ?= sh4eb
BUILD ?= build
MPY_DIR = .pythonextra/$(PYTHONEXTRA)
.DEFAULT_GOAL = all

# Make mpy_ld.py always give the same result
export PYTHONHASHSEED = 0

include $(MPY_DIR)/py/dynruntime.mk

# Download PythonExtra+ the first time, for its headers and tools
$(MPY_DIR)/py/dynruntime.mk:
	rm -rf $(MPY_DIR)
	git -c advice.detachedHead=false clone -q --depth 1 --branch $(PYTHONEXTRA) \
	  https://github.com/lucio-2005/PythonExtra-Plus $(MPY_DIR)

CFLAGS += -std=gnu11 -Itex/include
$(BUILD)/port/libc.o: CFLAGS += -fno-builtin -fno-tree-loop-distribute-patterns
$(BUILD)/tex/%.o: CFLAGS += -include tex/port.h
