#include "esp/esp.h"
#include <iostream>

int main(int argc, char *argv[])
{
    return cheatcs::esp::runESP(argc, argv);
    std::cout << "ESP initialized." << std::endl;
}
