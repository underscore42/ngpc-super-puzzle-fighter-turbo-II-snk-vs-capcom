#!/usr/bin/env python3
"""Generate Makefile for Magical Night: Cotton & Silk (NGPC)
Run once: python3 gen_makefile.py
Then:     make clean && make && make run
"""

content = """\
# Magical Night: Cotton & Silk — NGPC Puzzle Fighter
# Matches asteroids-neo build pattern exactly
-include toolchain.mk
# Project
TARGET  = spft2svc
ROM     = bin/$(TARGET).ngp
LCF     = lcf/spft2svc.lcf
SYSLIB  = lib/system.lib
# Sources: common/ + src/
COMMON_SRCS = $(wildcard common/*.c)
GAME_SRCS   = $(wildcard src/*.c)
# Objects: flatten into build/
# IMPORTANT: src_main.rel MUST be first — it contains the ROM header
COMMON_OBJS = $(patsubst common/%.c,build/common_%.rel,$(COMMON_SRCS))
GAME_OBJS   = build/src_main.rel $(filter-out build/src_main.rel,$(patsubst src/%.c,build/src_%.rel,$(GAME_SRCS)))
ALL_OBJS    = $(GAME_OBJS) $(COMMON_OBJS)
# Wine path helper
WP = $(shell winepath -w $(CURDIR)/$1)
.PHONY: all clean run
all: $(ROM)
# ── Compile ─────────────────────────────────────────────────
build/common_%.rel: common/%.c | build
\tcd $(TBIN) && wine cc900.exe -c \\
\t\t-I'$(INCDIR)' \\
\t\t-I'$(call WP,common)' \\
\t\t-o '$(call WP,$@)' \\
\t\t'$(call WP,$<)'
build/src_%.rel: src/%.c | build
\tcd $(TBIN) && wine cc900.exe -c \\
\t\t-I'$(INCDIR)' \\
\t\t-I'$(call WP,common)' \\
\t\t-o '$(call WP,$@)' \\
\t\t'$(call WP,$<)'
# ── Link — matches working asteroids-neo order exactly ──────
# tulink args: LCF, system.lib, c900ml.lib, then objects (main first)
build/$(TARGET).abs: $(ALL_OBJS)
\tcd $(TBIN) && wine tulink.exe -la \\
\t\t-o '$(call WP,$@)' \\
\t\t'$(call WP,$(LCF))' \\
\t\t'$(call WP,$(SYSLIB))' \\
\t\t'$(shell winepath -w $(RTLIB))' \\
\t\t$(foreach o,$(ALL_OBJS),'$(call WP,$(o))')
# ── Convert ─────────────────────────────────────────────────
build/$(TARGET).s24: build/$(TARGET).abs
\tcd $(TBIN) && wine tuconv.exe -Fs24 '$(call WP,$<)'
# ── ROM ─────────────────────────────────────────────────────
$(ROM): build/$(TARGET).s24 | bin
\tcd $(TBIN) && wine s242ngp.exe $(TARGET).s24
\tmv -f $(TBIN)/$(TARGET).ngp $(CURDIR)/$(ROM) 2>/dev/null || true
\t@echo "  ROM: $(ROM)"
# ── Run ─────────────────────────────────────────────────────
run: $(ROM)
\tmednafen $(ROM)
# ── Dirs ────────────────────────────────────────────────────
build:
\tmkdir -p build
bin:
\tmkdir -p bin
# ── Clean ───────────────────────────────────────────────────
clean:
\trm -f build/*.rel build/*.abs build/*.s24
\trm -f $(ROM)
"""

with open('Makefile', 'w') as f:
    f.write(content)
print("Makefile written — run: make clean && make")
