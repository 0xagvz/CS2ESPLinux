#ifndef CHEATCS_CORE_PLAYER_H
#define CHEATCS_CORE_PLAYER_H

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace cheatcs::core
{

struct Vec3
{
    float x, y, z;
};

struct Player
{
    uint64_t pawn;
    uint64_t controller;
    uint64_t scene;

    uint32_t pawnId;
    uint32_t controllerId;
    uint32_t pawnSerial;
    uint32_t controllerSerial;

    uint32_t health;
    uint32_t team;
    char nombre[128];
    Vec3 position;
    uint32_t armor;
    Vec3 rotation;
};

struct ProcessInfo
{
    uint32_t processId;
    uint64_t clientBaseAddress;
};

struct ScanResult
{
    std::vector<ProcessInfo> processes;
    std::vector<Player> players;
    std::array<float, 16> viewMatrix{};
    std::string error;
};

} // namespace cheatcs::core

#endif
