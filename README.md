# PortPilot

**Find the process behind a busy Windows port. Then see every other port it owns.**

[简体中文](README.zh-CN.md) · [Build from source](#build-from-source) · [Release notes](docs/release-v0.12.0.md) · [Contributing](CONTRIBUTING.md)

When a local server fails to start on port 3306, search for `port:3306`. Right-click the matching row and choose **只看此 PID** (show only this PID). In this example, the same MySQL process listens on both 3306 and 33060.

![PortPilot desktop showing two TCP listeners owned by mysqld.exe after filtering on PID 9588](docs/desktop.webp)

## Quick start

For Windows 11 x64, extract the portable ZIP and open **PortPilotDesktop.exe**. Use **Ctrl+F** to filter, click a column to sort, or open **变更历史** to see the latest 1,000 events in this session. The desktop interface is in Simplified Chinese. The CLI uses English.

For a one-time check, open PowerShell in the extracted directory.

```powershell
.\PortPilot.exe inspect 3306
```

For intermittent conflicts, observe port 8080 every half second for 20 samples. The first sample shows what already exists. Later lines describe changes.

```powershell
.\PortPilot.exe watch 8080 --interval-ms 500 --count 20
```

## CLI reference

| Command | Result |
| --- | --- |
| `PortPilot.exe` | Interactive menu |
| `PortPilot.exe scan` | Local IPv4 TCP listeners and UDP endpoints |
| `PortPilot.exe scan tcp` or `scan udp` | One protocol |
| `PortPilot.exe inspect 3306 --json` | Matching rows, process paths when available, per-protocol errors |
| `PortPilot.exe watch --json` | A stream of events, one JSON object per line |
| `PortPilot.exe watch 3306 --log` | Append events to `portpilot-events.jsonl` in the current directory |
| `PortPilot.exe --help` | Arguments and exit codes |

Stop a continuous watch with **Ctrl+C**. Text uses local time. JSON timestamps use UTC. Logs may contain local addresses and executable names. They grow until you stop logging or remove them.

### Read a result in PowerShell

```powershell
$raw = .\PortPilot.exe inspect 3306 --json
if ($LASTEXITCODE -eq 0) {
    $report = $raw | ConvertFrom-Json
    $report.tcp.rows | Format-Table port, pid, process, path, pathError
}
```

Exit **0** includes successful queries with no matches. **1** signals a collection or watch output error. **2** signals invalid arguments. An inaccessible path can still leave the PID and process name available.

## What the data means

- PortPilot reads local Windows tables. It shows IPv4 TCP listeners and UDP endpoints. A missing entry does not guarantee that a bind will succeed.
- The watcher compares protocol, local address, port and PID. Polling can miss brief changes. After a query error it keeps the last successful snapshot for that protocol.
- Process names and parent PIDs come from a separate snapshot. PIDs can be reused. The common-service label is a hint based on port and protocol.
- The default interval is 1,000 ms. Use `--interval-ms` between 200 and 60,000. The desktop samples once per second.

## Build from source

The source package contains no executables. Use a Visual Studio developer PowerShell with C++20, CMake, MSVC and the Windows SDK. Close any running copies in the build folder before rebuilding.

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\PortPilotDesktop.exe
```

Alternatively, double-click `build-and-run.cmd` for the Visual Studio 2026 Debug build and CLI. To exercise the live history without stopping a service, open a second terminal in the repo root and run `.\build\Release\portpilot_loopback.exe --demo` for the Release build. It opens, releases and rebinds temporary TCP and UDP endpoints on 127.0.0.1.

On Linux, CMake builds the five portable test suites. Windows adds version and loopback tests. The [CI workflow](.github/workflows/build.yml) builds both targets and runs CTest.

## License

[MIT](LICENSE). The portable build includes [third-party notices](third-party/).
