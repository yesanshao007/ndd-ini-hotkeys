# Notepad-- INI Section 快捷键移动插件

把光标放在 `[Section]` 标题或段内任意一行，按 **Ctrl+Alt+↑ / ↓** 与相邻段交换位置。无需选中文本，也不占用剪贴板。光标跟随原段，插件会恢复各段的折叠状态和编辑区的滚动位置。

**v1.5.0 · Windows x64**　[下载 Qt 6 版](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/download/v1.5.0/NddIniHotkeys-v1.5.0-windows-x64-qt6.zip) · [下载 Qt 5 版](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/download/v1.5.0/NddIniHotkeys-v1.5.0-windows-x64-qt5.zip) · [发布说明及 SHA-256](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/tag/v1.5.0) · [反馈问题](https://github.com/yesanshao007/ndd-ini-hotkeys/issues)

## 选哪个包

**使用 Ndd 3.9.4 的 Qt 6 安装版，请下载 Qt 6 包。** v1.4.2 及以前的插件依赖 Qt 5，切换宿主后须更换 DLL。v1.5.0 起两版使用同一套移动逻辑和快捷键，分别编译。

| Notepad--（Windows x64） | 与 `Notepad--.exe` 同目录的文件 | 插件 ZIP 后缀 | v1.5.0 最低维护版本 |
| --- | --- | --- | --- |
| 3.9.4 Qt 6 插件版 | `Qt6Core.dll` 和 `qmyedit_qt6.dll` | `-qt6.zip` | 3.9.4 |
| 3.9.4 常规插件版、便携版，以及 3.9.3 和 3.9.2 的 Qt 5 版 | `Qt5Core.dll` 和 `qmyedit_qt5.dll` | `-qt5.zip` | 3.9.2 |

[3.9.4 官方发布页](https://github.com/cxasm/notepad--/releases/tag/notepad-v3.9.4)列出了这两种安装包。若目录里同时有两套运行库，请按实际安装的版本选择，建议分目录安装。不要从其他版本补拷 Qt 或 qmyedit 文件。

## 安装与回退

1. 解压对应的 ZIP。可在 PowerShell 中用 `Get-FileHash .\NddIniHotkeys-v1.5.0-windows-x64-qt6.zip` 校验并与发布页对照，Qt 5 请改用对应文件名。
2. 完全退出 Notepad--。找到与 `Notepad--.exe` 同级的 `plugin` 目录，将原插件备份到该目录之外。两个包内的插件都叫 `ndd_ini_hotkeys.dll`，**只放与宿主匹配的一份**，勿改名并存。
3. 重启后检查 **插件 → INI Section 移动 1.5.0** 中的上移和下移命令。可用包内两个 INI 样例试用，步骤见 `INSTALL.md`。

**卸载或回退**时先退出 Notepad--，移出 `plugin\ndd_ini_hotkeys.dll`。如有同一 Qt 主版本的备份可放回。Qt 5 可回退到 [v1.4.2](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/tag/v1.4.2)，该版曾在 Windows x64 的 Ndd 3.9.3 上通过实机验证。Qt 6 首次提供支持，没有旧版可回退时请卸载插件。

## 版本兼容

以 [Notepad-- 最新正式稳定版](https://gitee.com/cxasm/notepad--/releases)为开发基准，当前为 3.9.4。Qt 6 从提供官方 Windows x64 插件安装包的 3.9.4 开始维护，Qt 5 保留 [3.9.3](https://github.com/cxasm/notepad--/releases/tag/notepad-v3.9.3) 和 [3.9.2](https://github.com/cxasm/notepad--/releases/tag/notepad-v3.9.2) 的回归测试。更早版本未经验证。如兼容旧版会影响新版的功能、正确性、性能、稳定性、使用体验或可维护性，优先新版，并在此处和发布说明中说明下限及原因。

## 使用

| 操作 | 快捷键 |
| --- | --- |
| 当前 Section 上移 | `Ctrl+Alt+↑` |
| 当前 Section 下移 | `Ctrl+Alt+↓` |
| 撤销一次文本移动 | `Ctrl+Z` |

例如，光标在 `port=8080` 中，按一次 `Ctrl+Alt+↑` 后，整个 `[Server]` 段移到 `[Client]` 前。

```ini
[Client]
timeout=30
[Server]
port=8080
```

- **移动范围**从标题行开始，到下一个标题行之前结束。键值、注释和空行通常一起移动。标题上方的注释属于前一段。第一段之前的内容始终留在原位。
- **标题**允许前置空格或 Tab，方括号内的名称不能为空。右括号后可有空格、Tab 或以 `;`、`#` 开头的注释。重名段按位置区分。把 `[文字]` 当作普通内容的文件可能被误识别。
- **第一段无法上移，最后一段无法下移**。插件不会修改只读文档、含 NUL 字节的文档或超过 64 MiB 的文档。
- **折叠和撤销**相互独立。`Ctrl+Z` 恢复文本，折叠状态不属于文本撤销记录。移动单行请使用 Notepad-- 自带功能。折叠按钮保留原有用途，不支持拖动换段。

### 文件末尾与光标

插件保留 UTF-8 BOM，支持 CRLF、LF 和 CR。文件末尾有换行时，从末尾连续上移会一直移动同一段。

从 v1.4.2 起，如果文件末尾没有换行，最后两段之间连续的换行符会保留在段间。例如 `[A]\n\n[B]` 变为 `[B]\n\n[A]`，移回后逐字节恢复原文。空格、Tab 和注释仍随原段移动。

移动后，插件重新记录光标的横向位置，供普通 ↑ / ↓ 导航使用。处理大文件时，插件会复用标题扫描结果，减少全文复制。

## 常见问题

- **菜单找不到**。先按上表核对 Qt 主版本，检查 DLL 是否直接放在 `plugin` 目录内。如果提示缺少 `VCRUNTIME140_1.dll` 等运行库，请安装或修复 Microsoft Visual C++ 2015–2022 x64 Redistributable。
- **快捷键无响应**。先从插件菜单执行同一命令。若菜单可用，检查显卡驱动或其他软件是否占用组合键。如需改键，可修改 [源码](ndd_ini_hotkeys.cpp)中的两个 `setShortcut(...)` 后自行构建。
- **反馈问题**。在 [Issues](https://github.com/yesanshao007/ndd-ini-hotkeys/issues) 中附上插件版本、Notepad-- 版本、Qt 主版本、Windows 架构、复现步骤、操作前后的文本和预期结果。注明菜单能否复现、文件末尾是否有换行。请先移除账号、密钥和私人配置。

## 构建与测试

[GitHub Actions](https://github.com/yesanshao007/ndd-ini-hotkeys/actions/workflows/build-windows.yml) 在向 `main` 推送、发起 PR 或手动运行时分别构建两个包。Windows 作业用 MSVC 测试核心逻辑，[校验并解包官方发行文件](tests/windows-runtime.ps1)，从搜索路径中移除构建套件后运行以下检查。

- **宿主加载**。分别启动 3.9.4 的 Qt 5 和 Qt 6 插件版，检查窗口和进程加载的插件路径。
- **运行库与编辑控件**。[测试程序](tests/ndd_smoke.cpp)使用对应版本自带的 Qt 和 qmyedit，调用插件入口，检查菜单、快捷键绑定、双向移动、折叠与撤销。Qt 5 额外覆盖 3.9.3 和 3.9.2 便携包的运行库。

Linux 作业用 AddressSanitizer 和 UndefinedBehaviorSanitizer 检查核心逻辑。自动化不能确认完整窗口中的实际按键、焦点或滚动体验，实机记录见[发布说明](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/tag/v1.5.0)。

如需测试某次构建，在对应运行的 **Artifacts** 中按 Qt 版本下载 `ndd_ini_hotkeys-windows-x64-qt5` 或 `ndd_ini_hotkeys-windows-x64-qt6`，解压后取得插件 ZIP。产物保留 7 天。

**Windows 本地构建**使用 Visual Studio 2022 的 C++ 桌面开发组件和 Qt Creator。打开 [ndd_ini_hotkeys.pro](ndd_ini_hotkeys.pro)，选择 Qt 5.15.2 或 Qt 6.6.0 的 MSVC2019 64-bit Kit，使用独立构建目录和 Release 模式。输出分别为 `build\qt5\ndd_ini_hotkeys.dll` 和 `build\qt6\ndd_ini_hotkeys.dll`。默认使用[仓库内的开发包](third_party/ndd108/README.md)，也可用 `NDD_SDK_ROOT` 指定路径。Qt 6 构建会从 [导出符号清单](qmyedit_qt6.def)自动生成导入库。

如需打包，用 Python 3 运行 `python scripts/package.py --qt 6 --dll build/qt6/ndd_ini_hotkeys.dll`。打包 Qt 5 时将两处 6 改为 5。ZIP 位于 `build/packages`，只含插件 DLL、许可证、安装说明和测试样例。

**单独测试移动逻辑**无需 Qt，macOS 和 Linux 可在仓库根目录执行以下命令。

```sh
c++ -std=c++17 -Wall -Wextra -Wpedantic section_move_test.cpp -o section_move_test
./section_move_test
```

[核心测试](section_move_test.cpp)覆盖文件末尾、混合换行、BOM、中文、同名段、光标跟随和反向移动。运行成功时退出码为 0。

### Windows 实机复验

| 在测试副本上操作 | 预期结果 |
| --- | --- |
| 折叠全部段，从最后一段连续上移，再按一次 `Ctrl+Z` | 各段保持折叠，视图不跳到文件末尾，撤销只恢复最后一次文本移动 |
| 在以换行结尾的文件中，把光标放到文件末尾并连续上移 | 每次移动同一段 |
| 打开末尾无换行、最后两段间有空行的文件，上移末段再下移 | 空行留在段间，移回后与原文件完全一致 |
| 把光标放在长行中间，移动该段后按普通 ↑ 或 ↓ 到另一条等长行 | 光标保持原来的横向位置 |

## 许可证与来源

本项目自有源码按 [GPL-3.0-only](LICENSE) 发布。对应版本的源码归档可在发布页下载。[Notepad--](https://gitee.com/cxasm/notepad--) 与本插件分别发布。仓库包含 [Notepad-- 官方插件项目](https://gitee.com/cxasm/ndd-plugin)的最小构建文件，保留上游许可证及文件内声明，详见[来源和校验值](third_party/ndd108/README.md)与[上游许可证](third_party/ndd108/LICENSE)。
