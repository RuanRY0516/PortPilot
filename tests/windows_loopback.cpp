#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <windows.h>

#include "port_inspector.h"
#include "watch_state.h"
#include <string_view>

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {
// 只在本机回环地址绑定系统分配的临时端口，不发送任何数据。
struct LocalSocket {
    SOCKET value;
    explicit LocalSocket(int type) : value(socket(AF_INET, type, 0)) {}
    LocalSocket(const LocalSocket&) = delete;
    LocalSocket& operator=(const LocalSocket&) = delete;
    ~LocalSocket() { close(); }
    void close() {
        if (value != INVALID_SOCKET) closesocket(value);
        value = INVALID_SOCKET;
    }

    PortPilot::Port bindLocal(PortPilot::Port preferred = 0) const
    {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(preferred);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        int size = sizeof(address);
        if (value == INVALID_SOCKET ||
            bind(value, reinterpret_cast<sockaddr*>(&address), size) != 0 ||
            getsockname(value, reinterpret_cast<sockaddr*>(&address), &size) != 0)
            throw std::runtime_error("Could not bind loopback socket");
        return ntohs(address.sin_port);
    }
};

bool containsSelf(const PortPilot::ScanResult& result, PortPilot::Port port)
{
    return !result.error && std::any_of(result.rows.begin(), result.rows.end(),
        [port](const auto& row) {
            return row.address == 0x7f000001 && row.port == port && row.pid == GetCurrentProcessId() &&
                   row.process == "portpilot_loopback.exe" && row.path.ends_with(row.process);
        });
}
} // namespace

static void verifyPhase(PortPilot::WatchState& state, PortPilot::Port port,
                        bool tcp, std::string_view target)
{
    for (int i = 0; i < 25; ++i) {
        auto result = PortPilot::inspectPort(port);
        auto& table = tcp ? result.tcp : result.udp;
        for (const auto& change : state.update(table, port)) {
            if (change.row && change.row->pid == GetCurrentProcessId() &&
                change.row->address == 0x7f000001 && change.event == target) {
                std::cout << (tcp ? "TCP " : "UDP ") << "127.0.0.1:" << port
                          << "  " << target << std::endl;
                return;
            }
        }
        Sleep(60);
    }
    throw std::runtime_error("Missing event: " + std::string(target));
}

int main(int argc, char** argv)
{
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
        return 1;
    int status = 0;
    try {
        LocalSocket tcp(SOCK_STREAM);
        LocalSocket udp(SOCK_DGRAM);
        const auto tcpPort = tcp.bindLocal();
        const auto udpPort = udp.bindLocal();
        if (listen(tcp.value, 1) != 0)
            throw std::runtime_error("TCP listen failed");
        if (!containsSelf(PortPilot::inspectPort(tcpPort).tcp, tcpPort))
            throw std::runtime_error("Could not identify own TCP listener");
        if (!containsSelf(PortPilot::inspectPort(udpPort).udp, udpPort))
            throw std::runtime_error("Could not identify own UDP endpoint");
        const bool demo = argc == 2 && std::string_view(argv[1]) == "--demo";
        PortPilot::WatchState ts, us;
        auto phase = [&](std::string_view event) {
            verifyPhase(ts, tcpPort, true, event);
            verifyPhase(us, udpPort, false, event);
            if (demo) Sleep(3300);
        };
        phase("PRESENT");
        tcp.close();
        udp.close();
        phase("RELEASED");
        LocalSocket againTcp(SOCK_STREAM), againUdp(SOCK_DGRAM);
        againTcp.bindLocal(tcpPort);
        againUdp.bindLocal(udpPort);
        if (listen(againTcp.value, 1) != 0)
            throw std::runtime_error("Could not restart TCP listener");
        phase("OPENED");
        std::cout << "PASS: local TCP and UDP release/reopen verified." << std::endl;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        status = 1;
    }
    WSACleanup();
    return status;
}
