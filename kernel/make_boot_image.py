#!/usr/bin/env python3
"""Build tely200-v5.img from YOUR Tely's boot backup and the v5 kernel.

The Tely startup files (the "ramdisk") belong to Tely's firmware, so this
repository does not include them. This script takes them from your own backup.
It works only on files on your computer. It does not touch the Tely.

Usage: python make_boot_image.py path/to/p07-boot.img
"""
import argparse
import gzip
import hashlib
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
KERNEL_SHA256 = "e544e2b830cd1bd2530788bbe82a6388de4a34fde3250c7295e7833793b23d65"
RAMDISK_SHA256 = "f3ce660de2aeeec52f42c3e29fb523b3d6b987643e1a5c78abe7bcc9a37da24f"
TESTED_SHA256 = "b6e3fbf7d223a7af3bcb274c4812afdb014ca8aa04f9c89b5646f8829990805b"
COMMAND_LINE = (b"console=ttyHSL0,115200,n8 androidboot.hardware=qcom user_debug=31 "
                b"msm_rtb.filter=0x3F ehci-hcd.park=3 maxcpus=4 telylog=0 "
                b"prim_display=hdmi_msm log_buf_len=1M")
PAGE = 2048
LAYOUT = (0x80208000, 0x82200000, 0x80200100, PAGE, 0, 0, 0)


def require(ok, message):
    if not ok:
        sys.exit("STOPPED: " + message)


def round_up(n):
    return (n + PAGE - 1) // PAGE * PAGE


def boot_id(kernel, ramdisk):
    """The standard Android boot image ID. It is a checksum, not a signature."""
    h = hashlib.sha1()
    for part in (kernel, ramdisk, b""):
        h.update(part + struct.pack("<I", len(part)))
    return h.digest()


def unpack(blob):
    require(len(blob) >= PAGE and blob[:8] == b"ANDROID!", "This is not an Android boot image.")
    ksize, kaddr, rsize, raddr, ssize, _, tags, page, x, y = struct.unpack_from("<10I", blob, 8)
    require((kaddr, raddr, tags, page, ssize, x, y) == LAYOUT,
            "The image layout is not the Tely 200 layout.")
    start = PAGE + round_up(ksize)
    require(start + rsize <= len(blob), "The image is cut short. Make the backup again.")
    kernel, ramdisk = blob[PAGE:PAGE + ksize], blob[start:start + rsize]
    require(boot_id(kernel, ramdisk) == blob[576:596],
            "The image's internal checksum is wrong. Make the backup again.")
    try:
        ok = gzip.decompress(ramdisk).startswith(b"07070")
    except (OSError, EOFError):
        ok = False
    require(ok, "The startup files inside the image are not readable.")
    return kernel, ramdisk


def build(donor, kernel):
    _, ramdisk = unpack(donor)
    header = bytearray(donor[:PAGE])
    struct.pack_into("<I", header, 8, len(kernel))
    header[64:576] = COMMAND_LINE.ljust(512, b"\0")
    header[576:596] = boot_id(kernel, ramdisk)
    image = bytes(header)
    for part in (kernel, ramdisk):
        image += part.ljust(round_up(len(part)), b"\0")
    require(len(image) <= 10 * 1024 * 1024, "The new image is too large.")
    require(unpack(image) == (kernel, ramdisk), "The finished image failed its self-check.")
    return image, ramdisk


def main():
    ap = argparse.ArgumentParser(description="Build the v5 test image from your boot backup.")
    ap.add_argument("boot", type=Path, help="your boot partition backup")
    ap.add_argument("--kernel", type=Path, default=HERE / "prebuilt" / "zImage-v5")
    ap.add_argument("--output", type=Path, default=Path("tely200-v5.img"))
    ap.add_argument("--custom-kernel", action="store_true", help="allow a kernel you built")
    ap.add_argument("--unknown-firmware", action="store_true",
                    help="allow startup files that differ from the tested unit (untested)")
    args = ap.parse_args()
    for p in (args.boot, args.kernel):
        require(p.is_file(), "File not found: %s" % p)
    require(not args.output.exists(), "%s already exists. Move it or choose another name." % args.output)

    kernel = args.kernel.read_bytes()
    require(kernel[36:40] == b"\x18\x28\x6f\x01", "The kernel file is not an ARM zImage.")
    require(args.custom_kernel or hashlib.sha256(kernel).hexdigest() == KERNEL_SHA256,
            "The kernel file differs from the tested v5 kernel. Download it again.")
    image, ramdisk = build(args.boot.read_bytes(), kernel)
    require(args.unknown_firmware or hashlib.sha256(ramdisk).hexdigest() == RAMDISK_SHA256,
            "Your Tely's startup files differ from the tested unit. No image was written.")
    with args.output.open("xb") as f:
        f.write(image)
    digest = hashlib.sha256(image).hexdigest()
    print("Wrote %s (%d bytes)\nSHA-256 %s" % (args.output, len(image), digest))
    if digest == TESTED_SHA256:
        print("This is identical to the image tested on real hardware.")
    else:
        print("This is not byte-for-byte the tested image. Treat it as untested.")
    print("Use it only with: fastboot boot %s" % args.output)


if __name__ == "__main__":
    main()
