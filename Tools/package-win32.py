"""Package the Win32 Release build without copying sample files or font binaries."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
RES = ROOT / "Resources"
ART = RES / "LocalPreview"
APP = "TowerExpedition"


def find_crt():
    base = Path(os.environ["ProgramFiles"]) / "Microsoft Visual Studio/2022"
    paths = list(base.glob("*/VC/Redist/MSVC/*/x86/Microsoft.VC143.CRT"))
    if not paths:
        raise SystemExit("Specify --crt with the path to VS Redist x86/Microsoft.VC143.CRT")
    return max(paths, key=lambda path: path.parents[1].name)


def binary(path):
    data = path.read_bytes()
    offset = struct.unpack_from("<I", data, 60)[0]
    if data[offset:offset + 6] != b"PE\0\0\x4c\x01":
        raise ValueError(f"Expected Windows x86: {path}")
    return data


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--build", type=Path, default=ROOT / "build")
    parser.add_argument("--crt", type=Path)
    args = parser.parse_args()
    release = args.build / "bin" / APP / "Release"
    crt = args.crt or find_crt()
    files = {}
    for name in ("TowerExpedition.exe", "glew32.dll", "zlib1.dll"):
        files[name] = binary(release / name)
    for name in ("msvcp140.dll", "vcruntime140.dll"):
        files[name] = binary(crt / name)
    for role in ("warrior", "ranger", "mage", "priest"):
        path = RES / "Characters" / (role + ".png")
        files[path.relative_to(ROOT).as_posix()] = path.read_bytes()

    expected = {"sprout/grass.png", "sprout/decorations.png", "sprout/player.png",
                "sprout/read_me.txt", "pocket-witch/slime-pink.png", "pocket-witch/mushroom-red.png",
                "pocket-witch/license.txt", "pocket-witch/READ ME.txt"}
    manifest = (ART / "manifest.json").read_bytes()
    files["Resources/LocalPreview/manifest.json"] = manifest
    for row in json.loads(manifest):
        name = row["file"]
        expected.remove(name)
        data = (ART / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != row["sha256"]:
            raise ValueError(f"Different from downloaded pack: {name}")
        files["Resources/LocalPreview/" + name] = data
    if expected:
        raise ValueError(f"Incomplete art manifest: {expected}")

    engine = ROOT / "cocos2d"
    for path in (engine / "licenses").glob("*.txt"):
        files["licenses/" + path.name] = path.read_bytes()
    glew = engine / "external/win32-specific/gles/include/OGLES/GL/glew.h"
    files["licenses/GLEW.txt"] = glew.read_bytes().split(b"#ifndef __glew_h__")[0]
    files["CREDITS.md"] = (ROOT / "Docs/C/release-assets.md").read_bytes().split("## 复核".encode())[0]
    files["CREDITS.md"] = files["CREDITS.md"].replace(
        "[绘制与核验脚本](../../Tools/verify-character-art.py)".encode(),
        "源码中的 Tools/verify-character-art.py".encode()
    ).replace(b"](../../Classes/", b"](https://github.com/ZhiqingDeng692/TowerExpedition/blob/9d5e9a3/Classes/")
    files["START.txt"] = """尖塔远征 · Windows 10/11 x86 课程版
解压整个文件夹，双击 TowerExpedition.exe。请保留旁边的 DLL 和 Resources。
单人模式选择角色、初始遗物和金圈路线。拖牌到目标，或点选卡牌后按提示出牌。
双人模式需两台电脑使用同一版本、接入可互访的局域网。房主先创建房间，
队友填写房主 IPv4 和相同端口（默认 34567），选择不同职业，准备后选择遗物。
素材署名与许可见 CREDITS.md、licenses 及 Resources/LocalPreview 中的原文。
""".encode("utf-8-sig")
    files["SHA256SUMS.txt"] = "".join(
        f"{hashlib.sha256(data).hexdigest()}  {name}\n" for name, data in sorted(files.items())
    ).encode()
    target = args.build / "TowerExpedition-Win32.zip"
    temp = target.with_suffix(".zip.tmp")
    with ZipFile(temp, "w", ZIP_DEFLATED) as archive:
        for name, data in sorted(files.items()):
            archive.writestr(APP + "/" + name, data)
    with ZipFile(temp) as archive:
        if archive.testzip():
            raise ValueError("Archive failed CRC verification")
    temp.replace(target)
    print(target, len(files), "files", target.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
