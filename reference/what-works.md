# What works, and how we know

Tested between 17 and 28 December 2026. "Seen" means an owner saw or heard it, or a log or file from a real unit shows it.

## Original software (kernel 3.4.0-g798d965)

| Item | Result | Evidence |
|---|---|---|
| ADB as root | Works | Seen |
| `fastboot boot` | Works, including with an edited image | Seen: the command line showed each image's own `maxcpus` setting |
| Four cores | Work | [Log](logs/stock-kernel-status.txt): all four CPU counters are above zero |
| Camera modes | 720p maximum | [Output](logs/camera-modes-stock.txt), [USB details](camera-usb-descriptors.md) |
| H.264 video | Works | 60 frames, 1280 x 720, decoded with no errors |
| Speaker | Works | Seen: beeps, WAV files and factory tests 7, 11 and 12 |
| Microphone, 16 kHz | Works | Seen: clear on a computer and on the Tely |
| Microphone, 48 kHz | Noisy | Seen: noisy in every test on the Tely |
| HDMI audio | Link negotiated | The driver log enabled it. Nobody recorded hearing it |

## Custom kernel v5 (3.4.0-g40c971be)

| Item | Result | Evidence |
|---|---|---|
| Android starts | Works | [Log](logs/custom-kernel-v5-status.txt) |
| Four cores at startup | Works | Log: `Brought up 4 CPUs` |
| HDMI2 at 1080p | Works | Seen: the Tely setup app appeared |
| ADB | Works | Seen |
| JPEG photo | Works | Seen |
| H.264 video | Failed once | Streaming started and the first data arrived, then it crashed. Cause unknown |
| HDMI1 | Doesn't work | The bridge chip's driver isn't written |
| Wi-Fi | Doesn't work | The driver isn't in the public source |
| Ethernet | Unclear | The driver loads, no link seen |
| Sound | Not tested | The sound card order is reversed, so `tely-sound` refuses to run |
| Heat at idle | Same as original | Both read about 46 °C |

## Kernel history

| Version | Result | What we learned |
|---|---|---|
| v1 | No picture, no USB | A newer compiler clashed with this old kernel's `memset` function |
| v2 | No picture, no USB | The fix was right, but we still couldn't see what was happening |
| v3 | No visible LED blinks | The LED signal didn't help. Later logs showed the code had run |
| v4 | **First successful start** | Logging over USB showed Android starting. HDMI2 was black |
| v4.1 | HDMI2 picture | The picture was being sent to HDMI1. `prim_display=hdmi_msm` fixed it |
| v4.2 | ADB works | Turning off our logger let Android use USB normally |
| v4.3 | Four cores at startup | `maxcpus=4` |
| v5 | Current version | Removed test code. USB is ready about 6.4 seconds sooner than on v4.3 |

## A correction about the four cores

Early in this project we said the original software leaves two cores off, and that a one-byte edit turns them on. That was wrong. The original kernel **starts** with two and brings up the other two about 30 seconds later. The edit only changes when they start, so you don't need it.
