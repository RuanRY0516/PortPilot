# PortPilot

[English](README.md) · [发布说明](docs/release-v0.12.0.md) · [MIT 许可](LICENSE)

本仓库只包含源码。若要直接运行，请使用 Windows x64 便携包。自行编译请参阅下方的“从源代码构建”。

在 Windows 上检查本机 IPv4 TCP 监听端口和 UDP 端点。可通过菜单或命令行查询 PID、进程名和可执行文件路径。

![按 PID 查看 MySQL 同一进程的两个端口](docs/desktop.webp)

## 桌面版

解压后双击 **PortPilotDesktop.exe**。适用于 Windows 11 x64，使用 Win32 和 C++20。窗口每秒采样一次本机 IPv4 TCP 监听表和 UDP 端点，使用本地时间。程序不需要 Qt。

1. 按 Ctrl+F 输入 3306，按端口号或 PID 精确匹配，也可输入 mysqld 搜索进程，或输入地址片段。Esc 清空搜索。
2. 点击 TCP 或 UDP 筛选协议，单击记录可查看进程路径并复制详情。没有权限时仍显示进程名和 PID。列表可用滚轮、方向键和翻页键浏览。
3. 点击“变更历史”查看本次会话中最近 1,000 条变化。按时间倒序排列。首次采样只建立基线。历史不回查已经退出进程的路径，不导入旧日志。
4. “暂停”停止采样。“刷新”可手动采样一次。暂停期间或采样间隙里发生又消失的变化可能无法识别。采集失败时保留上次有效记录并在底部显示错误码。关闭窗口后清空历史。如需保存日志，请使用下方命令行的 watch --log。

### 查看一个进程的全部端口

例如，在搜索框中输入 `port:3306`，右键单击目标记录，选择“只看此 PID”。筛选框会自动换成实际进程号，如 `pid:9588`，并切换到全部协议。关联端口来自同一 PID 的 IPv4 记录。切换回完整列表请点击搜索框右侧的 ×。

- 单击列标题排序，再点一次反向排序。历史页以采样顺序排列时间，因此跨午夜也能保持顺序。
- 右键可复制端口、PID、进程名或详情。实时列表还可复制关联端口和能够读取的完整路径。进程路径显示“权限不足”时，其余已有信息仍可查看。
- 顶部的 TCP 和 UDP 是全部记录数。进程按非零 PID 去重。变更是窗口打开后观察到的新增和释放次数，忽略首次采样和错误事件。各项统计不随搜索变化。底部显示筛选后的匹配数。
- “常见用途”按协议和端口显示提示，实际进程请看进程列。`0.0.0.0` 表示绑定本机全部 IPv4 地址，单凭这条记录无法确定外部是否可访问。
- 父进程名按快照中的父 PID 查找。父进程可能已退出，PID 也可能被复用。历史记录不反查当前进程。

## 验证释放和重新占用

打开桌面版，清空搜索，选择“变更历史”，然后双击便携包中的 **demo.cmd**。从源码构建时，在项目目录运行 `.\build\Debug\portpilot_loopback.exe --demo`。脚本运行 tools 目录中的 portpilot_loopback.exe，在 127.0.0.1 分别开一个临时 TCP 和 UDP 端口，关闭后再绑定到原端口，每阶段停留约 3 秒。它不向网络发送数据，不改变 MySQL 或其他服务的状态。

观察桌面版里的 portpilot_loopback.exe 记录。测试窗口中的 PASS 表示命令行自检确认了两个协议的 PRESENT、RELEASED 和 OPENED。演示结束时端口还会再释放一次。若临时端口恰好被别的程序占用，可重新测试。自检和桌面窗口独立采样。

## 命令行版

把压缩包完整解压到一个新目录。根目录的 `PortPilot.exe` 是未签名的 Windows x64 预编译程序，双击即可打开菜单。输入 `3` 回车，再输入 `3306` 查询 MySQL 常用端口。在主菜单输入 `0` 退出。选择 `4` 可以持续观察一个端口，端口号留空则观察全部。监控时按 Ctrl+C 退出程序。

