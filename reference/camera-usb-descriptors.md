# Tely 200 MAX64380 USB descriptor map

The camera advertises two independent USB video streaming interfaces and one stereo USB audio capture interface. The largest explicitly described video frame is 1280 × 720. The descriptors do not verify simultaneous streaming, sustained frame rates, actual audio routing or decoding.

**Evidence:** user-supplied `MAX64380-descriptors.bin` from USB path `1-1`, compared with the stock and v5 mode inventories. The camera reported firmware 4.3.25 and configuration `BOARD=tely`, `CAMERA_MODE=SKYPE_BULK`, `BOOTMODE=snor`. Offsets are hexadecimal from byte zero of the file, not from the configuration header.

## Interface and endpoint map

| Interface | Role | IN endpoint | Transfer | Descriptor offset |
|---|---|---|---|---|
| 0 | UVC 1.10 control A | 0x84 | Interrupt, 16 bytes | 0x0023 |
| 1 | Video A | 0x82 | Bulk, 512 bytes | 0x00A7 |
| 2 | UVC 1.10 control B | 0x85 | Interrupt, 8 bytes | 0x012D |
| 3 | Video B | 0x83 | Bulk, 512 bytes | 0x01B1 |
| 4 | USB Audio 1.00 control | None beyond EP0 | Control | 0x05EF |
| 5 | Microphone capture | 0x81 | Asynchronous isochronous | 0x061F |

The USB interface association descriptors at 0x001B, 0x0125 and 0x05E7 group interfaces 0+1, 2+3 and 4+5. The Linux sysfs parents below are the control interfaces, not the data endpoints. The node numbers come from the two live kernel probes, not the binary.

| Video path | Parent | Stock boot | v5 boot | First test |
|---|---|---|---|---|
| A | 1-1:1.0 | /dev/video2 | /dev/video0 | tely-grab h264 |
| B | 1-1:1.2 | /dev/video3 | /dev/video1 | tely-grab jpg |

**Device:** USB 2.00, VID:PID 0b6a:4d52, one configuration, six interface numbers. The configuration declares bus power and 400 mA maximum (0xC8 × 2 mA). This is neither a power measurement nor a daughterboard wiring specification. See [USB endpoint definitions](https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/include/linux/usb/ch9.h) and [kernel power reporting](https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/drivers/usb/core/sysfs.c).

## Video formats and frame sizes

| Stream | Format index | Format | Offset | Frame sizes in descriptor order |
|---|---:|---|---|---|
| A | 1 | MPEG-2 TS | 0x00BF | No individual frame descriptors |
| A | 2 | H.264 | 0x00D6 | 1280×720 |
| B | 1 | YUY2 / YUYV | 0x01CC | 640×480, 160×90, 160×120, 176×128, 320×192, 320×240, 432×240, 624×352, 1280×720 |
| B | 5 | NV12 | 0x033B | 160×120, 320×240, 432×240, 624×352, 640×480, 1280×720 |
| B | 2 | MJPEG | 0x0440 | 640×480, 176×128, 320×192, 320×240, 432×240, 624×352, 960×720, 1280×720 |
| B | 3 | MPEG-2 TS | 0x0581 | No individual frame descriptors |
| B | 4 | H.264 | 0x0598 | 1280×720 |

Both H.264 frame descriptors (0x00F2 and 0x05B4) are identical. They declare 1,000 to 10,000,000 bit/s, default interval 333,333 × 100 ns (about 30 fps), and a continuous interval range of 166,666 to 10,000,000 × 100 ns (about 60 down to 1 fps). This is not a measured bitrate or frame rate. YUY2 at 720p (0x0317) advertises only 10 fps.

The 720p NV12 descriptor (0x0414) is internally inconsistent. At 12 bits/pixel, 1280 × 720 × 1.5 = 1,382,400 bytes per frame. At 60 fps that is 663.552 Mbit/s before overhead, above even the nominal 480 Mbit/s high-speed USB line rate. Its own maximum bitrate field is 165.888 Mbit/s, equivalent to 15 raw frames/s. Do not treat the generic interval range as a throughput guarantee.

