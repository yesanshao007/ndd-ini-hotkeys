"""Package one tested Windows x64 DLL without redistributing the host runtime."""

import argparse
import hashlib
from pathlib import Path
import re
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
REPO = "https://github.com/yesanshao007/ndd-ini-hotkeys"


def check_dll(dll, qt, version):
    # Catch accidental cross-packaging or stale inputs. The runtime test checks loading.
    pe = int.from_bytes(dll[60:64], "little")
    if not dll.startswith(b"MZ") or not dll.startswith(b"PE\0\0\x64\x86", pe):
        raise SystemExit("Expected a Windows x64 binary")
    if not all(name in dll for name in (b"NDD_PROC_MAIN\0", b"NDD_PROC_IDENTIFY\0",
                                        (version + "\0").encode("utf-16-le"))):
        raise SystemExit(f"Expected INI hotkeys v{version}")
    deps = set(re.findall(rb"(?:qt[56](?:core|gui|widgets)|qmyedit_qt[56])\.dll\x00", dll.lower()))
    expected = {(name + ".dll\0").encode("ascii") for name in
                (f"qt{qt}core", f"qt{qt}gui", f"qt{qt}widgets", f"qmyedit_qt{qt}")}
    if deps != expected:
        raise SystemExit(f"Expected Qt {qt} and qmyedit_qt{qt} only, found {sorted(deps)}")


def instructions(qt, version):
    minimum = "3.9.2" if qt == "5" else "3.9.4"
    rollback = (f"也可使用 [v1.4.2]({REPO}/releases/tag/v1.4.2)。" if qt == "5"
                else "若没有 Qt 6 备份，先卸载插件。v1.4.2 仅适用于 Qt 5。")
    return f"""# Notepad-- INI Section 移动插件 v{version} · Qt {qt}

仅适用于 Windows x64 的 Notepad--（Qt {qt}）。开发基准为 3.9.4 正式稳定版，最低维护版本为 {minimum}。更早版本未经验证。

## 安装与回退

1. 完全退出 Notepad--。确认 `Notepad--.exe` 所在目录有 `Qt{qt}Core.dll` 和 `qmyedit_qt{qt}.dll`。如果缺少任一文件，请先核对宿主和插件版本，不要补装或替换运行库。
2. 打开同级的 `plugin` 目录。将原插件备份到该目录以外，只复制本包中的 `ndd_ini_hotkeys.dll` 到 `plugin`。Qt 5 和 Qt 6 两版不可混放。
3. 重启后检查 **插件 → INI Section 移动 {version}** 中的上移和下移命令。
4. 卸载时退出 Notepad-- 并移出该 DLL。回退时只放回与宿主匹配的 Qt {qt} 版备份。{rollback}

## 用随包样例测试

两个样例均可直接打开，测试后无需保存。

- 打开 `01-no-final-newline.ini`，按 `Ctrl+End`，再按一次 `Ctrl+Alt+↑`。段落顺序应为 A、C、B。C 与 B 之间仍有一个空行，文件末尾仍无换行。再按 `Ctrl+Alt+↓` 应恢复原文。
- 打开 `02-final-newline.ini`，按 `Ctrl+End`，连续按两次 `Ctrl+Alt+↑`。段落顺序应为 C、A、B。按一次 `Ctrl+Z` 应回到 A、C、B，再撤销一次应恢复原文。
- 在第二个样例的原始状态下，折叠全部段，把光标放在 C 的标题行，连续上移两次。检查各段保持折叠。展开 C，将光标放在 `first` 行数字中间，按 `Ctrl+Alt+↓` 后按普通 `↓`，光标应落在 C 的 `other` 行同一列。
- 用一份较长的 INI 副本测试折叠后的连续移动，观察横向和纵向滚动位置。

若快捷键无响应，请从插件菜单试用同一命令，并检查组合键是否被其他软件占用。

[正式版校验值及验证状态]({REPO}/releases) · [源码]({REPO}) · [反馈问题]({REPO}/issues)
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--qt", choices=("5", "6"), required=True)
    parser.add_argument("--dll", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, default=ROOT / "build/packages")
    args = parser.parse_args()

    source = (ROOT / "ndd_ini_hotkeys.cpp").read_text(encoding="utf-8")
    match = re.search(r'data->m_version\s*=\s*QStringLiteral\("(\d+\.\d+\.\d+)"\)', source)
    if not match:
        parser.error("Missing plugin version in ndd_ini_hotkeys.cpp")
    version = match[1]
    dll = args.dll.read_bytes()
    check_dll(dll, args.qt, version)

    guide = instructions(args.qt, version).replace("\n", "\r\n")
    files = {
        "ndd_ini_hotkeys.dll": dll,
        "LICENSE": (ROOT / "LICENSE").read_bytes(),
        "INSTALL.md": guide.encode("utf-8-sig"),
        "01-no-final-newline.ini": b"[A]\r\nkey=1\r\n[B]\r\nkey=2\r\n\r\n[C]\r\nkey=3",
        "02-final-newline.ini": b"".join(
            b"[%s]\r\nfirst=01234567890123456789\r\nother=98765432109876543210\r\n" % name
            for name in (b"A", b"B", b"C")),
    }
    args.output_dir.mkdir(parents=True, exist_ok=True)
    package = args.output_dir / f"NddIniHotkeys-v{version}-windows-x64-qt{args.qt}.zip"
    with ZipFile(package, "w") as archive:
        for name, data in files.items():
            # Keep timestamps and the creator platform independent of the build machine.
            entry = ZipInfo(f"{package.stem}/{name}")
            entry.create_system = 3
            archive.writestr(entry, data, compress_type=ZIP_DEFLATED)

    print(hashlib.sha256(dll).hexdigest(), args.dll)
    print(hashlib.sha256(package.read_bytes()).hexdigest(), package)


if __name__ == "__main__":
    main()
