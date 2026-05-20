# Super Puzzle Fighter II Turbo: SNK vs CAPCOM

**A homebrew puzzle fighter for the Neo Geo Pocket Color**

![Title Screen](media/spft2-cart-regular.png)
## Screenshots

*Coming soon*See [screenshots/](https://github.com/underscore42/ngpc-super-puzzle-fighter-turbo-II-snk-vs-capcom/tree/main/screenshots) directory.
| Menu | Gameplay |
|---|---|
| ![title](snaps/cotton_n_silk-0001.png) | ![team capcom](snaps/cotton_n_silk-0002.png) |
| ![team snk](snaps/cotton_n_silk-0003.png) | ![game play](snaps/cotton_n_silk-0004.png) |

## About

A competitive puzzle game inspired by Super Puzzle Fighter II Turbo, built from scratch for the NGPC. Pairs of coloured gems fall into a playfield — match colours, form power gems, and shatter them with crash gems to deal damage to your opponent.

Features 11 playable characters across 3 teams, two game modes, battery-backed save, and a secret unlockable team.

## Features

- **Story Mode** — Pick Team Capcom or Team SNK, fight 4 opponents in random order
- **Endless Mode** — Pick any fighter, play until you lose, chase high scores
- **11 Characters** — 8 from CvS roster + 3 secret Cotton team characters
- **Secret Team** — Beat Story Mode with both teams (or enter the Konami Code) to unlock Team Cotton
- **Difficulty Scaling** — Drop speed increases, 4th gem colour added at round 4, CPU garbage attacks from round 4+
- **Graphical Title Screen** — Full-colour Super Puzzle Fighter logo
- **Sound Effects** — T6W28 chip: gem drops, crashes, chains, attack/hurt vocals, background music
- **Battery Save** — High scores and unlock progress persist

## How to Play

| Control | Action |
|---------|--------|
| D-Pad Left/Right | Move falling pair |
| D-Pad Down | Soft drop |
| D-Pad Up | Hard drop (instant) |
| A Button | Rotate clockwise |
| B Button | Rotate counter-clockwise |
| Option | Pause |

**Gem Types:**
- **Normal Gems** — 4 colours (red, blue, green, yellow)
- **Crash Gems** — Flashing gems that shatter all connected same-colour gems
- **Power Gems** — Form when 4+ same-colour gems make a rectangle
- **Garbage** — Grey blocks sent by the CPU, cleared by adjacent crashes

**Chains** multiply your damage. Clear gems, let others fall, clear again — each successive crash hits harder.

## Characters

### Team Capcom
Sakura, Felicia, Morrigan, Chun-Li

### Team SNK
Mai, Yuri, Leona, Athena

### Team Cotton (Secret)
Cotton & Silk, Appli & Needle — vs Wool (boss)

*Unlock: Beat Story Mode with both Team Capcom and Team SNK, or enter the Konami Code on the title screen.*

## Building

Requires the Toshiba TLCS-900H cc900 toolchain running under Wine on Linux.

```bash
# Set up toolchain path in toolchain.mk
make clean && make
make run    # Launch in Mednafen
```

### Dependencies
- cc900/tulink/tuconv/s242ngp (Toshiba T900 toolchain)
- Wine
- Mednafen (emulator) or NGPC flash cart (real hardware)
- Python 3 + Pillow (for asset conversion only)

### Mednafen Controls
W/A/S/D = D-Pad, Z = A Button, X = B Button, Enter = Option

## Project Structure

```
src/
  main.c        State machine, title, menus, mode select
  game.c/h      Core puzzle logic, grid, gravity, crash resolution
  field.c/h     Playfield rendering on scroll plane
  gems.c/h      Falling pair control, rotation, next piece
  chars.c/h     Character sprite animation (idle/attack/hurt/win)
  hud.c/h       Score, health bars, level display
  tiles.c/h     All tile data (title graphic, fighters, gems)
  sound.c/h     T6W28 sound effects and background music
  save.c/h      Battery-backed save (high scores, unlock flags)
  carthdr.h     ROM header
```

## Technical Details

- **Platform:** Neo Geo Pocket Color (NGPC)
- **CPU:** Toshiba TLCS-900H @ 6.144 MHz
- **Display:** 160x152 pixels, 2 scroll planes, 64 sprites
- **Sound:** T6W28 (2 square wave + 1 noise channel)
- **Language:** C89 (cc900 compiler)
- **ROM Size:** ~128KB
- **Playfield:** 6 columns x 15 rows
- **Tile RAM:** 248 title tiles + 7 gem tiles + 6 border tiles + fighter animation frames



## Credits & Acknowledgements

### Development
- **Game Design & Programming:** underscore42
- **Development Tool:** Claude (Anthropic) — AI-assisted development
- **Framework:** [ameliandev/ngpc-project-template](https://github.com/ameliandev/ngpc-project-template) (library.c/h, system.lib)

### Sprite Assets (Demo/Proof of Concept)
Character sprites ripped from published games for demonstration purposes only. This is a non-commercial homebrew proof of concept.

**SNK vs Capcom: Match of the Millennium** (SNK, 1999)
- Sprite rips from [The Spriters Resource](https://www.spriters-resource.com/)
- Ripped by: Grim, Bonzai, JetParadox, DarkR2

**Cotton: Fantastic Night Dreams** / **Cotton 2** (Success, 1991-1997)
- Cotton, Appli, Silk, Needle, Wool sprite references
- Sprite rips from [The Spriters Resource](https://www.spriters-resource.com/)
- Ripped by: RCKTNEO and others

**Title Logo**
- Based on the Super Puzzle Fighter II Turbo logo (Capcom, 1996)
- Recreated as pixel art for NGPC resolution

### Tools
- **png2sprite.py** — Custom PNG to NGPC packed 2bpp tile converter
- **Mednafen** — NGPC emulator for development testing
- **GIMP** — Sprite sheet editing and colour reduction

### Special Thanks
- The NGPC homebrew community on Reddit
- Beta testers
- The ameliandev project for the NGPC development framework
- SNK and Capcom for the original characters and game design inspiration

## License

This is a **non-commercial demonstration/proof of concept** homebrew project.

- **Game code** (src/*.c, src/*.h): MIT License — free to use, modify, distribute
- **Sprite assets**: Property of their respective copyright holders (SNK, Capcom, Success). Used under fair use for non-commercial demonstration. Not licensed for redistribution.
- **Title logo**: Derivative of Capcom's Super Puzzle Fighter II Turbo logo. Non-commercial use only.
- **Framework** (common/): See ameliandev/ngpc-project-template license

**This ROM is not for sale.** It is a technical demonstration of NGPC homebrew development.

For a commercially distributable version with original artwork, see the planned "Magical Night: Cotton & Silk" release with commissioned original character designs.

## Roadmap

- [x] Core puzzle mechanics (gems, crashes, chains, power gems)
- [x] 11 playable characters with animations
- [x] Graphical title screen
- [x] Story Mode (team-based, 4 rounds)
- [x] Endless Mode (individual fighter, infinite rounds)
- [x] Difficulty scaling with CPU garbage attacks
- [x] Secret team unlock (Konami Code + completion unlock)
- [x] Sound effects and background music
- [x] Battery-backed save
- [ ] Difficulty tuning based on playtester feedback
- [ ] Commissioned original character artwork (Magical Night: Cotton & Silk edition)
- [ ] Physical cartridge release

---

*Built with love for the Neo Geo Pocket Color — the best handheld that deserved more games.*

*underscore42 — 2025*
