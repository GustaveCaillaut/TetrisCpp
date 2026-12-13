# TetrisCpp

A falling-blocks puzzle game written in C++ with [SFML](https://www.sfml-dev.org/), made as a first-semester computer science project.

## Play on Windows

Clone or download the repository and double-click `tetris.exe`. It is self-contained (no DLLs needed), but it must stay next to the `textures/` and `fonts/` folders.

## Controls

| Key | Action |
|---|---|
| ← / → | Move the piece |
| ↓ | Soft drop |
| Space | Rotate |
| ↑ | Hold the current piece / swap with the held one |

Clearing 10 lines takes you to the next level, and pieces fall faster at each level.

## Build from source

The game requires **SFML 3** and a C++17 compiler.

### Windows (MSYS2)

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sfml
g++ -std=c++17 -o tetris-debug.exe tetris.cpp -lsfml-graphics -lsfml-window -lsfml-system
```

With VS Code, the tasks in `.vscode/tasks.json` build both a debug version (`Ctrl+Shift+B`) and the standalone `tetris.exe`.

### Linux

Install SFML 3 (from your distribution if it provides it, otherwise [build it from source](https://www.sfml-dev.org/tutorials/3.0/getting-started/build-from-source/)), then:

```bash
make
./tetris-linux
```

Under WSL, if the window does not open, run `export LIBGL_ALWAYS_SOFTWARE=1` first.

## Credits

- Font: [Comic Neue](https://github.com/crozynski/comicneue), under the SIL Open Font License (see `fonts/OFL.txt`).

## License

The code is released under the [MIT License](LICENSE). The font keeps its own license (SIL OFL).
