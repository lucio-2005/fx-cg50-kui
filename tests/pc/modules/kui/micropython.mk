# Compiles kui into MicroPython for a computer
KUI := $(abspath $(USERMOD_DIR)/../../../..)

SRC_USERMOD_C += $(USERMOD_DIR)/load.c $(KUI)/module.c $(KUI)/form.c $(KUI)/dialog.c $(KUI)/files.c $(KUI)/graph.c $(KUI)/eng.c $(KUI)/table.c $(KUI)/matmath.c $(KUI)/schema.c $(KUI)/editor.c $(KUI)/netlist.c $(KUI)/port/port_pc.c \
    $(KUI)/port/memory.c $(wildcard $(KUI)/core/*.c) $(wildcard $(KUI)/plot/*.c) $(wildcard $(KUI)/circuit/*.c) $(wildcard $(KUI)/tex/*.c)
CFLAGS_USERMOD += -I$(USERMOD_DIR) -I$(KUI) -I$(KUI)/tex/include -std=gnu11 -Wno-error
# The same as in the Makefile: formulas get memory from kui
$(BUILD)/$(KUI)/tex/%.o $(BUILD)/$(patsubst /%,%,$(KUI))/tex/%.o: CFLAGS += -include $(KUI)/tex/port.h
