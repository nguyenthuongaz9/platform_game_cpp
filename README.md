# Cyber Brawler

A 2D action-platformer written from scratch in modern **C++17** with **SDL2**.
Fight through a neon city of patrolling, chasing and leaping enemies, then take
on a shielded Cyborg boss you can only damage by baiting and punishing its
telegraphed attacks.

![Title screen](docs/menu.png)

## Features

- **Tight platforming** — acceleration/friction movement, double jump, and
  pixel-accurate, axis-separated AABB tile collision (no clipping or sticking).
- **Parallax world** — multi-layer scrolling backgrounds, a clean readable neon
  tile renderer, and a clamped follow camera.
- **Melee combat** — directional attack hitboxes with invulnerability frames.
- **Smarter, diverse enemies** — three AI profiles, colour-coded for readability:
  - *Patroller* — walks and turns at walls / ledges,
  - *Chaser* — senses and runs the player down (the red Cyborg brutes),
  - *Jumper* — hops toward the player to avoid being cornered.
- **Strategic boss fight** — the Cyborg is **armoured at all times except** the
  short recovery window after each telegraphed skill: a dashing **Charge** and a
  ground **Slam** shockwave. Read the tell, dodge, then punish.
- **Hazards & loot** — electric-pillar traps to weave around, and a chance for
  slain enemies to drop a health pickup.
- **Full game loop** — Menu → two levels (with a door transition into the boss
  arena) → Win / Game Over, with a HUD showing health bars and score.
- **Built-in test harness** — a headless self-test suite plus an integration
  smoke run, suitable for CI.

## Screenshots

| Level 1 | Boss fight |
| :-----: | :--------: |
| ![Gameplay](docs/gameplay.png) | ![Boss](docs/boss.png) |

## Controls

| Action | Keys |
| --- | --- |
| Move | `A` / `D` or `←` / `→` |
| Jump (press twice = double jump) | `Space` / `W` / `↑` |
| Attack | `J` or `Left Ctrl` |
| Start / confirm | `Enter` |
| Retry (on Game Over) | `R` |
| Quit | `Esc` |

## Building

### Requirements

- A C++17 compiler (developed with **MinGW-w64 g++**).
- **CMake** ≥ 3.10.
- **SDL2**, **SDL2_image**, **SDL2_ttf** (SDL2_mixer is linked but optional).

The project links the SDL2 runtime DLLs directly and builds with
`SDL_MAIN_HANDLED`, so no `SDL2main` is required. On the dev machine the
libraries come from [scoop](https://scoop.sh); `CMakeLists.txt` auto-detects
them and copies the DLLs and `assets/` next to the executable. Point it at a
custom install with `-DSDL2_ROOT=…` (plus `-DSDL2_IMAGE_ROOT`,
`-DSDL2_TTF_ROOT`, `-DSDL2_MIXER_ROOT`).

### Build & run

```bash
mkdir -p build && cd build
cmake -G "Unix Makefiles" ..
cmake --build .
./GamePlatformer          # play
```

### Tests & debug flags

```bash
./GamePlatformer --test    # headless logic self-tests (exit 0 = all pass)
./GamePlatformer --smoke   # headless integration run across both levels
./GamePlatformer --arena   # boot straight into the boss fight
./GamePlatformer --level1  # boot straight into level 1
```

## Project layout

```
include/        public headers
  core/         Game loop, Camera, InputHandler, GameState, tests
  entities/     GameObject (base), Player, Enemy, Boss, HealthOrb
  graphics/     Animator, TextureManager, Text (TTF), Parallax
  physics/      Vector2D, AABB collision
  world/        TileMap, Trap
src/            implementations (mirrors include/)
assets/         sprites, fonts, level CSVs, backgrounds, tilesets
```

## Architecture notes

- `GameObject` centralises the shared **physics body** (velocity, gravity, tile
  resolution, grounding) and **combat body** (health, i-frames, damage); Player,
  Enemy and Boss all inherit it.
- Levels are plain **CSV grids** parsed by `TileMap`; collision queries are
  renderer-free, so they are unit-testable headlessly.
- Rendering is decoupled from logic through a singleton follow `Camera`, and
  every SDL resource is owned via RAII (`unique_ptr` / scoped wrappers).

## Roadmap

- [x] Player, animation & input
- [x] Tile world, physics & camera
- [x] Enemies, melee combat & health
- [x] UI, game states & level transition
- [x] Strategic skill-based boss
- [x] Traps, diverse enemy AI & health-orb loot
- [ ] Audio (SFX / music)
- [ ] More levels & enemy types

## Credits

Built by **nguyenthuongaz9**. Character and tile art from third-party pixel-art
asset packs; engine and game code are original.
