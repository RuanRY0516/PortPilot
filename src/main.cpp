#include "console_encoding.h"
#include "cli.h"
#include <iostream>

int main(int argc, char** argv)
{
    [[maybe_unused]] PortPilot::ConsoleEncoding encoding;
    return PortPilot::runApp({argv + 1, argv + argc}, std::cin, std::cout, std::cerr);
}
