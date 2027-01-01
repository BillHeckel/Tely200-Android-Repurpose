# tely-uvc: list camera modes

> **Hardware status:** ran correctly on both the stock and v5 kernels. See
> [the sample output](../../reference/logs/camera-modes-stock.txt).

Use one Tely 200 running stock or v5. Close any live camera preview first.
Run from Windows Command Prompt with adb on PATH.
The push copies only the small ARM executable into Android's temporary
directory. It does not install an app or change boot partitions.

    adb push tely-uvc /data/local/tmp/tely-uvc
    adb shell chmod 755 /data/local/tmp/tely-uvc
    adb shell /data/local/tmp/tely-uvc > Tely-camera-stock.txt
    type Tely-camera-stock.txt

For the v5 comparison, repeat with Tely-camera-v5.txt as the output filename.
Remove the temporary executable after both tests if desired:

    adb shell rm /data/local/tmp/tely-uvc

The utility lists sysfs names and parent links for video0 through video127.
It only opens /dev/video nodes whose sysfs name matches MAX64380. It uses
read-only, nonblocking opens and four V4L2 queries: QUERYCAP, ENUM_FMT,
ENUM_FRAMESIZES and ENUM_FRAMEINTERVALS. Opening the UVC device may wake
it. No stream is started, no formats or controls are changed and no audio
or video data is read. A set of modes is an advertisement, not a capture test.
No other /dev/video nodes, including HDMI input and WFD, are opened.

Rates are frames per second, sometimes expressed as an exact fraction.
If a node reports busy, close the application using it and repeat. If a
permission error occurs, use the same authorized ADB session you used for
the earlier device checks. Do not change /dev permissions. A name count
alone is not proof that all nodes were successfully opened.

The binary was also checked in ARM emulation with synthetic device replies. Build from the included source with GCC 4.7:

    arm-eabi-gcc -std=gnu99 -marm -march=armv7-a -mfloat-abi=soft -O2 -Wall -fomit-frame-pointer -ffreestanding -fno-builtin -nostdlib -static -Wl,-e,_start,-z,noexecstack,-Ttext=0x11000,-z,max-page-size=4096 -s -o tely-uvc tely-uvc.c

SHA-256 of tely-uvc:
0e1eb1f75895d8b7d986d25cdaa24578591bfa3bba3a791ffa60507943c61718
