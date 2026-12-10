# WinContext（中文说明）

**WinContext 是一个 Windows 11 右键菜单扩展管理器，目标是让传统桌面软件也能拥有新版资源管理器的右键入口。**

项目正在从 LockHunter 专用原型转型为通用工具。未来可以给没有 Windows 11 第一层右键菜单入口的传统软件添加菜单，例如：

- 7-Zip
- 7-Zip ZS
- LockHunter 便携版
- 图像处理、开发辅助及其他自定义 EXE 工具

用户可以配置菜单名称、程序路径、图标、启动参数和适用对象，而不需要为每个程序分别安装一套 COM 扩展或 MSIX。手动浏览选择 LockHunter 的 EXE，或使用“选目录…”指定其所在文件夹时，管理器会自动查找并识别 `LockHunter.exe`、`LockHunter64.exe` 或 `LockHunterPortable.exe`（包括便携版），预填菜单名称、`{selected}` 参数以及文件、文件夹、磁盘适用范围。

## 当前候选版本：1.1.3.0（Windows x64）

当前版本已包含：

- C++ 原生 IExplorerCommand COM 扩展
- Sparse MSIX 包和 Windows 11 资源管理器菜单注册
- UAC 权限请求、证书信任和卸载流程
- 原生 Win32 GUI 安装器原型
- 7-Zip / 7-Zip ZS 独立级联菜单入口（每个入口直接枚举操作项，避免 Windows 不支持的多层 IExplorerCommand 子命令）：添加到压缩包对话框、快速创建 7z / ZIP、解压文件对话框、解压到此处、解压到以压缩包命名的文件夹、测试和打开压缩包
- 根据文件扩展名控制解压和打开操作的可见性

**1.1.1.0 基线已通过 Windows x64 CI 构建、原生回归测试、MSIX 打包和签名验证，并已在 Windows 11 26H2 上完成实际安装测试。1.1.2.0 增加 LockHunter 便携版目录识别；1.1.3.0 将 LockHunter 改为独立的一级菜单命令，正在进行最终构建验证。** 已确认 7-Zip / 7-Zip ZS 的解压操作可以正常工作。此版本通过独立的一级 Explorer 命令入口实现两个级联菜单，避免使用 Windows 资源管理器不支持的多层 IExplorerCommand 子命令。其他较少使用的操作及不同第三方 Shell 扩展组合仍建议按实际环境继续验证。

## 目标功能

1. 选择任意兼容的 EXE 程序。
2. 自定义右键菜单显示名称和图标。
3. 自定义启动参数，并支持选中路径等变量。
4. 为文件、文件夹、磁盘和可移动设备分别设置适用范围。
5. 管理多条菜单配置：添加、编辑、启用、禁用、删除。
6. 支持多个选中对象，并明确每个工具的多选传参规则。
7. 导入和导出配置，方便备份和迁移。

不同软件的命令行参数并不相同，WinContext 不会擅自假定 7-Zip 与 7-Zip ZS 的参数完全一致；用户可以为每个配置单独设置参数模板。

## 目标架构

- **GUI 管理器**：管理多个软件菜单配置。
- **配置存储**：保存菜单标题、程序路径、图标、参数模板和适用对象。
- **共享 COM 执行器**：由同一套 Explorer 扩展读取配置并启动对应程序。
- **Sparse MSIX**：提供 Windows 11 包身份和 COM 注册。
- **安装与证书管理**：管理本项目的 MSIX 安装、更新、卸载和测试签名证书。

项目自己的签名证书可以用于签署本项目连续版本的 MSIX，但它不是 7-Zip、7-Zip ZS 或其他第三方程序的通用证书，也不会替第三方程序签名。

## 1.1.3.0 新增内容

- LockHunter 不再嵌套在 WinContext 菜单中。
- 作为独立的一级右键命令显示，点击即可执行，不需要再悬停展开第二层。
- 普通自定义程序仍保留在 WinContext 菜单中，7-Zip / 7-Zip ZS 继续使用各自独立的级联菜单。

## 1.1.2.0 新增内容

- 在配置管理器中增加“选目录…”按钮，可直接选择 LockHunter 便携版所在文件夹。
- 自动查找 `LockHunter64.exe`、`LockHunter.exe` 或 `LockHunterPortable.exe`。
- 识别后自动填写菜单名称、`{selected}` 参数及文件、文件夹、磁盘适用范围。

## 现有测试版

[v0.1.4 Windows x64 原型下载](https://github.com/Otakukisaragishintaro/LockHunter-Win11-Menu/releases/download/v0.1.4/LockHunterWin11Menu-Windows-x64.zip)

该版本仅用于验证原有 LockHunter 专用方案。请不要把它误认为已经支持任意程序的通用版本。

## 开发路线

- [x] 原生 Windows 11 IExplorerCommand 原型
- [x] Sparse MSIX 打包和 COM 注册
- [x] UAC 安装、卸载和测试证书管理
- [x] 原生 GUI 安装器原型
- [x] 移除 LockHunter 专用执行逻辑，改为配置驱动
- [x] 定义可版本化的多菜单配置格式
- [x] 支持多个程序配置及多选文件
- [x] GUI 添加、编辑、启用、禁用和删除菜单
- [x] 安全的参数变量展开和 Windows 命令行转义
- [x] 提供 7-Zip、7-Zip ZS 级联压缩 / 解压操作菜单及 LockHunter 配置模板
- [x] 手动选择 LockHunter / LockHunter 便携版 EXE 或所在目录时自动适配菜单配置
- [ ] 配置导入、导出及旧版配置迁移
- [x] 在 Windows 11 26H2 上验证安装更新及 7-Zip / 7-Zip ZS 解压流程
- [ ] 扩展验证全部操作、不同文件类型和第三方 Shell 扩展组合

## 安全原则

- 默认以当前用户权限启动用户配置的程序，不自动提权。
- 不自动添加解锁、删除、结束进程等破坏性参数。
- 参数模板应可查看、可编辑，不能作为任意脚本执行。
- 卸载 WinContext 不删除或修改用户的第三方软件。
- Explorer 菜单回调必须保持轻量，不能在菜单构建时扫描磁盘或执行耗时任务。

## 免责声明

Windows、7-Zip、7-Zip ZS 和 LockHunter 均为其各自权利人的商标或产品。本项目是独立社区项目，与上述软件开发者无隶属、认可或赞助关系。
