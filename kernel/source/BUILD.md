# Rebuilding the Tely 200 v5 kernel

These files are for a Tely 200 (board IFC64B0) with its original Android
installation. The source changes are under the kernel license in COPYING. The
Tely startup files (ramdisk) are not included. No additional installation is needed on the target.

## Source choices

Use exactly one patch, applied with git apply from a clean source checkout.
Both diffs have been checked against their base trees and reproduce the same
source tree, 56fbb5e4c0c7a64817622e320c974958038e4579.

- **qualcomm-to-tely-v5.patch** starts at Qualcomm revision
  7afc0a7043d103e831b9060c52088b4cb6f44b56 of
  [Linux MSM](https://git.codelinaro.org/clo/la/kernel/msm).
  This consolidated diff already includes the Inforce changes from the
  [IFC6410 release](https://github.com/pramod-ifc/inforce-ifc6410-rel3.1)
  and Tely board port. Do not apply the Inforce series a second time.
- **v4-to-v5.patch** starts at the Tely source used for v4 through v4.3,
  60d30121. It changes board-8064.c only. The command line is part of the
  boot image and is supplied separately by make_boot_image.py.

Packaged build commit: 40c971bef33cdfa6923edd62ea3d0c9714d07f1b.
This is a local release identifier, not a public upstream branch.

## Build

Use a Linux host, GNU make and the [Android ARM EABI GCC 4.7 toolchain](https://android.googlesource.com/platform/prebuilts/gcc/linux-x86/arm/arm-eabi-4.7).
Set SRC to this `kernel/source` directory, OUT to an empty output directory
and TC to the compiler prefix. Example starting at the Qualcomm revision:

~~~sh
SRC=/path/to/this/repo/kernel/source
OUT=/path/to/kernel-output
TC=/path/to/arm-eabi-4.7/bin/arm-eabi-
git apply --check "$SRC/qualcomm-to-tely-v5.patch"
git apply "$SRC/qualcomm-to-tely-v5.patch"
mkdir -p "$OUT"
cp "$SRC/tely200.config" "$OUT/.config"
make O="$OUT" ARCH=arm CROSS_COMPILE="$TC" CC="${TC}gcc" HOSTCFLAGS="-O2 -fcommon -w" oldconfig
make O="$OUT" ARCH=arm CROSS_COMPILE="$TC" CC="${TC}gcc" HOSTCFLAGS="-O2 -fcommon -w" -j2 zImage modules
python3 "$SRC/../make_boot_image.py" /path/to/p07-boot.img --custom-kernel --kernel "$OUT/arch/arm/boot/zImage" --output local-v5.img
~~~

The packer takes the Tely startup files from your own boot backup. It checks the
layout, the startup files and the finished image, and will not overwrite an
existing file. A local rebuild can have a different release suffix, timestamp
and checksum from the prebuilt kernel. Keep each build's System.map and modules
with that build. Do not replace the modules installed on the Tely.
