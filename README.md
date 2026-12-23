# kTetris

A small falling-block game written in C with raylib.

![kTetris gameplay](docs/screenshot.png)

## Controls

| Key | Action |
| --- | --- |
| ← / → | Move the piece left or right |
| ↑ | Rotate the piece |
| ↓ | Soft drop |
| P | Pause the game |
| Space | Hard drop |
| Enter | Restart after game over |

## Build and run

### Requirements

- CMake 3.22 or newer
- Git
- C/C++ Toolchain

### Native build

```sh
cmake -S . -B build
cmake --build build
```

Run on Linux or macOS:

```sh
./build/ktetris
```

### macOS build using presets

```sh
cmake --preset macos
cmake --build --preset macos
./build/ktetris
```

### Cross-compiling for Windows from macOS and Linux

Install mingw-w64:

```sh
brew install mingw-w64
```

Configure and build:

```sh
cmake --preset windows
cmake --build --preset windows
```

Keep the `resources/` directory alongside the executable when distributing the game.

## Font

The game uses Press Start 2P, licensed under the SIL Open Font License 1.1.
See [resources/OFL.txt](resources/OFL.txt) for the license text.
