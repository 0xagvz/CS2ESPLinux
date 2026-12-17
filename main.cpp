
#include "core/cs2_core.h"

#include <iomanip>
#include <iostream>

int main()
{
    const cheatcs::core::ScanResult result = cheatcs::core::CS2Core{}.scanPlayers();

    for (const auto &process : result.processes)
    {
        std::cout << "Process ID: " << process.processId << std::endl;
        if (process.clientBaseAddress != 0)
        {
            std::cout << "Base Address of libclient.so: 0x"
                      << std::hex << process.clientBaseAddress << std::dec
                      << std::endl;
        }
        else
        {
            std::cout << "Failed to find base address of libclient.so, is your counter running?"
                      << std::endl;
        }
    }

    if (!result.error.empty())
    {
        std::cerr << result.error << std::endl;
        return 1;
    }

    for (const auto &player : result.players)
    {
        std::cout << "Player: " << player.nombre
                  << ", Health: " << player.health
                  << ", Armor: " << player.armor
                  << ", Team: " << player.team
                  << ", Position: (" << player.position.x
                  << ", " << player.position.y
                  << ", " << player.position.z
                  << ")" << std::endl;
    }

    return 0;
}