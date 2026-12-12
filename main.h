#ifndef MAIN_H
#define MAIN_H

#include <cstdint>
#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdint>
#include <vector>
    
struct Vec3 {
    float x, y, z;
};

struct Player {
    // Player's unique identifier
    uint64_t pawn;
    uint64_t controller;
    uint64_t scene;

    uint32_t pawnId;
    uint32_t controllerId;
    uint32_t pawnSerial;
    uint32_t controllerSerial;

    // Player attributes
    uint32_t health;
    uint32_t team;
    char nombre[128];
    Vec3 position;
    uint32_t armor;
    Vec3 rotation;
};

std::vector<uint32_t> getProcessIdsByName(const std::string &processName);
uint64_t getLibraryBaseAddress(uint32_t processId, const std::string &libraryName);

#endif