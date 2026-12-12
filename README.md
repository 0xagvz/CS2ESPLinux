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

## Build

Compile with `make` (or `make CXX=clang++` to use Clang). Run `make clean` to remove the generated executable.

## To Do
- [ ] Make an ESP Overlay
- [ ] Auto-regenerate offsets of manager and entitylist