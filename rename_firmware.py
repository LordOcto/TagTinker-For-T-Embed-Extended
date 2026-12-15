Import("env")
from pathlib import Path
def rename_firmware(source, target, env):
    build_dir = Path(env.subst("$BUILD_DIR"))
    src = build_dir / "firmware.bin"
    dst = build_dir / "TagTinker-T-Embed-V1.4.2.bin"
    if src.exists():
        dst.write_bytes(src.read_bytes())
env.AddPostAction("$BUILD_DIR/firmware.bin", rename_firmware)
