# PortPilot v0.12.0 for Windows x64

Find which process owns a local port and see which other ports it uses. Select a row in the desktop app, then right-click and choose **只看此 PID** to show all IPv4 listeners and UDP endpoints owned by that PID.

## Highlights

- Sort by port, PID, process, protocol, address or status. Filter exactly with `port:3306` or `pid:9588`.
- See the parent process from the current snapshot, related ports and a hint about common uses of the port.
- Watch endpoints appear and disappear in the desktop history or stream events as JSON Lines from the CLI.

## Run

Download **PortPilot-0.12.0-windows-x64.zip**, extract it and open **PortPilotDesktop.exe**. The desktop interface is in Simplified Chinese. For the English CLI, run `.\PortPilot.exe inspect 3306` from the extracted folder.

The portable executables are unsigned. The tool samples local IPv4 tables and can miss short-lived activity. Some processes restrict path access. A port number alone does not identify the service.

## 中文说明

下载 Windows x64 便携包，完整解压后双击 **PortPilotDesktop.exe**。输入 `port:3306`，右键选择“只看此 PID”，即可查看该进程对应的其他端口。也可以在“变更历史”中查看新增和释放事件。程序未签名，仅检查本机 IPv4，路径权限受限时仍可查看端口和 PID。
