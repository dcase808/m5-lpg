Import("env")
import os
import subprocess

def merge_binaries(source, target, env):
    board = env.BoardConfig()
    build_dir = env.subst("$BUILD_DIR")
    merged_output = os.path.join(build_dir, "m5-lpg-merged.bin")

    esptool_dir = env.PioPlatform().get_package_dir("tool-esptoolpy") or ""
    esptool_py = os.path.join(esptool_dir, "esptool.py")

    if os.path.isfile(esptool_py):
        cmd = [env.subst("$PYTHONEXE"), esptool_py]
    else:
        cmd = [env.subst("$PYTHONEXE"), "-m", "esptool"]

    chip = board.get("build.mcu", "esp32s3")
    flash_mode = env.subst("$BOARD_FLASH_MODE") or "qio"
    f_flash = str(board.get("build.f_flash", "80000000L")).upper().rstrip("L")
    flash_freq = "80m" if f_flash == "80000000" else "40m"
    flash_size = board.get("upload.flash_size", "8MB")

    cmd.extend([
        "--chip", chip,
        "merge_bin",
        "-o", merged_output,
        "--flash_mode", flash_mode,
        "--flash_freq", flash_freq,
        "--flash_size", flash_size,
    ])

    extra_images = env.get("FLASH_EXTRA_IMAGES", [])
    for entry in extra_images:
        if isinstance(entry, (list, tuple)) and len(entry) == 2:
            offset, img_path = entry
            cmd.extend([str(offset), env.subst(str(img_path))])

    app_offset = env.subst("$ESP32_APP_OFFSET") or "0x10000"
    app_bin = str(target[0])
    cmd.extend([app_offset, app_bin])

    print("Merging ESP32-S3 flash image:", " ".join(cmd))
    subprocess.check_call(cmd)
    print("Merged binary ready:", merged_output)

env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_binaries)
