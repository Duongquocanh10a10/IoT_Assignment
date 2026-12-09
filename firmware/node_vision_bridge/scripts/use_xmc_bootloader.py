"""PlatformIO post-script: install XMC 0x207018-compatible ESP32-S3 bootloader.

Boards using the XMC 16MB flash chip (JEDEC ID 0x20/0x7018, e.g. XM25QH128AHIG)
hit an upstream ESP-IDF bootloader strict-whitelist boot loop (IDF-18657).
This post-script copies `bootloader/bootloader_esp32s3_xmc.bin` over
`$BUILD_DIR/bootloader.bin` and replaces the 0x0000 entry in FLASH_EXTRA_IMAGES
so every `pio run -t upload` boots reliably without manual steps.
"""

import os
import shutil

Import("env")  # noqa: F821

xmc_boot = os.path.join(
    env["PROJECT_DIR"], "bootloader", "bootloader_esp32s3_xmc.bin"
)


def _install_xmc_bootloader(source, target, env):  # noqa: ARG001
    if not os.path.isfile(xmc_boot):
        return
    dst = os.path.join(env.subst("$BUILD_DIR"), "bootloader.bin")
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copyfile(xmc_boot, dst)
    print(f"[XMC-Fix] Installed XMC-compatible bootloader -> {dst}")


if os.path.isfile(xmc_boot):
    updated = []
    for addr, img in env.get("FLASH_EXTRA_IMAGES", []):
        if os.path.basename(str(img)) == "bootloader.bin":
            updated.append((addr, xmc_boot))
        else:
            updated.append((addr, img))
    env.Replace(FLASH_EXTRA_IMAGES=updated)
    env.AddPostAction("$BUILD_DIR/bootloader.bin", _install_xmc_bootloader)
    env.AddPreAction("upload", _install_xmc_bootloader)
