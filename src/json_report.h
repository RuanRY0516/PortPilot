#pragma once

#include "models.h"
#include <iosfwd>
#include <optional>
#include <string_view>

namespace PortPilot {
void writeJsonString(std::ostream& out, std::string_view value);
// 未请求的协议传 nullptr，查询失败则保留错误码。
void printJson(std::ostream& out, std::optional<Port> port,
               const ScanResult* tcp, const ScanResult* udp);
}
