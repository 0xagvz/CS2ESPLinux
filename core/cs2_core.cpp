#include "cs2_core.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <fcntl.h>
#include <unistd.h>

namespace cheatcs::core
{
namespace
{
    
// Hardcoded offsets
constexpr uint64_t kManagerOffset = 0x4903818;
constexpr uint64_t kEntityListOffset = 0x48f3410;
constexpr uint64_t kPlayerPawnVTableOffset = 0x44D6F30;
constexpr uint64_t kViewMatrixOffset = 0x4911D40;
constexpr uint64_t kLocalPlayerPawnOffset = 0x490A6F8;

std::vector<uint32_t> getProcessIdsByName(const std::string &processName)
{
    std::vector<uint32_t> pids;

    for (const auto &entry : std::filesystem::directory_iterator("/proc"))
    {
        if (!entry.is_directory())
            continue;

        const std::string dirname = entry.path().filename().string();
        if (dirname.empty() ||
            !std::all_of(dirname.begin(), dirname.end(),
                         [](unsigned char c) { return std::isdigit(c); }))
            continue;

        const uint32_t pid = std::stoul(dirname);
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
    std::ifstream maps("/proc/" + std::to_string(processId) + "/maps");
    if (!maps.is_open())
        return 0;

    std::string line;
    while (std::getline(maps, line))
    {
        if (line.find(libraryName) == std::string::npos)
            continue;

        std::string address, permissions, offset;
        std::stringstream stream(line);
        stream >> address >> permissions >> offset;

        const size_t separator = address.find('-');
        if (separator == std::string::npos)
            continue;

        const uint64_t fileOffset = std::stoull(offset, nullptr, 16);
        if (fileOffset != 0)
            continue;

        return std::stoull(address.substr(0, separator), nullptr, 16);
    }

    return 0;
}

class ProcessMemory
{
public:
    explicit ProcessMemory(uint32_t processId)
    {
        const std::string path = "/proc/" + std::to_string(processId) + "/mem";
        descriptor_ = open(path.c_str(), O_RDONLY);
    }

    ~ProcessMemory()
    {
        if (descriptor_ >= 0)
            close(descriptor_);
    }

    ProcessMemory(const ProcessMemory &) = delete;
    ProcessMemory &operator=(const ProcessMemory &) = delete;

    bool isOpen() const
    {
        return descriptor_ >= 0;
    }

    bool read(uint64_t address, void *buffer, size_t size) const
    {
        return descriptor_ >= 0 &&
               pread(descriptor_, buffer, size, (off_t)address) == (ssize_t)size;
    }

    template <typename T>
    T readValue(uint64_t address) const
    {
        T value{};
        read(address, &value, sizeof(T));
        return value;
    }

private:
    int descriptor_ = -1;
};

} // namespace

ScanResult CS2Core::scanPlayers() const
{
    ScanResult result;
    const auto processIds = getProcessIdsByName("cs2");

    if (processIds.empty())
    {
        result.error = "Failed to find cs2 process, is your counter running?";
        return result;
    }

    result.processes.reserve(processIds.size());
    for (const uint32_t processId : processIds)
    {
        result.processes.push_back({
            processId,
            getLibraryBaseAddress(processId, "libclient.so"),
        });
    }

    const ProcessInfo &process = result.processes.front();
    if (process.clientBaseAddress == 0)
    {
        result.error = "Failed to find base address of libclient.so, is your counter running?";
        return result;
    }

    const ProcessMemory memory(process.processId);
    if (!memory.isOpen())
    {
        result.error = "Failed to open /proc/" + std::to_string(process.processId) + "/mem";
        return result;
    }

    const uint64_t base = process.clientBaseAddress;
    if (!memory.read(base + kViewMatrixOffset,
                     result.viewMatrix.data(),
                     result.viewMatrix.size() * sizeof(float)))
    {
        result.error = "Failed to read view matrix";
        return result;
    }

    const uint64_t manager = memory.readValue<uint64_t>(base + kManagerOffset);
    const uint64_t entityList = memory.readValue<uint64_t>(base + kEntityListOffset);
    const uint64_t localPawn =
        memory.readValue<uint64_t>(base + kLocalPlayerPawnOffset);
    std::array<bool, 0x4000> seen{};

    for (int i = 0; i < 128; i++)
    {
        Player player{};
        player.pawn = memory.readValue<uint64_t>(manager + (0x20 * i));

        if (player.pawn == 0)
            continue;

        if (player.pawn == localPawn)
            continue;

        if (memory.readValue<uint64_t>(player.pawn) !=
            base + kPlayerPawnVTableOffset)
            continue;

        const uint32_t handle = memory.readValue<uint32_t>(player.pawn + 0x1444);
        player.pawnId = handle & 0x3FFF;
        if (player.pawnId == 0x3FFF)
            continue;

        player.controller = memory.readValue<uint64_t>(entityList + (0x70 * player.pawnId));
        if (player.controller == 0)
            continue;

        if (seen[player.pawnId])
            continue;
        seen[player.pawnId] = true;

        player.scene = memory.readValue<uint64_t>(player.pawn + 0x4A0);
        player.health = memory.readValue<uint32_t>(player.pawn + 0x4bc);
        player.team = memory.readValue<uint8_t>(player.controller + 0x557);
        memory.read(player.controller + 0x87c, player.nombre, sizeof(player.nombre) - 1);
        player.nombre[sizeof(player.nombre) - 1] = '\0';
        player.armor = memory.readValue<uint32_t>(player.pawn + 0x2d90);

        if (player.scene != 0)
            player.position = memory.readValue<Vec3>(player.scene + 0xc8);

        result.players.push_back(player);
    }

    return result;
}

} // namespace cheatcs::core
