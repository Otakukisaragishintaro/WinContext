# LockHunter Win11 Menu（中文说明）

**为 LockHunter 便携版补充 Windows 11 新版资源管理器右键菜单的非官方开源项目。**

目标是在 Windows 11 第一层右键菜单中，为以下对象提供“使用 LockHunter 检查占用”入口：

- 文件
- 文件夹
- 本地磁盘
- 可移动磁盘和 USB 存储设备

菜单只负责将所选对象的完整路径传给 LockHunter 并打开其图形界面，不会自动执行解锁、删除、永久删除或结束进程等操作。

> **当前状态：v0.1.0 实验性测试版已发布。** x64 COM DLL 和 MSIX 已通过 Windows CI 编译及 MakeAppx 包验证，但尚未在真实 Windows 11 26H2 设备上完成安装和菜单功能测试。它是测试版，不是正式发行版。

## 技术路线

项目采用微软文档描述的 Windows 11 打包桌面应用扩展方式：

- C++ 原生 COM DLL，实现 `IExplorerCommand`
- Sparse MSIX 包提供应用身份和 COM 注册
- `desktop10:ItemType` 注册文件、文件夹和 Drive 右键上下文

Drive 类型包括资源管理器中的磁盘项目，例如本地盘符和可移动盘符。该注册方式的目标是 Windows 11 新版第一层菜单，而不是传统“显示更多选项”菜单。

## 下载与安装测试

[下载 v0.1.0 Windows x64 测试包](https://github.com/Otakukisaragishintaro/LockHunter-Win11-Menu/releases/download/v0.1.0/LockHunterWin11Menu-Windows-x64.zip)。解压整个 ZIP，确认 LockHunter 位于 `D:\LockHunter v3.4.3.146 LITE\LockHunter64.exe`，然后在 PowerShell 中运行 `Install-Release.ps1`。安装后重启文件资源管理器。卸载运行 `Uninstall-Release.ps1`。

## 系统与开发要求

- Windows 11 22H2（Build 22621）或更高版本
- x64
- Visual Studio 2022 Build Tools，安装“使用 C++ 的桌面开发”
- Windows 10/11 SDK（MakeAppx、SignTool）
- 用户自行准备合法的 LockHunter 64 位便携版

## 配置与构建

1. 修改 `src/Config.h`，将 `LOCKHUNTER_EXE_PATH` 设置为本机 LockHunter64.exe 的完整路径。
2. 在 Windows 上安装所需的 Visual Studio C++ 工具链和 Windows SDK。
3. 运行 `scripts/Build-And-Install.ps1`。
4. 安装后重新打开文件资源管理器；如果菜单未刷新，重启 Explorer 或重新登录。

卸载运行 `scripts/Uninstall.ps1`。卸载不会删除 LockHunter 便携版目录。

详细说明见 [docs/BUILD.md](docs/BUILD.md)。

## 安全说明

- 不捆绑或重新分发 LockHunter 程序文件。
- 不会自动附加 `/unlock`、`/delete`、`/delperm`、`/kill` 或 `/silent` 参数。
- 请先查看 LockHunter 显示的占用信息，再自行决定后续操作。
- 某些操作可能需要管理员权限。
- 本地开发脚本会创建自签名测试证书；生成的 PFX 私钥不得提交到 Git 仓库或公开分发。

## 重要链接

- [English README](../README.md)
- [Build and validation guide](BUILD.md)
- [LockHunter 官方手册](https://lockhunter.com/manual.htm)
- [Microsoft：将文件资源管理器上下文菜单命令添加到打包桌面应用](https://learn.microsoft.com/zh-cn/windows/apps/desktop/modernize/integrate-packaged-app-with-file-explorer)
- [Microsoft：desktop10:ItemType](https://learn.microsoft.com/zh-cn/uwp/schemas/appxpackage/uapmanifestschema/element-desktop10-itemtype)

## 免责声明

LockHunter 是其权利人拥有的产品。本项目为非官方社区工具，与 LockHunter 开发者无隶属、认可或赞助关系。LockHunter 商标及程序文件不属于本项目。
