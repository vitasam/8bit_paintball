# 8-bit Paintball for the Multitech Micro-Professor II (MPF-II)
#
# Run from the repo root (the top-level Makefile does that for you):
#   make                 build/mpf2/game.bin
#   make wav             also build/mpf2/game.wav (cassette image)
#
# Needs: cc65 (ca65, ld65, cc65 2.18 or newer), python3, GNU make, and for
# the WAV mpf2wav.py from github.com/vitasam/mpf-ii_retro_6502 (folder
# Misc/MPF2Tools). Point MPF2TOOLS at that folder if it lives elsewhere:
#   make wav MPF2TOOLS=~/src/mpf-ii_retro_6502/Misc/MPF2Tools

AS        := ca65
LD        := ld65
CC        := cc65
PYTHON    := python3
MPF2TOOLS ?= ../mpf-ii_retro_6502/Misc/MPF2Tools

PLAT      := platforms/mpf2
SHARED    := src/asm
BUILD     := build/mpf2
NAME      := game
TAPENAME  := PBALL
LOADADDR  := 4000
CFG       := $(PLAT)/mpf2.cfg

ASFLAGS   := --cpu 6502 -I $(PLAT) -I $(SHARED) -I $(BUILD) -g
CFLAGS    := -t none --cpu 6502 -O -g -I $(PLAT) -I src/include -I src/game
CLIB      := none.lib

# Link order fixes the memory layout: startup and the C interface to the
# hardware layer, the game logic in C, then the hardware layer in asm.
C_IFACE   := crt0 hwlib isolib
GAME_C    := ai fire main players view
ASM_MODS  := hires iso keyboard line map sound text title zp

# Which asm modules are the MPF-II's own (platforms/mpf2/); the others
# are shared by all platforms (src/asm/).
PLAT_MODS := crt0 hires keyboard

IFACE_OBJ := $(patsubst %,$(BUILD)/%.o,$(C_IFACE))
GAME_OBJ  := $(patsubst %,$(BUILD)/game_%.o,$(GAME_C))
ASM_OBJ   := $(patsubst %,$(BUILD)/%.o,$(ASM_MODS))
PLAT_OBJ  := $(patsubst %,$(BUILD)/%.o,$(PLAT_MODS))
SHARED_OBJ := $(filter-out $(PLAT_OBJ),$(IFACE_OBJ) $(ASM_OBJ))
INCS      := $(wildcard $(PLAT)/*.inc) $(wildcard $(SHARED)/*.inc)
HDRS      := $(wildcard src/include/*.h) $(wildcard src/game/*.h) $(PLAT)/platform.h

BIN       := $(BUILD)/$(NAME).bin
WAV       := $(BUILD)/$(NAME).wav
FONT_INC  := $(BUILD)/font.inc
TILES_INC := $(BUILD)/tiles.inc
MAP_INC   := $(BUILD)/map1.inc
TITLE_INC := $(BUILD)/title.inc
WALL_H    := 14
WALL_TOP  := solid

.PHONY: all wav
.SECONDARY:

all: $(BIN)

$(BUILD):
	mkdir -p $@

# --- generated data ----------------------------------------------------
$(FONT_INC): data/font.txt tools/font2inc.py | $(BUILD)
	$(PYTHON) tools/font2inc.py $< -o $@

$(TILES_INC): tools/gen_tiles.py | $(BUILD)
	$(PYTHON) tools/gen_tiles.py --wall-height $(WALL_H) --wall-top $(WALL_TOP) -o $@

$(MAP_INC): data/map1.txt tools/map2inc.py | $(BUILD)
	$(PYTHON) tools/map2inc.py $< -o $@

$(TITLE_INC): data/title.txt tools/img2inc.py | $(BUILD)
	$(PYTHON) tools/img2inc.py $< -o $@

$(BUILD)/text.o: $(FONT_INC)
$(BUILD)/iso.o: $(TILES_INC)
$(BUILD)/map.o: $(MAP_INC)
$(BUILD)/title.o: $(TITLE_INC)

# --- compile and link --------------------------------------------------
# Static pattern rules (also right with GNU make 3.81 on macOS)
$(PLAT_OBJ): $(BUILD)/%.o: $(PLAT)/%.s $(INCS) | $(BUILD)
	$(AS) $(ASFLAGS) -l $(BUILD)/$*.lst -o $@ $<

$(SHARED_OBJ): $(BUILD)/%.o: $(SHARED)/%.s $(INCS) | $(BUILD)
	$(AS) $(ASFLAGS) -l $(BUILD)/$*.lst -o $@ $<

$(GAME_OBJ): $(BUILD)/game_%.o: src/game/%.c $(HDRS) | $(BUILD)
	$(CC) $(CFLAGS) -o $(BUILD)/game_$*.s $<
	$(AS) $(ASFLAGS) -l $(BUILD)/game_$*.lst -o $@ $(BUILD)/game_$*.s

$(BIN): $(IFACE_OBJ) $(GAME_OBJ) $(ASM_OBJ) $(CFG)
	$(LD) -C $(CFG) -m $(BUILD)/$(NAME).map -Ln $(BUILD)/$(NAME).lbl -o $@ \
	    $(IFACE_OBJ) $(GAME_OBJ) $(ASM_OBJ) $(CLIB)
	@echo "Built $@ ($$(wc -c < $@) bytes, load at \$$$(LOADADDR))"

wav: $(WAV)

$(WAV): $(BIN)
	$(PYTHON) $(MPF2TOOLS)/mpf2wav.py $< -s $(LOADADDR) -n $(TAPENAME) -o $@
	@echo "Load: BASIC LOADT then CALL 16384, or Monitor $(LOADADDR).<end>R then $(LOADADDR)G"
