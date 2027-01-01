# 6. Use the camera

The camera is a small computer of its own. It connects inside the case as a standard USB camera and compresses video by itself, so it works without Tely's app.

**Changes the Tely?** No. It adds a few temporary files that you can delete.

![A picture from the Tely's camera](../images/camera-sample-720p-crop.jpg)

*Part of a frame from a 720p video recorded with the steps below, in a dim room.*

## Copy the program to the Tely

Copy `tools/camera/tely-grab` from this repository into your platform-tools folder, then run:

```
adb root
adb wait-for-device
adb push tely-grab /data/local/tmp/tely-grab
adb shell chmod 755 /data/local/tmp/tely-grab
```

Point the camera at something you don't mind recording.

## Take a photo

```
adb shell /data/local/tmp/tely-grab jpg
```

Wait for a line starting with `Saved`, then copy the photo to your computer:

```
adb pull /data/local/tmp/tely.jpg first-photo.jpg
```

Open `first-photo.jpg`. For a larger picture, use `jpg720` in the first command and `tely720.jpg` in the second.

> [!NOTE]
> We confirmed photos while running the custom kernel from step 8. They should also work on the original software.

## Record a short video

This records about two seconds at 1280 x 720, with no sound. It worked on the original software:

```
adb shell /data/local/tmp/tely-grab h264
adb pull /data/local/tmp/tely.h264 first-video.h264
```

[VLC](https://www.videolan.org/vlc/) on your computer may play this file directly. To turn it into a normal MP4, install [FFmpeg](https://ffmpeg.org/download.html) and run:

```
ffmpeg -framerate 30 -i first-video.h264 -c copy first-video.mp4
```

## Take another

The program won't replace an existing file. Delete the old one first:

```
adb shell rm /data/local/tmp/tely.jpg
adb shell rm /data/local/tmp/tely.h264
```

## Good to know

- **The limit is 720p.** The image sensor is capable of 1080p, but the camera doesn't offer it over USB in its current setup.
- **Errors:** `errno=17` means the file already exists. `errno=13` means you need `adb root`. `errno=16` means another app is using the camera.
- **Don't change the camera's own firmware or settings.** The Tely includes a tool called `mxcam` that can do this. We only used it to read information.

More detail: [all tely-grab options](../tools/camera/tely-grab.md), [all camera modes](../reference/camera-usb-descriptors.md).

**Next:** [7. Use the sound](07-use-sound.md)
