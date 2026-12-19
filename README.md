# CS2 Linux ESP - Proof of Concept

A small educational C++ proof of concept ESP (Extra Sensory Perception) cheat for Counter Strike 2

> [!WARNING]
> This project was only used in offline server, I hope that you gonna do the same thing

## How this works

- Finds running processes named `cs2`.
- Locates the base address of `libclient.so`.
- Opens `/proc/<pid>/mem` for read-only memory access.
- Resolves a few CS2 entity pointers.
- Prints each player's name, health, armor, team, and position.
- Shows an ESP using QT (working on Wayland)

## Build

Compile with `make` (or `make CXX=clang++` to use Clang). Run `make clean` to remove the generated executable.

The scanner and its public data types live in `core/`, independently of the current console entry point in `main.cpp`. A future Qt interface can use the core API without introducing Qt dependencies into it.

## To Do
- [X] Make an ESP Overlay
- [ ] Auto-regenerate offsets of manager and entitylist