**Extra format:** both 0x0A descriptors declare 188-byte transport packets. The [UVC format definitions](https://android.googlesource.com/kernel/common/+/c747c018510514875d9d790dde177c52bba7b679/include/uapi/linux/usb/video.h) label 0x0A MPEG-2 TS. The [3.4 UVC driver](https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/drivers/media/video/uvc/uvc_driver.c) skips it, as does the inspected v5 source. This is a transport format, not proof of an MPEG-2 video codec, multiplexed audio, a particular resolution or successful capture. The blank format lines in the stock inventory are consistent with an unrecognized format but do not identify it conclusively.

## Audio capture

Interface 4 reports a microphone input terminal (0x0601) with two logical channels, followed by a feature unit and USB streaming output terminal. The output terminal sends microphone data to the host. There is no USB speaker playback stream. This does not tell us how many physical microphones exist or whether the channels are beamformed.

Interface 5 alternate 0 is idle. All four active settings carry two-channel Type I PCM, two bytes per sample per channel, 16 valid bits, ALSA S16_LE. Each uses endpoint 0x81 and interval 4. See [USB Audio definitions](https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/include/linux/usb/audio.h) and [Linux USB PCM format handling](https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/sound/usb/format.c).

| Alt | Format offset | Rate | Payload bytes/s | Max packet bytes |
|---|---|---:|---:|---:|
| 1 | 0x0638 | 8,000 Hz | 32,000 | 68 |
| 2 | 0x0664 | 16,000 Hz | 64,000 | 108 |
| 3 | 0x0690 | 24,000 Hz | 96,000 | 148 |
| 4 | 0x06BC | 48,000 Hz | 192,000 | 268 |

For a first speech test, request stereo S16_LE at 16,000 Hz. Five seconds of raw PCM should occupy 320,000 bytes, excluding headers. Identify the ALSA card by name on each boot:

    cat /proc/asound/cards
    cat /proc/asound/MAX64380/stream0
    cat /proc/asound/MAX64380/pcm0c/info

## Video controls

Both camera terminal descriptors (0x0039 and 0x0143) advertise absolute pan/tilt. The processing units (0x004B and 0x0155) advertise brightness, contrast, hue, saturation, sharpness, gamma, gain, power-line frequency and digital multiplier. This follows the [kernel UVC bitmap mapping](https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/drivers/media/video/uvc/uvc_ctrl.c). Control bits do not prove physical motors, optical zoom, or usable control ranges.

| Extension unit | GUID | Descriptor offsets A / B | Raw bitmap bytes A / B |
|---|---|---|---|
| 5 | ba2b92d9-26f2-4294-42ae-e4eb4d68dd06 | 0x0058 / 0x0162 | FF 3F 00 00 / FF 2F 00 00 |
| 12 | df5dcd12-7d5f-4bba-bb6d-4b625add5272 | 0x0075 / 0x017F | FF FF 1F 00 / FF FF 1F 00 |

Unit 5 differs at selector 13. Unit 12 declares 20 controls but sets 21 bitmap bits. Do not infer individual functions or write values based on these bitmaps alone. No dedicated LED control is identified.

## Integrity and interpretation

- **File:** 1,752 bytes. SHA-256: `c8376670ee37c4080aa4ca317d7303ce3cae47e3beeaed44dcb2f2f13e91a61f`.
- **Walk:** 92 length-delimited descriptors consume the entire file. The 18-byte device descriptor plus 1,734-byte configuration matches the file length exactly.
- **Video header discrepancy:** stream A declares and contains 110 class-specific bytes. Stream B declares 1,046 bytes at 0x01BE, but its descriptors from 0x01BA to 0x05DF inclusive occupy 1,062 bytes. The 16-byte difference is internal to the descriptor set, not evidence of a truncated transfer. Walk individual bLength fields when comparing dumps.
- **Resolution conclusion:** all 25 explicit video frame descriptors agree with the named V4L2 modes. No 1920×1080 frame is advertised. A configuration option mentioning 1080p30 is not evidence that the current USB profile exposes it. The descriptors do not establish whether another profile could enable it.
