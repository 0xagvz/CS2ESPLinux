
#include "main.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <fcntl.h>
#include <unistd.h>

std::vector<uint32_t> getProcessIdsByName(
    const std::string &processName)
{
    std::vector<uint32_t> pids;

    for (const auto &entry :
         std::filesystem::directory_iterator("/proc"))
    {

        if (!entry.is_directory())
            continue;

        std::string dirname = entry.path().filename().string();

        if (dirname.empty() ||
            !std::all_of(dirname.begin(), dirname.end(),
                         [](unsigned char c)
                         {
                             return std::isdigit(c);
                         }))
            continue;

        uint32_t pid = std::stoul(dirname);

        std::ifstream comm(entry.path() / "comm");

        if (!comm.is_open())
            continue;

        std::string name;
        std::getline(comm, name);

        if (name == processName)
            pids.push_back(pid);
    }

    return pids;
}

uint64_t getLibraryBaseAddress(uint32_t processId, const std::string &libraryName)
{
    std::ifstream maps(
        "/proc/" + std::to_string(processId) + "/maps");

    if (!maps.is_open())
        return 0;

    std::string line;

    while (std::getline(maps, line))
    {
        if (line.find(libraryName) == std::string::npos)
            continue;

        std::string address, permissions, offset;
        std::stringstream ss(line);

        ss >> address >> permissions >> offset;

        size_t separator = address.find('-');

        if (separator == std::string::npos)
            continue;

        uint64_t fileOffset = std::stoull(offset, nullptr, 16);

        if (fileOffset != 0)
            continue;

        return std::stoull(
            address.substr(0, separator),
            nullptr,
            16);
    }

    return 0;
}

// File descriptor of /proc/<pid>/mem, so we can read CS2's memory
static int g_memFd = -1;

static bool readMemory(uint64_t address, void *buffer, size_t size)
{
    return g_memFd >= 0 &&
           pread(g_memFd, buffer, size, (off_t)address) == (ssize_t)size;
}

template <typename T>
static T readValue(uint64_t address)
{
    T value{};
    readMemory(address, &value, sizeof(T));
    return value;
}


int main()
{
    // Get the process IDs of all running instances of "cs2"

    auto processid = getProcessIdsByName("cs2");

    if (processid.empty())
    {
        std::cout << "Failed to find cs2 process, is your counter running?" << std::endl;
        return 1;
    }

    for (const auto &pid : processid)
    {
        std::cout << "Process ID: " << pid << std::endl;
        uint64_t baseAddress = getLibraryBaseAddress(pid, "libclient.so");

        if (baseAddress != 0)
        {
            std::cout << "Base Address of libclient.so: 0x"
                      << std::hex << baseAddress << std::dec
                      << std::endl;
        }
        else
        {
            std::cout
                << "Failed to find base address of libclient.so, is your counter running?"
                << std::endl;
        }
    }

    // Open /proc/<pid>/mem to read CS2 memory from outside the process
    std::string memPath = "/proc/" + std::to_string(processid[0]) + "/mem";
    g_memFd = open(memPath.c_str(), O_RDONLY);

    if (g_memFd < 0)
    {
        std::cout << "Failed to open " << memPath << std::endl;
        return 1;
    }

    uint64_t base = getLibraryBaseAddress(processid[0], "libclient.so");

    if (base == 0)
        return 1;

    uint64_t manager = readValue<uint64_t>(base + 0x4902A98); // CAMBIAR LUEGO EN CADA ACTUALIZACION
    uint64_t entityList = readValue<uint64_t>(base + 0x48f2690); // CAMBIAR LUEGO EN CADA ACTUALIZACION

    bool visto[512] = {false};

    // For all entities in the manager...
    for (int i = 0; i < 128; i++)
    {
        Player player{};

        player.pawn = readValue<uint64_t>(manager + (0x20 * i));

        if (player.pawn == 0)
            continue;

        // Only pawns (skip weapons, controllers, etc.)
        if (readValue<uint64_t>(player.pawn) != base + 0x44D6170)
            continue;

        uint32_t handle = readValue<uint32_t>(player.pawn + 0x1444);
        player.pawnId = handle & 0x3FFF;

        if (player.pawnId == 0x3FFF)
            continue;

        player.controller = readValue<uint64_t>(entityList + (0x70 * player.pawnId));

        if (player.controller == 0)
            continue;

        // The manager repeats the same pawn in several slots: keep only the first
        if (visto[player.pawnId])
            continue;

        visto[player.pawnId] = true;

        player.scene = readValue<uint64_t>(player.pawn + 0x4A0);

        player.health = readValue<uint32_t>(player.pawn + 0x4bc);
        player.team = readValue<uint8_t>(player.controller + 0x557);
        readMemory(player.controller + 0x87c, player.nombre, sizeof(player.nombre) - 1);
        player.nombre[sizeof(player.nombre) - 1] = '\0';
        player.armor = readValue<uint32_t>(player.pawn + 0x2d90);

        if (player.scene != 0)
            player.position = readValue<Vec3>(player.scene + 0xc8);

        std::cout << "Player: " << player.nombre
                  << ", Health: " << player.health
                  << ", Armor: " << player.armor
                  << ", Team: " << player.team
                  << ", Position: (" << player.position.x
                  << ", " << player.position.y
                  << ", " << player.position.z
                  << ")" << std::endl;
    }

    close(g_memFd);
    g_memFd = -1;

    return 0;
}