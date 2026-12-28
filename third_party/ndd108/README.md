# Notepad-- 插件开发包最小构建文件

来源：[cxasm/ndd-plugin](https://gitee.com/cxasm/ndd-plugin)，固定提交 `810fab590bbfaf44816570c6e22b632ffd5169e6`。2026-11-13 从该提交的 `ndd108` 目录原样复制以下文件，供 Windows x64 构建本插件使用：

- `include/pluginGl.h`
- `qscint/src/Qsci/*.h`
- `x64/Release/qmyedit_qt5.lib`

未复制开发包中的运行时 DLL、示例插件或其他平台文件。`LICENSE` 是上游仓库同一提交的 GPLv3 许可证文件。QScintilla 头文件还包含 Riverbank Computing 的版权及 GPLv3/商业许可声明，使用时应保留这些文件内声明。完整开发包和更新记录请从上游仓库获取。

关键文件 SHA-256：

| 文件 | SHA-256 |
| --- | --- |
| `include/pluginGl.h` | `2154f5333d74da33c2833191c076c3a3ee3c903bbe41f4c65138b1c966d8d6e9` |
| `qscint/src/Qsci/qsciscintilla.h` | `895fe1dd1ea87fe933c4629dc18dd64d70d4f29acbb4a9d811f13611282b39eb` |
| `x64/Release/qmyedit_qt5.lib` | `588a801c6a01ec29557176af76360a4a10b89988448b6c6076915c3fec07bc1e` |

## Qt 6 构建

两版共用这里的头文件。[Ndd 3.9.4 的插件回调](https://gitee.com/cxasm/notepad--/blob/v3.9.4/src/plugin.h)仍通过 `QWidget*` 获取当前编辑器。上面的 `qmyedit_qt5.lib` 只供 Qt 5 使用。

本项目的 [qmyedit_qt6.def](../../qmyedit_qt6.def) 列出插件和运行库测试所用的 8 个 MSVC x64 导出符号，取自 [Ndd 3.9.4 官方 Qt 6 安装包](https://github.com/cxasm/notepad--/releases/tag/notepad-v3.9.4)的 `qmyedit_qt6.dll`（SHA-256 为 `e96be29c2532534e680da173ff1619078cccac4f19117278faf7d4beddaf590a`）。qmake 构建时用 MSVC 的 `lib.exe` 生成导入库。更新宿主或增加接口时，用 `dumpbin /exports qmyedit_qt6.dll` 复核符号，并用对应发行包重新测试。不要把生成的导入库或宿主 DLL 放进插件 ZIP。
