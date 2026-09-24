# Bro Duel

Local 1v1 arena fighter. Two players, one keyboard, small destructible stages. First bro to **5 kills** wins.

Side-view action in the spirit of Broforce: rifles, shotguns, grenades, screen shake, blood, and crates that do not survive a blast.

## Controls

| | Player 1 | Player 2 |
| --- | --- | --- |
| Move | A / D | Left / Right |
| Jump | W | Up |
| Crouch / drop through platforms | S | Down |
| Shoot | E | `/` (also keypad divide) |
| Special | Q | Right Shift |

Shared:

- **Enter** — start, lock in a rematch
- **Esc** — pause, or back out of character select
- **Backspace** — on the win screen, return to character select

Jump a little early (coyote time) or a little before you land (jump buffer). Tap jump for a short hop; hold it to reach the high platforms. Hold crouch while standing on a **grate** to fall through. Crates and metal do not let you drop.

The `/` key is the unshifted slash on a US keyboard.

## Bros

Both players pick independently. Mirror matches are allowed — P1 is outlined blue, P2 orange.

| Bro | Feel | Weapon | Special |
| --- | --- | --- | --- |
| **Rambo Bro** | Balanced | Fast assault rifle | Frag grenade (fuse, then blast) |
| **Terminator Bro** | Slow, tough | Short-range shotgun that chews crates | Rocket punch (lunge, damage, knockback) |
| **Ninja Bro** | Fast, fragile, highest jump | Throwing stars | Smoke dash (short teleport, brief safety) |

Grenades hurt **everyone** in the blast, including the bro who threw them. A suicide awards the kill to the opponent. Falling through a blown-out floor in **Bunker** is a ring-out.

## Arenas

The arena changes every match:

1. **Blood Pit** — open floor, side platforms, crate cover.
2. **Scaffold** — stacked platforms around a metal spine.
3. **Bunker** — crate cover and a destructible floor over a pit.

Metal walls never break. Crates break from explosions, shotgun pellets, and rocket punches. One-way grates can be landed on and dropped through.

## Build

Requires CMake 3.16+, a C++17 compiler, and a desktop OpenGL toolchain. Raylib 5 is found on the system if it is installed; otherwise CMake downloads Raylib 5.5.

### Linux

```bash
sudo apt install build-essential cmake git \
  libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev \
  libxcursor-dev libxinerama-dev libasound2-dev

cmake -S . -B build
cmake --build build -j
./build/BroDuel
```

### macOS

```bash
xcode-select --install
brew install cmake
cmake -S . -B build
cmake --build build -j
./build/BroDuel
```

### Windows

From a Developer PowerShell prompt, with CMake, Git, and the Visual Studio C++ toolchain installed:

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\BroDuel.exe
```

## Project layout

```
src/
  main.cpp                 entry point
  Game.cpp                 states, HUD, match flow
  Player.cpp               movement and bro drawing
  Projectile.cpp           bullets, stars, grenades
  Arena.cpp                tiles, collision, destruction
  ParticleSystem.cpp       blood, blasts, floating numbers
  CameraController.cpp     framing and screen shake
  entities/CharacterData.h stats for each bro
  systems/Input.h          keyboard map
  systems/Combat.cpp       weapons, specials, damage, kills
  utils/AudioBank.cpp      synthesized placeholder sounds
assets/                    drop-in textures and samples later
```

There is no full ECS. Each bro is a game object. Input, combat, particles, and the camera are separate systems that operate on those objects. That split is the extension point: new behavior should land in the system that already owns it, not in `Game::Update`.

## Adding a bro

1. Add an enumerator **before** `CharacterId::Count` in `src/utils/Types.h`.
2. Add a `MakeYourBro()` and register it in `GetCharacter()` in `src/entities/CharacterData.h`.
3. Add a silhouette branch in `DrawBro()` in `src/Player.cpp`.

Weapons are data: fire rate, pellet count, spread, damage, speed, and tile damage. Specials use `SpecialKind` (`Grenade`, `RocketPunch`, `SmokeDash`). Character select cycles `CharacterId::Count` automatically.

Placeholder audio is generated in `AudioBank.cpp`. To use real files later, replace `MakeSound()` in `Load()` and keep the `Sfx` ids.

## Rules of a match

- First to 5 kills wins.
- After a death there is a short respawn with blinking spawn protection.
- If one blast would hand **both** players their 5th kill, the kills are knocked back to 4 and the fight continues.
- Rematch keeps the same bros and loads the next arena.
