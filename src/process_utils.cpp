#include "process_utils.h"

#include <windows.h>
#include <tlhelp32.h>

#include <iostream>
#include <memory>
#include <string_view>

namespace PortPilot {
namespace {
struct HandleCloser {
    void operator()(HANDLE handle) const noexcept
    {
        if (handle != INVALID_HANDLE_VALUE)
            CloseHandle(handle);
    }
};
using UniqueHandle = std::unique_ptr<void, HandleCloser>;

std::string toUtf8(std::wstring_view text)
{
    if (text.empty())
        return {};

    const int length = static_cast<int>(text.size());
    const int bytes = WideCharToMultiByte(CP_UTF8, 0, text.data(), length,
                                          nullptr, 0, nullptr, nullptr);
    if (bytes <= 0)
        return "Unknown";

    std::string result(bytes, '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, text.data(), length, result.data(),
                            bytes, nullptr, nullptr) != bytes)
        return "Unknown";
    return result;
}

std::string pathError(DWORD error)
{
    return error == ERROR_ACCESS_DENIED ? "Access Denied" : "Path unavailable";
}
} // namespace

ProcessList getProcessList()
{
    ParentList unused;
    return getProcessList(unused);
}

ProcessList getProcessList(ParentList& parents)
{
    parents.clear();
    ProcessList processes;
    UniqueHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (snapshot.get() == INVALID_HANDLE_VALUE) {
        const auto error = GetLastError();
        std::cerr << "[-] Failed to create process snapshot: " << error << '\n';
        return processes;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot.get(), &entry)) {
        do {
            parents[entry.th32ProcessID] = entry.th32ParentProcessID;
            processes[entry.th32ProcessID] = toUtf8(entry.szExeFile);
        } while (Process32NextW(snapshot.get(), &entry));
    }
    const auto error = GetLastError();
    if (error != ERROR_NO_MORE_FILES)
        std::cerr << "[-] Failed to read process list: " << error << '\n';
    return processes;
}

std::string getProcessPath(ProcessId pid)
{
    UniqueHandle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (!process)
        return pathError(GetLastError());

    std::wstring path(32768, L'\0');
    DWORD size = static_cast<DWORD>(path.size());
    if (!QueryFullProcessImageNameW(process.get(), 0, path.data(), &size))
        return pathError(GetLastError());

    path.resize(size);
    return toUtf8(path);
}
} // namespace PortPilot
