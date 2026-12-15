# Apres compilation : copie firmware.bin vers TagTinker-T-Embed-V<version>.bin.
Import("env")
from pathlib import Path

version = env.GetProjectOption("custom_version")


def rename_firmware(source, target, env):
    build_dir = Path(env.subst("$BUILD_DIR"))
    src = build_dir / "firmware.bin"
    dst = build_dir / f"TagTinker-T-Embed-V{version}.bin"
    if src.exists():
        dst.write_bytes(src.read_bytes())


env.AddPostAction("$BUILD_DIR/firmware.bin", rename_firmware)
