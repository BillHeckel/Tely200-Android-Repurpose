# tely-grab: camera capture

> **Hardware status:** JPEG capture worked on the custom v5 kernel. On the stock
> kernel, H.264 capture saved 60 frames that decoded with no errors. The first
> H.264 attempt on v5 failed. New here? Start with
> [the camera guide](../../docs/06-use-the-camera.md).

Standalone ARMv7 executable for stock and v5. Each invocation activates the
camera only for the requested test. Aim it at a non-sensitive test scene.
It does not capture audio, use the network, install a service or flash the unit.
It changes the active V4L2 mode and frame interval, which may remain selected
until the next application sets them. Close camera previews before testing.

## Windows Command Prompt

Open a terminal in this folder with adb on PATH. Connect one Tely.
Use the same root ADB setup that worked for the rooted v5 inventory.

    adb root
    adb wait-for-device
    adb shell id
    adb push tely-grab /data/local/tmp/tely-grab
    adb shell chmod 755 /data/local/tmp/tely-grab

Check for uid=0. If adb root is unavailable, use the authorized root shell
you used previously. Output is mode 0600, so adb pull also needs root adbd.
Where only the interactive shell is root, a root shell can use
chown shell:shell /data/local/tmp/tely.jpg on that one test file before
pulling it. Do not change camera device permissions.

### First test: one JPEG, no audio

    adb shell /data/local/tmp/tely-grab jpg

Only after the matching Saved /data/local/tmp/... line:

    adb pull /data/local/tmp/tely.jpg Tely-first.jpg
    start "" Tely-first.jpg

The tool requests 640x480 MJPEG at 15 fps and saves the fifth usable JPEG
after checking start/end markers. Some MJPEG streams lack standalone JPEG
tables. If Windows cannot display the image, try FFmpeg:

    ffmpeg -v error -f mjpeg -i Tely-first.jpg -frames:v 1 Tely-decoded.png

### Second test: raw 720p H.264, no audio

    adb shell /data/local/tmp/tely-grab h264
    adb pull /data/local/tmp/tely.h264 Tely-first.h264

If FFmpeg is installed, verify decoding, not just the presence of a file:

    ffmpeg -v error -xerror -f h264 -i Tely-first.h264 -f null NUL
    ffprobe -v error -f h264 -select_streams v:0 -count_frames -show_entries stream=codec_name,width,height,nb_read_frames Tely-first.h264

The request is 1280x720 at 30 fps. The output concatenates up to 60 usable
V4L2 payloads unchanged; they are not necessarily 60 complete frames. This
is not an MP4 and has no container timestamps. SPS, PPS and IDR indicators
are a simple Annex B start-code check within individual buffers, not a decoder.
An absent marker may mean different framing or that the stream started mid-GOP.
Driver fps is negotiated, not measured. The capture loop has a 10-second
budget, 3-second poll timeout and 16 MiB file limit, excluding driver setup
and blocking calls. A short sample may still be saved.

## Additional modes

Mode | USB parent | Request | File in /data/local/tmp
--- | --- | --- | ---
jpg | 1-1:1.2 | MJPEG 640x480 | tely.jpg
jpg720 | 1-1:1.2 | MJPEG 1280x720 | tely720.jpg
h264 | 1-1:1.0 | H.264 1280x720 | tely.h264
h264-alt | 1-1:1.2 | H.264 1280x720 | tely-alt.h264

Run one at a time. If the primary H.264 path fails, try:

    adb shell /data/local/tmp/tely-grab h264-alt
    adb pull /data/local/tmp/tely-alt.h264 Tely-alt.h264

No fixed /dev/video number is assumed. The tool checks the device name,
USB parent and UVC identity. It will not fall back to the HDMI nodes.

## Retry and cleanup

The program refuses to overwrite any existing device file (errno=17).
After verifying a local copy, remove only the corresponding remote sample.
Use different local filenames for stock and v5. For example:

    adb shell rm /data/local/tmp/tely.jpg
    adb shell rm /data/local/tmp/tely.h264

Use the same procedure for tely720.jpg and tely-alt.h264 if created.
When finished, remove the executable with:

    adb shell rm /data/local/tmp/tely-grab

If there is an error, save the console text including node, negotiated mode,
failure stage and errno. For errno=13 check the current shell identity; for
errno=16 close the camera preview. Do not pull an older sample as a new one.
No camera footage is needed for an initial diagnosis.

## Rebuild and validation

With arm-eabi-gcc 4.7 on PATH, run sh build-tely-grab.sh in this folder.
SHA-256 of tely-grab:
477216addda2126c4782e42c5d3815bc42f09fc698124f1cc7fcaee7e81245b2

Tested using emulated ARM Linux calls with synthetic JPEG/H.264 payloads,
both node layouts, and simulated error paths. FFmpeg decoded the synthetic
output.

V4L2 streaming reference: https://docs.kernel.org/userspace-api/media/v4l/capture.c.html
