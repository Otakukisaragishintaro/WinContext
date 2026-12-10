# WinContext（中文说明）

**WinContext 是一个 Windows 11 右键菜单扩展管理器，目标是让传统桌面软件也能拥有新版资源管理器的右键入口。**

项目正在从 LockHunter 专用原型转型为通用工具。未来可以给没有 Windows 11 第一层右键菜单入口的传统软件添加菜单，例如：

- 7-Zip
- 7-Zip ZS
- LockHunter 便携版
- 图像处理、开发辅助及其他自定义 EXE 工具

用户可以配置菜单名称、程序路径、图标、启动参数和适用对象，而不需要为每个程序分别安装一套 COM 扩展或 MSIX。手动浏览选择 LockHunter 的 EXE，或使用“选目录…”指定其所在文件夹时，管理器会自动查找并识别 `LockHunter.exe`、`LockHunter64.exe` 或 `LockHunterPortable.exe`（包括便携版），预填菜单名称、`{selected}` 参数以及文件、文件夹、磁盘适用范围。

## 当前版本：1.1.9.0（Windows x64）

当前版本已包含：
- 分组容器也可以选择所属分组，支持将一个分组嵌套在另一个分组中。
- 编辑分组容器时会显示当前所属分组；候选列表自动排除自身及自己的所有下级分组，避免循环嵌套。
- 资源管理器菜单会将嵌套分组中的末级操作平铺到最外层分组菜单，并以“父分组 / 子分组 / 菜单项”显示完整路径，最多支持八层逻辑层级；不会使用 Windows 不支持的多级 IExplorerCommand 子菜单。配置保存时会拒绝自我引用、循环引用和无效父分组。
- 批量分组操作也支持移动分组容器；会跳过可能造成循环嵌套的项目。

- C++ 原生 IExplorerCommand COM 扩展
- Sparse MSIX 包和 Windows 11 资源管理器菜单注册
- UAC 权限请求、证书信任和卸载流程
- 原生 Win32 GUI 安装器原型
- 7-Zip / 7-Zip ZS 独立级联菜单入口（每个入口直接枚举操作项，避免 Windows 不支持的多层 IExplorerCommand 子命令）：添加到压缩包对话框、快速创建 7z / ZIP、解压文件对话框、解压到此处、解压到以压缩包命名的文件夹、测试和打开压缩包
- 根据文件扩展名控制解压和打开操作的可见性

**1.1.1.0 基线已通过 Windows x64 CI 构建、原生回归测试、MSIX 打包和签名验证，并已在 Windows 11 26H2 上完成实际安装测试。1.1.2.0 增加 LockHunter 便携版目录识别；1.1.7.0 保持 LockHunter 为独立的一级菜单命令，并新增不需要 EXE 路径的分组容器及用户自定义分组；1.1.8.0 增加安全的嵌套分组，并在 Explorer 单层菜单中按完整分组路径平铺显示；1.1.9.0 新增关于窗口和完整项目文档。嵌套分组已经过实际测试并确认正常。** 已确认 7-Zip / 7-Zip ZS 的解压操作可以正常工作。此版本通过独立的一级 Explorer 命令入口实现两个级联菜单，避免使用 Windows 资源管理器不支持的多层 IExplorerCommand 子命令。其他较少使用的操作及不同第三方 Shell 扩展组合仍建议按实际环境继续验证。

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

## 1.1.9.0 新增与修复内容

- 分组容器现在可以设置所属分组，支持分组嵌套。
- 编辑分组容器时显示当前父分组，并从候选项中排除自身和所有下级分组。
- 资源管理器扩展递归收集嵌套分组的末级操作，并在最外层分组菜单中按“父分组 / 子分组 / 菜单项”平铺显示，最多支持八层；分组无可见末级操作时仍会隐藏。
- 配置保存会校验父分组是否存在，并拒绝自我引用、循环引用和超过支持深度的层级。
- 批量所属分组操作现在也可移动分组容器；遇到会造成循环嵌套的移动时会跳过并提示数量。
- 保留此前批量分组下拉框的布局和标签修复。
- 管理器新增“关于”窗口，显示 WinContext 名称、版本号、WNCAL 1.0 非商业署名许可证和 GitHub 仓库地址。
- 新增“打开 GitHub 仓库”按钮，可直接打开项目主页。
- 完整整理源码注释、中文和英文项目说明、架构文档、构建指南、贡献指南和更新日志。
- Windows x64 发布 ZIP 附带中英文 README、CHANGELOG 和 WNCAL 1.0 许可证，便于离线查看项目说明。

