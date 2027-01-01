# H.264 stage diagnostic

> **Hardware status:** checked in emulation only. It is for finding out why
> H.264 capture failed on the v5 kernel. `Check-Tely-H264.cmd` only reads logs.

Use this separately from tely-grab. It never writes to the original tely.h264.
Do not start another stream if the Tely froze, rebooted, lost ADB, or if
tely-grab is still running. Preserve the existing crash log and file first.

## Inspect an existing file (no capture)

From Windows Command Prompt with the same authorized root ADB session:

    adb shell cat /proc/uptime
    adb shell ps | findstr /i tely-grab
    adb shell ls -l /data/local/tmp/tely.h264
    adb push tely-step /data/local/tmp/tely-step
    adb shell chmod 755 /data/local/tmp/tely-step
    adb shell /data/local/tmp/tely-step inspect

If you used an interactive root shell, run the last command from there instead:

    cd /data/local/tmp
    ./tely-step inspect

Inspect reads up to 16 MiB of the existing local file without opening any
camera. It counts candidate Annex B markers, not pictures. Missing headers
can mean a partial stream, different framing, or a stream starting mid-GOP.
An empty or absent file does not identify the failing instruction. The v1
utility creates it before starting the stream and removes it on handled
errors. A system reset may also lose buffered writes.

If nonempty and no longer changing, keep the original. Optionally pull to
a fresh local filename and verify decoding on the PC with FFmpeg:

    adb pull /data/local/tmp/tely.h264 Tely-original-attempt.h264
    ffmpeg -v error -xerror -f h264 -i Tely-original-attempt.h264 -f null NUL

## Controlled follow-up (activates camera)

Only if the unit remained stable, the original process has exited, and logs
are preserved. Point at a non-sensitive test scene. Run just one stage at a
time and stop if there is a fault. Never run concurrent captures.

    adb shell /data/local/tmp/tely-step one
    adb shell /data/local/tmp/tely-step inspect-one

The first command requests 1280x720 H.264 at 30 fps on 1-1:1.0, using
four initial MMAP buffers as in v1. It dequeues one buffer, writes the raw
payload directly to /data/local/tmp/tely-one.h264, then stops the stream.
It does not scan the mapped payload or requeue the returned buffer. The
second command checks the saved file without accessing the camera.

Only after one completes normally, the optional four stage adds three requeues:

    adb shell /data/local/tmp/tely-step four
    adb shell /data/local/tmp/tely-step inspect-four

This uses /data/local/tmp/tely-four.h264. Neither stage records audio, writes
firmware, nor overwrites an existing file. Diagnostic files, including partial
and empty files, are retained. errno=17 means the target already exists.
The poll timeout is 3 seconds per buffer; it cannot interrupt a stuck driver
call. Keep the last console lines, the ADB state and the crash-check output.
Do not repeatedly run a failing stage.

## Implementation

The > prefix marks a pending operation. A marker before an operation is not
proof that it caused the failure. The original tool printed only its first
buffer before continuing to collect up to 60, so that line alone does not
identify which buffer was last processed.

The binary is static ARMv7 Linux EABI. Run sh build.sh with arm-eabi-gcc 4.7
on PATH to rebuild. Tested with synthetic ARM syscall responses for both node
layouts, marker splitting, short writes and errors, not on actual Tely hardware.

SHA-256 tely-step: 58a09b2805eaff5b78c436f169b103184ffc130206b4b2b692a5722acea55728

V4L2 flags: https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/include/linux/videodev2.h
