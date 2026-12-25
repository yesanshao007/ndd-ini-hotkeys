# Notepad-- INI Section 快捷键移动插件

把光标放在 `[Section]` 标题或段内任意一行，按 **Ctrl+Alt+↑ / ↓** 与相邻段交换位置。无需选中文本，也不占用剪贴板。光标跟随原段，插件会恢复各段的折叠状态和编辑区的滚动位置。

**[下载 v1.4.2 正式版 · Windows x64](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/download/v1.4.2/NddIniHotkeys-v1.4.2-windows-x64.zip)** · [发布说明及 SHA-256](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/tag/v1.4.2) · [反馈问题](https://github.com/yesanshao007/ndd-ini-hotkeys/issues)

这是适用于 **Windows x64 / Notepad--（Qt 5）** 的第三方插件。v1.4.2 修复了文件末尾没有换行时交换最后两段可能改变空行位置的问题，并改进了移动后的光标定位。

## 版本兼容

开发和测试优先适配 [Notepad-- 最新正式稳定版](https://gitee.com/cxasm/notepad--/releases)，不跟随预览版。只要不影响新版功能、性能、稳定性和使用体验，就尽量保留旧版支持。若兼容旧版需要作出取舍，优先新版，并在此处和发布说明中列出新的最低支持版本及原因。

| Notepad-- 版本 | 当前支持范围 |
| --- | --- |
| [3.9.3](https://github.com/cxasm/notepad--/releases/tag/notepad-v3.9.3) | 当前稳定版，优先开发与测试 |
| [3.9.2](https://github.com/cxasm/notepad--/releases/tag/notepad-v3.9.2) | 当前最低维护版本，保留兼容 |
| 早于 3.9.2 | 未验证，可能可用，不承诺支持 |

Windows 自动化测试使用这两个版本官方便携包中的 Qt 5 和 qmyedit 运行库，检查菜单、快捷键绑定、移动、折叠和撤销。完整窗口中的实际按键、焦点和视图表现需另行验证，最新结果见 [v1.4.2 发布页](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/tag/v1.4.2)。请勿将本插件用于 Qt 6 版。

## 安装与回退

1. 解压正式版 ZIP，取得 `ndd_ini_hotkeys.dll`。如需校验，在 ZIP 所在目录打开 PowerShell，运行 `Get-FileHash .\NddIniHotkeys-v1.4.2-windows-x64.zip`，与发布页的 ZIP 校验值对照。
2. 完全退出 Notepad--。找到与 `Notepad--.exe` 同级的 `plugin` 目录，将已有的同名 DLL 备份到该目录之外，再复制新 DLL。
3. 重启 Notepad--，检查 **插件 → INI Section 移动 1.4.2** 中的上移和下移命令。可先用包内的两个 INI 样例试用，步骤见 `INSTALL.md`。

**卸载或回退**时先退出 Notepad--，删除 `plugin\ndd_ini_hotkeys.dll`，如需回退再放回备份。也可下载已在工作电脑上验证过的 [v1.4.1 正式版](https://github.com/yesanshao007/ndd-ini-hotkeys/releases/tag/v1.4.1)。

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

v1.4.2 中，如果文件末尾没有换行，最后两段之间连续的换行符会保留在段间。例如 `[A]\n\n[B]` 变为 `[B]\n\n[A]`，移回后逐字节恢复原文。空格、Tab 和注释仍随原段移动。

移动后，插件重新记录光标的横向位置，供普通 ↑ / ↓ 导航使用。处理大文件时，插件会复用标题扫描结果，减少全文复制。

## 常见问题

- **菜单找不到**。确认下载的是 Windows x64 包，DLL 直接放在 `plugin` 目录内。如果提示缺少 `VCRUNTIME140_1.dll` 等运行库，请安装或修复 Microsoft Visual C++ 2015–2022 x64 Redistributable。
- **快捷键无响应**。先从插件菜单执行同一命令。若菜单可用，检查显卡驱动或其他软件是否占用组合键。如需改键，可修改 [源码](ndd_ini_hotkeys.cpp)中的两个 `setShortcut(...)` 后自行构建。
- **反馈问题**。在 [Issues](https://github.com/yesanshao007/ndd-ini-hotkeys/issues) 中附上插件版本、Notepad-- 版本、Windows 架构、复现步骤、操作前后的文本和预期结果。注明菜单能否复现、文件末尾是否有换行。请先移除账号、密钥和私人配置。

## 构建与测试

**GitHub Actions** 会在向 `main` 推送或发起 Pull Request 时运行。也可以在 [Actions](https://github.com/yesanshao007/ndd-ini-hotkeys/actions/workflows/build-windows.yml) 选择 **Run workflow** 和目标分支。Windows 作业用 MSVC 运行核心测试、构建 DLL，再核对两版便携包的 SHA-256。[运行库测试](tests/ndd_smoke.cpp)分别加载插件，调用两个入口，检查菜单和快捷键绑定，并在编辑控件中执行段落移动、折叠和撤销。Linux 作业用 AddressSanitizer 和 UndefinedBehaviorSanitizer 检查核心逻辑。

如需测试某次构建，在对应运行的 **Artifacts** 中下载 `ndd_ini_hotkeys-windows-x64`，产物保留 7 天。日常使用请下载正式版。

**Windows 本地构建**需要 Visual Studio 2019 或 2022 的 C++ 桌面开发组件、Qt 5.15.2 MSVC2019 64-bit 和 Qt Creator。打开 [ndd_ini_hotkeys.pro](ndd_ini_hotkeys.pro)，选择对应的 64-bit Kit 和 Release 模式，构建得到 `build\ndd_ini_hotkeys.dll`。默认使用[仓库内的开发包](third_party/ndd108/README.md)，也可用 `NDD_SDK_ROOT` 指定其他路径。只复制插件 DLL，保留 Notepad-- 自带的 Qt 和 qmyedit 文件。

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