在包含该 EXE 的目录打开 PowerShell，以下命令执行后自动退出。

```powershell
.\PortPilot.exe inspect 3306
.\PortPilot.exe scan
.\PortPilot.exe scan tcp
.\PortPilot.exe scan udp
.\PortPilot.exe --help
.\PortPilot.exe --version
```

## 持续观察端口

查询 MySQL 常用端口并保留日志。在解压目录中运行，按 Ctrl+C 退出。

```powershell
.\PortPilot.exe watch 3306 --log
```

默认每秒采样一次，首次显示当前状态，之后只显示变化。终端文本使用本地时间，JSON 和日志使用 UTC（末尾 Z）。记录的是采样发现变化的时间。监控使用 Windows 本机 IPv4 表，不向其他主机发送数据。

| 事件 | 怎么理解 |
| --- | --- |
| PRESENT | 第一次成功采样时已经存在，实际开始时间未知 |
| EMPTY | 第一次成功采样时该协议没有匹配项 |
| OPENED | 新出现的地址、端口与 PID 组合 |
| RELEASED | 之前的组合已消失，同一端口可能仍被其他进程使用 |
| ERROR | 读取该协议失败，保留上次有效结果。相同连续错误只提示一次 |
| RECOVERED | 恢复查询后与上次有效结果比较，中间变化可能丢失 |

### 常用操作

```powershell
# 每秒检查本机全部 IPv4 TCP 监听端口及 UDP 端点
.\PortPilot.exe watch

# 每 500 毫秒检查一次 8080，采样 20 次后退出
.\PortPilot.exe watch 8080 --interval-ms 500 --count 20

# 每个事件输出一行 JSON
.\PortPilot.exe watch 3306 --json

# 读取最近 10 条日志
Get-Content .\portpilot-events.jsonl -Encoding UTF8 -Tail 10 | ConvertFrom-Json
```

`--interval-ms` 接受 200 至 60000，`--count` 指采样轮数，包含第一轮。省略次数时持续运行。有任意一轮采集失败时，有限轮次结束后返回 1。默认不写文件。加 `--log` 会追加到当前工作目录下的 `portpilot-events.jsonl`，每轮刷新，文件不会自动轮转。日志可能包含本机地址和进程名，分享前请检查。

采样间隙内的短暂占用可能漏掉。相同协议、地址、端口和 PID 的多条记录合并为一项。PID 如在两次采样间被复用，可能无法识别进程更替。若只想查看程序路径，请使用 inspect。

## 在 PowerShell 中使用 JSON

在 inspect 或 scan 命令末尾加上 `--json`。以下示例先确认查询成功，再列出 TCP 进程。JSON 使用 UTF-8，旧版 Windows PowerShell 如果出现中文乱码，可在当前窗口先执行 `[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)`。

```powershell
$raw = .\PortPilot.exe inspect 3306 --json
if ($LASTEXITCODE -eq 0) {
    $report = $raw | ConvertFrom-Json
    $report.tcp.rows | Format-Table port, pid, process, path, pathError
}
```

检查单个端口会返回 tcp 和 udp 两个对象。每个对象都有 error 和 rows。error 为 null 且 rows 为空表示该协议未匹配到记录。错误码为数字时说明查询失败。路径无法读取时 path 为 null，原因在 pathError 中。列表扫描不查询路径。报告可能包含个人目录名，公开分享前请检查。

| 退出码 | 含义 |
| --- | --- |
| 0 | 查询完成，包括未找到记录，或正常退出菜单 |
| 1 | 某个协议查询失败，或监控输出、日志写入失败 |
| 2 | 参数有误，说明写入标准错误 |

## 从源代码构建

