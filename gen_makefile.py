#!/usr/bin/env python3
"""Generate Makefile for Magical Night: Cotton & Silk (NGPC)"""

# Run this once: python3 gen_makefile.py
# Then use: make clean && make && make run

content = """\
# ============================================================
# Magical Night: Cotton & Silk — NGPC Puzzle Fighter
# Toolchain: cc900 / tulink / tuconv / s242ngp (Wine)
# ============================================================

include toolchain.mk

TARGET   = spft2svc
ROMNAME  = spft2svc.ngp

# Source files — game objects FIRST, then common (link order matters)
GAME_SRCS = main.c game.c field.c gems.c chars.c wool.c hud.c sound.c tiles.c save.c
COMMON_SRCS = library.c

GAME_OBJS   = $(patsubst %.c,$(BUILD)/%.rel,$(GAME_SRCS))
COMMON_OBJS = $(patsubst %.c,$(BUILD)/common_%.rel,$(COMMON_SRCS))
ALL_OBJS    = $(GAME_OBJS) $(COMMON_OBJS)

BUILD = build
ABS   = $(BUILD)/$(TARGET).abs
S24   = $(BUILD)/$(TARGET).s24
ROM   = $(BUILD)/$(ROMNAME)

# Wine path helper
WP = $(shell winepath -w $(CURDIR)/$1 2>/dev/null)

.PHONY: all clean run

all: $(BUILD) $(ROM)
\t@echo "=== Built: $(ROM) ==="

$(BUILD):
\tmkdir -p $(BUILD)

# Compile game sources
$(BUILD)/%.rel: src/%.c src/carthdr.h common/ngpc.h common/library.h
\tcd $(TBIN) && wine cc900.exe $(call WP,src/$*.c) -o $(call WP,$(BUILD)/$*.rel) -c -g -O3 -I$(call WP,src) -I$(call WP,common)

# Compile common sources
$(BUILD)/common_%.rel: common/%.c common/%.h common/ngpc.h
\tcd $(TBIN) && wine cc900.exe $(call WP,common/$*.c) -o $(call WP,$(BUILD)/common_$*.rel) -c -g -O3 -I$(call WP,common)

# Link: game objs first, then common, then system.lib, then c900ml.lib
$(ABS): $(ALL_OBJS)
\tcd $(TBIN) && wine tulink.exe -la -o $(call WP,$(ABS)) $(call WP,lcf/spft2svc.lcf) $(foreach o,$(ALL_OBJS),$(call WP,$(o))) $(call WP,lib/system.lib) c900ml.lib

# Convert to S-record
$(S24): $(ABS)
\tcd $(TBIN) && wine tuconv.exe -Fs24 $(call WP,$(ABS))
\tmv -f $(BUILD)/$(TARGET).s24 $(S24) 2>/dev/null || true

# Pack ROM
$(ROM): $(S24)
\tcd $(TBIN) && wine s242ngp.exe $(call WP,$(S24))
\tmv -f $(BUILD)/$(TARGET).ngp $(ROM) 2>/dev/null || true
\t@ls -la $(ROM)

run: $(ROM)
\tmednafen $(ROM)

clean:
\trm -rf $(BUILD)
"""

with open('Makefile', 'w') as f:
    f.write(content)
print("Makefile written successfully")
