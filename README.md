# 🏚️ Haunt Spire

A haunted isometric tower defense game built in **C++** using **SFML**. Defend against waves of undead enemies across multiple maps by strategically placing towers to protect your base.

-----

## 📋 Table of Contents

- [Gameplay Overview](#gameplay-overview)
- [GUI Library — SFML](#gui-library--sfml)
- [How to Compile and Run](#how-to-compile-and-run)
- [Project Structure](#project-structure)
- [Controls](#controls)
- [Towers](#towers)
- [Enemies](#enemies)
- [Known Issues & Limitations](#known-issues--limitations)

-----

## Gameplay Overview

- **3 maps** to choose from, each with a unique layout and atmosphere
- **5 enemy types**: Skeleton, Wraith, Golem, Dragon, and Boss
- **5 tower types** with distinct roles (damage, speed, range, slow, summon)
- Start with **150 gold** and **20 lives** — don’t let enemies reach the exit
- Waves auto-start with a **5-second countdown** between them
- Scores are saved to a persistent **leaderboard**

**Screen flow:**

```
Loading → Menu → Name Entry → Map Select → Instructions → Playing ↔ Paused → Game Over / Victory → Leaderboard
```

-----

## GUI Library — SFML

This project uses **SFML (Simple and Fast Multimedia Library)** for rendering, windowing, and audio.

### Installing SFML

#### Windows (MinGW / MSYS2)

```bash
pacman -S mingw-w64-x86_64-sfml
```

Or download the pre-built binaries from the official site:

> https://www.sfml-dev.org/download.php

Select the version matching your compiler (MinGW / MSVC) and extract it.

#### Linux (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install libsfml-dev
```

#### macOS (Homebrew)

```bash
brew install sfml
```

> **Version:** SFML **3.0.2** is required. Older SFML 2.x versions are **not** compatible.

-----

## How to Compile and Run

### Prerequisites

- A C++17-compatible compiler (`g++` or `clang++`)
- SFML 3.0.2 installed (see above)
- All **asset files** present in an `assets/` folder next to the executable (see [Project Structure](#project-structure))

### Compile

```bash
g++ -std=c++17 main.cpp projectile.cpp -o HauntSpire \
    -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
```

On **Windows with MinGW**, you may need to add the SFML include/lib paths explicitly:

```bash
g++ -std=c++17 main.cpp projectile.cpp -o HauntSpire \
    -I"C:/SFML/include" -L"C:/SFML/lib" \
    -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
```

### Run

```bash
./HauntSpire          # Linux / macOS
HauntSpire.exe        # Windows
```

> ⚠️ The executable **must be run from the directory containing the `assets/` folder**. If the assets folder is missing or misplaced, the game will fail to load textures and audio.

-----

## Project Structure

```
HauntSpire/
├── .cpp/
│   ├── main.cpp              # Entry point
│   └── projectile.cpp        # Projectile logic
├── .h/
│   ├── Game.h                # Top-level game controller & screen flow
│   ├── Constants.h           # Window size, tile constants, namespaces
│   ├── AssetManager.h        # Texture/font loading
│   ├── AudioManager.h        # Music & SFX management
│   ├── GameMap.h             # Map loading from .txt files, tile rendering
│   ├── Enemy.h               # Enemy base class + all enemy subclasses
│   ├── Tower.h               # Tower types and targeting logic
│   ├── Projectile.h          # Projectile base + types
│   ├── WaveManager.h         # Wave definitions and spawn scheduling
│   ├── HUD.h                 # In-game overlay (gold, lives, score, buttons)
│   ├── IsoHelper.h           # Isometric coordinate conversion utilities
│   ├── Leaderboard.h         # Score persistence (read/write highscores.txt)
│   ├── Entity.h              # Base entity class
│   └── Splash.h              # Logo/splash screen logic
├── .dll/                     # SFML runtime DLLs (Windows)
├── assets/
│   ├── sprites/
│   │   ├── screens/          # Menu, HUD, loading, leaderboard backgrounds
│   │   ├── maps/             # Map background images (map1.png – map3.png)
│   │   ├── tiles/            # Ground, path, lava, water, etc.
│   │   ├── towers/           # Tower base + weapon sprites
│   │   ├── enemy_spritesheet/# Enemy animation frames
│   │   ├── elements/         # Game-over, victory, pause overlays
│   │   └── tower_cards/      # Tower picker UI card backgrounds
│   ├── audio/
│   │   ├── logo.mp3
│   │   ├── loading.mp3
│   │   ├── main_menu.mp3
│   │   ├── map1.mp3 – map3.mp3
│   │   ├── click.mp3, click_soft.mp3
│   │   ├── cannon_fire.mp3, normal_attack.mp3
│   │   ├── dragon_attack.mp3, boss_sound.mp3
│   │   ├── tank_attack.mp3, lethargic_attack.mp3
│   │   └── necromantic_attack.mp3
│   ├── maps/
│   │   └── map1.txt – map3.txt   # Grid tile layouts
│   └── text_files/
│       └── highscores.txt        # Leaderboard data (auto-created on first run)
├── README.md
└── LICENSE
```

-----

## Assets (large files)

The game assets are large and hosted on Google Drive. Download and extract the `assets/` folder to the same directory as the game executable before running the game.

[Download game assets (Google Drive)](https://drive.google.com/uc?export=view&id=1RHBGpAdnMyv3rf5myref_OPfxfM20_xZ)


-----

## Controls

|Input                    |Action                   |
|-------------------------|-------------------------|
|`SPACE`                  |Open tower picker overlay|
|Left Click (on tower row)|Select tower type        |
|Left Click (on `T` tile) |Place selected tower     |
|`ESC` / Right Click      |Cancel tower placement   |
|HUD Mute button          |Toggle music & SFX       |
|HUD Pause button         |Pause / Resume game      |
|HUD Restart button       |Restart current map      |

-----

## Towers

|Tower            |Cost|Role                                        |
|-----------------|----|--------------------------------------------|
|Hellfire Cannon  |75g |High damage, slow fire rate — great vs Tanks|
|Chainfire Turret |80g |Low damage, rapid fire — great vs Swarms    |
|Curse of Lethargy|90g |Area slow — no direct damage                |
|Deadeye Tower    |80g |Very long range, high damage, single target |
|Necromantic Altar|120g|Fires twin homing bolts — unique mechanic   |

-----

## Enemies

|Enemy           |Description                    |
|----------------|-------------------------------|
|Skeleton (Basic)|Standard ground unit           |
|Wraith (Fast)   |Low health, high speed         |
|Golem (Tank)    |High health, slow-moving       |
|Dragon (Flying) |Bypasses ground obstacles      |
|Boss            |High health, special audio cues|

-----

## Known Issues & Limitations

- **No build system included** — there is no `Makefile` or `CMakeLists.txt`. Compile manually using the command provided above.
- **Header-only architecture** — nearly all game logic lives in `.h` files. This is intentional for this project’s structure but means the compiler processes a large amount of code from a single translation unit, which may result in **slow compilation times**.
- **Assets must be co-located with the executable** — the game uses relative paths (e.g. `assets/sprites/...`). Running the binary from a different working directory will cause all textures and audio to fail silently (missing assets are logged to stdout but the game will still launch with blank visuals).
- **Leaderboard file requires write access** — `assets/text_files/highscores.txt` must be writable. On some systems, placing the project inside a protected directory (e.g. `Program Files` on Windows) will prevent scores from being saved.
- **Fixed window resolution** — the window is hardcoded to **1650 × 1000 px** in `Constants.h`. There is no fullscreen mode or resolution scaling. Monitors smaller than this resolution will clip the window.
- **Tank & Custom enemy sprite flipping is incorrect** — the Tank and Custom enemies use rotation-based directional movement instead of flipped sprite sheets. As a result, their facing direction does not always align correctly with their movement direction, causing visual inconsistencies when traversing certain path segments.
- **Towers occasionally miss their shots** — projectiles are aimed at the target’s position at the moment of firing with no lead prediction. Fast-moving enemies (particularly Wraiths) can outpace the projectile, causing visible misses especially at longer ranges.
