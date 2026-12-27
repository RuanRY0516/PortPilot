#pragma once

#include <iosfwd>
#include <span>

namespace PortPilot {
// args 不包含程序名。无参数时进入交互菜单。
int runApp(std::span<const char* const> args, std::istream& input,
           std::ostream& output, std::ostream& errors);
}