双击 `build-and-run.cmd`。脚本会使用 Visual Studio 2026 的 CMake、MSVC 和 Windows SDK 编译 x64 Debug 版本，运行七项测试，通过后启动 `build\Debug\PortPilot.exe`。构建出的桌面版位于 `build\Debug\PortPilotDesktop.exe`。重新编译前请关闭该窗口。预编译程序仅随便携包分发。改动源码后请运行 build 下的新版本，重新编译前输入 0 退出菜单，避免 LNK1168。

## 怎样读结果

- `OCCUPIED` 表示本次查询有匹配的 TCP 监听记录或 UDP 端点。同一端口的多条记录都会显示。
- `NOT FOUND` 只说明在相应 IPv4 表中未找到匹配，无法保证绑定成功。扫描不包含 IPv6。
- `Query failed` 后面是 Windows 错误码。单个协议失败时仍显示另一个协议的查询结果。
- 普通权限即可使用。进程名来自快照。目标退出、权限受限或信息变化时，可能显示 `Unknown`、`Access Denied` 或 `Path unavailable`。快照与端口表并非同时读取，PID 可能被复用。

## 从哪个文件开始看

| 文件 | 负责的工作 |
| --- | --- |
| `src/desktop/details.cpp` | 排序、进程关联、地址和服务提示 |
| `src/desktop/table.h` | 表头交互及概览统计 |
| `src/desktop/window.cpp` | 原生 Windows 桌面窗口、菜单与键鼠交互 |
| `src/desktop/drawing.h` | 按显示缩放比例绘制文本和背景 |
| `src/desktop/dashboard.cpp` | 筛选、排序、记录变更历史、保留最后有效快照 |
| `src/main.cpp` | 设置终端输出编码并转交参数 |
| `src/watch.cpp` | 采样周期、时间戳、事件输出和追加日志 |
| `src/watch_state.cpp` | 按协议对比相邻有效快照，识别新增、释放及错误恢复 |
| `src/cli.cpp` | 解析参数、选择协议、返回退出码 |
| `src/json_report.cpp` | 输出 JSON，转义路径和进程名 |
| `src/menu.cpp` | 读取整行、校验端口范围、调度三个操作 |
| `include/models.h` | 端口记录、查询结果和错误码 |
| `src/process_utils.cpp` | 进程快照、路径查询、UTF-8 转换、自动释放句柄 |
| `src/tcp_scanner.cpp`、`src/udp_scanner.cpp` | 分别指定 Windows API 和查询类型 |
| `src/endpoint_table.h` | 两个扫描模块共用的表读取、缓冲区重试、进程匹配和排序 |
| `src/port_inspector.cpp` | 复用扫描模块，筛选目标端口，只为命中的记录查询路径 |
| `src/report.cpp` | 列表和详情的输出格式，TCP 与 UDP 共用详情输出 |

公开接口放在 `include/`，构建版本号只改 CMakeLists.txt 中的 VERSION。修改显示字段时先看 report.cpp，无需改 Windows 查询逻辑。

## 验证

- `core` 使用固定数据测试输入边界、多进程、路径输出、空结果与失败分支。
- `cli` 验证命令行边界、单协议筛选、JSON 转义和查询错误。
- `watch` 验证端口过滤、重复记录、多地址、PID 变化和查询失败后的恢复。
- `dashboard` 使用固定数据测试桌面列表筛选、变化排序、失败保留与历史条数上限。
- `details` 验证精确筛选、排序、关联端口、服务提示及跨午夜排序。
- `version` 在 Windows 上直接启动程序核对版本号。
- `loopback` 只在 Windows 上执行。测试进程在 127.0.0.1 临时建立 TCP 监听和 UDP 端点，核对自己的端口、PID、名称和路径，再验证释放与重新绑定。测试结束自动释放，不发送数据。

如使用 Visual Studio 2026 的开发者 PowerShell，可在本目录单独执行以下步骤。

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DBUILD_TESTING=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
.\build\Debug\PortPilot.exe
```

非 Windows 平台仅构建核心库和模拟数据测试，不生成 Windows 应用程序。

预编译版使用 Zig 0.14.1 的 C++ 工具链交叉编译，第三方运行库声明见 `third-party/`。
