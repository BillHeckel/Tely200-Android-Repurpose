# tely-audio: microphone recording

> **Hardware status:** on the stock kernel, 16 kHz recordings are clear. 48 kHz
> recordings are noisy when played on the Tely. New here? Start with
> [the sound guide](../../docs/07-use-sound.md).

Static ARMv7 Linux executable for the stock Tely 200 and v5. No TinyALSA
installation, network, mixer changes, camera programming or flashing.
Only rec16 and rec48 record sound. Use a non-private test scene. Output
remains on the unit until you pull or remove it.

## From Windows Command Prompt

Open a terminal in this folder. Connect one Tely with the root ADB
session used for the camera probe. Start on stock, with video capture idle.

    adb shell id
    adb push tely-audio /data/local/tmp/tely-audio
    adb shell chmod 755 /data/local/tmp/tely-audio
    adb shell /data/local/tmp/tely-audio info

The info command reads /proc/asound/card*/usbid and the matching stream0.
It does not open a PCM node or record. Look for 0b6a:4d52 and verify that the
capture rates include 16000. If there is no match, return the following
output rather than changing device permissions:

    adb shell cat /proc/asound/cards
    adb shell cat /proc/asound/card0/usbid /proc/asound/card1/usbid

## Five-second recording

Run when ready, with a short sound near the left side then near the right.
After the Saved message only, pull the WAV to a fresh local filename:

    adb shell /data/local/tmp/tely-audio rec16
    adb pull /data/local/tmp/tely-mic16.wav Tely-stock-16k.wav
    start "" Tely-stock-16k.wav

Optional second test at 48 kHz:

    adb shell /data/local/tmp/tely-audio rec48
    adb pull /data/local/tmp/tely-mic48.wav Tely-stock-48k.wav
    start "" Tely-stock-48k.wav

From an existing root shell in /data/local/tmp, use ./tely-audio info,
./tely-audio rec16 or ./tely-audio rec48. Files are mode 0600: use root
adbd for pulling root-owned files. No audio upload is needed for diagnostics.

## Interpretation

Both WAV files contain stereo signed 16-bit little-endian interleaved PCM.
At 16 kHz expect 80,000 sample frames, 320,044 bytes including header.
At 48 kHz expect 240,000 frames and 960,044 bytes.

- Peak L/R: maximum absolute amplitude. Zero on both means digital silence.
- Different LR frames: how many stereo pairs differed. Zero means identical
  samples across the recording. Nonzero does not establish microphone count.
- Full-scale frames: at least one channel reached a signed 16-bit endpoint.
  Repeated peaks at full scale may indicate clipping.
- errno=16: capture device busy. Close any application recording audio first.
- errno=17: the device file already exists. Do not mistake it for a new test.
- errno=22: note the failing operation and send the info text.
- errno=32: possible overrun. Retest without concurrent workloads.

When you have verified your local copy, remove only the corresponding test
file before repeating a mode. Use a different PC filename on v5.

    adb shell rm /data/local/tmp/tely-mic16.wav
    adb shell rm /data/local/tmp/tely-mic48.wav

## Implementation and validation

The utility targets PCM device 0 capture only on the first card with the
MAX64380 USB ID. It requests eight 20 ms periods and uses nonblocking
PCM reads with poll. It stops on shortfall rather than padding with silence.
It does not access any playback or mixer node.

The binary was also tested in ARM emulation with synthetic ALSA responses. Tests covered both card indices, both rates, short I/O,
WAV contents and selected errors. Rebuild with arm-eabi-gcc 4.7 on PATH
using sh build-tely-audio.sh. SHA-256 of tely-audio:
74a5ca5afe9d564a269e561c540f2bb7fb06a5361ab77f0b762a8bab17104568

Kernel ABI: https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/include/sound/asound.h
USB card identification: https://android.googlesource.com/kernel/msm/+/android-msm-mako-3.4-kitkat-mr2/sound/usb/proc.c