- 左侧菜单列表支持 Ctrl / Shift 多选，并提供全选、取消选择。
- 可对多个选中项批量移动到指定分组，也可以批量移回独立的 WinContext 菜单。
- 支持批量启用 / 停用和批量删除；删除分组时，其未被删除的子项会保留并移回独立菜单。
- 修复保存后所属分组下拉框短暂变为空白的问题：刷新列表后立即恢复当前项目的真实分组选择。
- 修复 7-Zip / 7-Zip ZS 分组容器不保存 EXE 路径后，重启管理器时子菜单程序路径被错误截断为 `7zFM.exe`、`7z.exe` 等文件名的问题。
- 现在优先使用子菜单操作项自身保存的完整路径；仅在旧版分组确实存在有效 EXE 路径时才使用旧路径迁移。
- 新增回归测试，覆盖无 EXE 分组下 `7zFM.exe` 完整路径的保存与重新加载。

- LockHunter 不再嵌套在 WinContext 菜单中。
- 作为独立的一级右键命令显示，点击即可执行，不需要再悬停展开第二层。
- 普通未分组的自定义程序仍保留在 WinContext 菜单中，7-Zip / 7-Zip ZS 继续使用各自独立的级联菜单。
- 7-Zip / 7-Zip ZS 分组容器不再保存目标 EXE；具体 EXE 只保存在各个操作项中。
- 新增“新建分组”功能，最多支持 16 个用户自定义分组。顶层分组拥有独立的一级菜单入口；嵌套分组的末级操作显示在顶层分组菜单中，并带有完整的分组路径，不产生 Windows 不支持的多级子菜单。
- 编辑普通菜单项或分组容器时，都可通过“所属分组”下拉框调整父分组；分组容器可以嵌套，也可以移回顶层。

## 1.1.2.0 新增内容

- 在配置管理器中增加“选目录…”按钮，可直接选择 LockHunter 便携版所在文件夹。
- 自动查找 `LockHunter64.exe`、`LockHunter.exe` 或 `LockHunterPortable.exe`。
- 识别后自动填写菜单名称、`{selected}` 参数及文件、文件夹、磁盘适用范围。

## 当前正式版本

WinContext 1.1.9.0 Windows x64 安装包可从 [GitHub Releases](https://github.com/Otakukisaragishintaro/WinContext/releases) 下载。
- [直接下载 WinContext-Windows-x64.zip](https://github.com/Otakukisaragishintaro/WinContext/releases/download/v1.1.9/WinContext-Windows-x64.zip)
- [项目源码与问题反馈](https://github.com/Otakukisaragishintaro/WinContext)
- 项目采用 WNCAL 1.0 非商业署名许可证，详见仓库中的 `LICENSE` 文件。任何允许的非商业再利用或再发布都必须注明原作者 **Otakukisaragishintaro** 并链接本仓库；未经事先书面许可，严禁出售、转售、收费分发、捆绑进付费产品或用于其他商业用途。该许可属于源码可见许可证，不是 OSI 认可的开源许可证。
- 发布 ZIP 包含管理器、MSIX、公开测试证书、安装/卸载脚本、中英文说明和更新日志。
- 解压完整 ZIP 到固定目录，保持管理器、MSIX、证书和脚本在同一目录，再运行 `WinContextManager.exe`。

## 关于 WinContext

管理器主窗口右上角的“关于”按钮会打开关于窗口，显示产品名称、版本号、WNCAL 1.0 非商业署名许可证和本项目 GitHub 地址。点击“打开 GitHub 仓库”即可访问：

https://github.com/Otakukisaragishintaro/WinContext

## 源码使用与参与贡献

- 许可证：WinContext 非商业署名许可证（WNCAL）1.0，见 [LICENSE](../LICENSE)。
- 项目源码、问题反馈和版本发布：[Otakukisaragishintaro/WinContext](https://github.com/Otakukisaragishintaro/WinContext)。
- 贡献代码前请阅读 [贡献指南](../CONTRIBUTING.md)、[架构说明](ARCHITECTURE.md) 和 [构建指南](BUILD.md)。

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
- [x] 无 EXE 的分组容器、用户自定义分组及菜单项分组管理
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
