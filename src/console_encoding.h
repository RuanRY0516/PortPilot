#pragma once

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace PortPilot {
// 只有输出到 Windows 控制台时才切换编码，退出后恢复原值。
class ConsoleEncoding {
#ifdef _WIN32
    UINT original_{};
public:
    ConsoleEncoding()
    {
        DWORD mode{};
        if (!GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode))
            return;
        const UINT cp = GetConsoleOutputCP();
        if (cp && cp != CP_UTF8 && SetConsoleOutputCP(CP_UTF8))
            original_ = cp;
    }

    ~ConsoleEncoding()
    {
        if (original_)
            SetConsoleOutputCP(original_);
    }
    ConsoleEncoding(const ConsoleEncoding&) = delete;
    ConsoleEncoding& operator=(const ConsoleEncoding&) = delete;
#endif
};
}
