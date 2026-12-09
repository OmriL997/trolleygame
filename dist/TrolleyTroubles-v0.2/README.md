# Trolley Troubles

**A retro railway survival game inspired by the 1927 animated short *Trolley Troubles* and classic Game & Watch-style LCD handhelds.**

Built in **C++17** with a custom game loop, Win32/GDI+ graphics, retro sound effects, and a platform-independent gameplay core.

*Trolley Troubles* is a small, independent fan project that reimagines a piece of early animation history as a simple but increasingly challenging arcade game.

**Current version:** Beta 0.1  
**Platform:** Windows  
**Developer:** [OmriL997](https://github.com/OmriL997)

---

![Trolley Troubles gameplay](docs/gameplay_screenshot.png)

## About the Game

Guide a trolley between three railway tracks while avoiding cows approaching from the right.

Every successfully avoided obstacle earns one point. As your score increases, the game becomes progressively more difficult:

- The trolley's movement cycle becomes faster.
- Obstacles appear more frequently.
- Multiple obstacles can occupy the screen simultaneously.
- Obstacles may appear on any of the three tracks, including the same track consecutively.

You have **three lives**. Survive as long as you can and aim for a new high score!

The game takes inspiration from the visual humor of early Oswald the Lucky Rabbit cartoons, combined with the simplicity and immediacy of vintage LCD games.

## Features

- Three-track obstacle avoidance gameplay
- Procedurally selected obstacle tracks
- Multiple simultaneous obstacles
- Progressive speed and spawn-rate difficulty
- Score and three-life system
- Original retro-style sound effects
- A short 8-bit-style opening theme adapted from the historical cartoon's soundtrack
- Custom illustrated railway background inspired by 1920s animation
- Collision and Game Over animations
- Keyboard controls and audio mute toggle

## Controls

| Key | Action |
|---|---|
| A / ↑ / ← | Move up one track |
| D / ↓ / → | Move down one track |
| Space / Enter | Skip the opening theme |
| M | Mute / unmute audio |
| R | Restart the game |
| Esc | Exit |

## Download and Play

The Windows version is distributed as a portable ZIP archive.

1. Download the latest published build from the [GitHub Releases page](https://github.com/OmriL997/trolleygame/releases).
2. Extract the entire ZIP archive.
3. Run `trolley_gui.exe`.
4. Keep the `assets` folder alongside the executable.

No separate game installation is required. The game uses standard Windows multimedia and graphics APIs.

**Target platform:** Windows 10/11, 64-bit.

*If you encounter a missing runtime dependency, a font issue, or an unexpected crash, please report it.*

## Technical Overview

*Trolley Troubles* was developed in C++17, with gameplay logic separated from the Windows presentation layer.

### Gameplay Core

The `Game` class manages the main gameplay state independently of the rendering system.

Its responsibilities include:

- Track selection and movement boundaries
- Obstacle spawning and movement
- Collision detection
- Scoring and lives
- Difficulty progression
- Game Over conditions

Obstacles are stored in a fixed-capacity array, making their state management predictable and keeping the core independent of dynamic rendering resources.

### Timing and Difficulty

The `GameClock` class converts elapsed real time into discrete game ticks.

The initial tick interval is 1,000ms, decreasing by 100ms for every ten successful obstacles, down to a minimum interval of 100ms.

Obstacle generation follows a separate difficulty schedule:

| Score | Spawn interval |
|---|---|
| 0–14 | Every 5 ticks |
| 15–34 | Every 4 ticks |
| 35–54 | Every 3 ticks |
| 55+ | Every 2 ticks |

This separation allows movement speed and obstacle density to scale independently.

### Graphics and Audio

The Windows frontend uses:

- **Win32** for the application window, input and event handling
- **GDI/GDI+** for graphics and sprite rendering
- **Double buffering** to reduce flickering
- **Pre-scaled sprites** to reduce repeated image processing
- **WinMM** for asynchronous WAV playback

Visual states such as collisions and Game Over blinking are managed separately from the gameplay state.

The project uses a monochrome, hand-drawn aesthetic inspired by early theatrical cartoons.

### Testing

The project includes automated tests covering:

- Gameplay movement, collision detection and scoring
- Obstacle spacing and multi-obstacle behavior
- Difficulty thresholds
- Clock behavior and interval changes
- Collision animations
- Game Over blinking and display-state transitions

Tests are integrated with CMake and CTest.

## Building from Source

### Requirements

- CMake 3.16 or newer
- A C++17-compatible compiler
- Windows SDK and Win32 development libraries for the graphical version

### Build

Clone the repository:

```bash
git clone https://github.com/OmriL997/trolleygame.git
cd trolleygame
```

Configure and build:

```bash
cmake -S . -B build
cmake --build build --config Release
```

On Windows, CMake builds the graphical executable `trolley_gui`.

The build configuration copies the required assets alongside the graphical executable.

A console prototype, `trolley_sim`, is also included for basic gameplay experimentation.

### Run Tests

```bash
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Debug builds are recommended for running the current assertion-based tests.

## Project Structure

```text
trolleygame/
├── assets/
│   ├── audio/           # Retro sound effects and opening theme
│   ├── fonts/           # Bundled font and license
│   └── *.png            # Background and sprite assets
├── include/             # Game, timing and display interfaces
├── src/
│   ├── game.cpp         # Gameplay mechanics
│   ├── clock.cpp        # Fixed-tick scheduling
│   ├── display.cpp      # Animation state management
│   ├── gui_win32.cpp    # Windows graphical frontend
│   └── main.cpp         # Console prototype
├── tests/               # Automated tests
├── CMakeLists.txt
├── LICENSE
└── README.md
```

## Credits and Attribution

### Original Animation

Inspired by *Trolley Troubles* (1927), an Oswald the Lucky Rabbit animated short associated with Walt Disney and Universal Pictures.

The original film is in the public domain in the United States.

This project is an independent fan creation and is not affiliated with, sponsored by, or endorsed by Disney or Universal.

### Opening Music

The opening theme is a seven-second retro-styled adaptation of music from the 1931 sound reissue of *Trolley Troubles*.

Source: [Trolley Troubles (1931) — Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Trolley_Troubles_(1931).ogv)

The source file is identified by Wikimedia Commons as public domain in the United States on the basis of non-renewal of copyright.

The excerpt was edited and converted into an 8-bit-style WAV for this project. Rights and public-domain status may differ across jurisdictions.

### Sound Effects

The tick, point, collision and Game Over sounds were created specifically for this project.

### Font

The game uses **Luckiest Guy**, distributed under the Apache License 2.0 license.

The font is bundled for private loading by the Windows application. Its license text is included in `assets/fonts/LICENSE.txt`.

## Licensing

The project's original source code is available under the [MIT License](LICENSE).

Third-party and derived creative assets, including historical animation material, music, font files and other artwork, may have separate copyright or licensing conditions.

The MIT license for the code should not be interpreted as a blanket license for every bundled asset.

## Feedback

This project is currently in beta.

Bug reports and feedback on gameplay balance, controls, performance, audio, visual presentation and overall enjoyment are welcome.

You can provide feedback through [GitHub Issues](https://github.com/OmriL997/trolleygame/issues).

---

**Developed by [OmriL997](https://github.com/OmriL997)**  
[Portfolio](https://omuri.dev/) · [GitHub](https://github.com/OmriL997)
