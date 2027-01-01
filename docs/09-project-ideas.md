# 9. Project ideas

None of these is finished. They're listed from easiest to hardest.

| Idea | Difficulty | What's ready | What's missing |
|---|---|---|---|
| **Wall dashboard or sign** | Easy | HDMI, Android launcher and browser | Testing step 4. The old browser may not open modern websites, so use simple pages you control |
| **Media player** | Easy | HDMI, 1080p output | Testing Kodi 16.1 and HDMI sound |
| **Talking alerts or doorbell chime** | Medium | The speaker works from simple commands | A small program to trigger sounds |
| **Time-lapse camera** | Medium | Photo capture works | A script that takes a photo, copies it and deletes it |
| **Network camera** | Hard | 720p video from the camera, already compressed | A program that streams it continuously |
| **Video phone on your own system** | Hard | Tely's SIP and H.323 apps are still installed | Learning whether they work without Tely's servers |
| **Modern Linux** | Very hard | Starting from memory works, and the pins are mapped | A hardware description for this board, HDMI1 and Wi-Fi drivers |

## A first project: time-lapse

With `tely-grab` installed from step 6, these three commands take one photo, save it and clear the way for the next:

```
adb shell /data/local/tmp/tely-grab jpg720
adb pull /data/local/tmp/tely720.jpg photo-001.jpg
adb shell rm /data/local/tmp/tely720.jpg
```

Repeat them with a new number each time. Once that works by hand, a small script can do it on a schedule.

## Help wanted

- Which socket is HDMI1 and which is HDMI2
- Results from steps 3 and 4 on more units
- Whether Ethernet, Wi-Fi, HDMI sound and HDMI input work on the original software
- Why the 48 kHz microphone mode is noisy
- Why camera video failed on the v5 kernel. Two [test tools](../tools/diagnostics) are ready
- The wiring of the camera's 10-pin cable and the UART header
- Inforce's source code for this board (`MACH_APQ8064_IFC64B0`) and its IT6263 driver

See [Contributing](../CONTRIBUTING.md).
