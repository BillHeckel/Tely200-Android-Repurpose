# Audio crossover test

> **Hardware status:** built and checked in emulation. No hardware results yet.

This is a companion to tely-sound v5 on stock firmware. It converts the two
existing recordings locally. It does not play sound, open a microphone,
change mixer controls, modify firmware, or need network access. No recorded
audio is included. The four new files contain copies of your audio.

## Setup

Leave the original tely-mic16.wav and tely-mic48.wav from tely-audio in
/data/local/tmp along with tely-sound v5. Both files must be the original
five-second stereo S16_LE captures with 44-byte headers. Allow 4 MB free.
With one root ADB unit connected, in Windows Command Prompt:

    adb push tely-cross /data/local/tmp/
    adb shell chmod 755 /data/local/tmp/tely-cross
    adb shell

Inside the Tely root shell:

    cd /data/local/tmp
    ./tely-cross
    ./tely-sound info --gain 4

Proceed only after "Ready: A, B, C, D" and a successful v5 preflight.
Output creation is exclusive, mode 0600. A second invocation will not
overwrite anything. On an error, check for partial files; do not mix
outputs from different runs. Move previous test outputs aside before retrying.

## Listen on the known test unit

Run one line at a time with no other audio clients active. Start lower on
an unfamiliar unit. Stop on discomfort or a missing mixer rollback message.
Do not add --normalize, --loud, --mono or filters. Match percentages
across tests; 75 and 100 were both checked in emulation.

    ./tely-sound play xa48.wav 75 --gain 4
    ./tely-sound play xb16.wav 75 --gain 4
    ./tely-sound play xc48.wav 75 --gain 4
    ./tely-sound play xd48.wav 75 --gain 4

| File | What was done | What to compare |
| --- | --- | --- |
| A, xa48 | Clear 16 kHz clip, v5 loud scaling, expanded to 48 kHz | Should match the original 16 kHz file played with --loud |
| B, xb16 | Noisy 48 kHz clip, v5 normal scaling, filtered and decimated to 16 kHz | Compare to C |
| C, xc48 | B expanded back to 48 kHz with v5 integer interpolation | Should send exactly the same samples as B |
| D, xd48 | Noisy 48 kHz clip with v5 normal scaling baked in, no rate change | Should match original 48 kHz playback with --normalize |

Controls if needed:

    ./tely-sound play tely-mic16.wav 75 --loud --gain 4
    ./tely-sound play tely-mic48.wav 75 --normalize --gain 4

## Interpret the results

- B and C are the decisive pair. They use different input rates but should
  generate identical 48 kHz PCM on v5. If they sound different, repeat in
  reverse order and collect timings, errors and rollback lines. Investigate
  file reading or playback scheduling before blaming the microphones.
- If A is clear and B, C and D remain noisy, the problem follows the
  recording or how the speaker reproduces that material, not simply the
  input rate. The originals were separate takes; this cannot establish a
  MAX64380 hardware fault. Compare D on the PC at a similar perceived level.
- If B and C are clear but D is noisy, conversion changed relevant content.
  D versus the original with --normalize tests real-time scaling separately.
- All four clips are five seconds long. Expect 469 periods for each.
  Do not compare loudness across A and D as a calibrated level test.

## Verification

The helper starts from the original stereo samples, applies the v5 linked
peak rules, uses a 63-tap 6.8 kHz Hamming-windowed low-pass before 3:1
decimation, and reproduces v5's linear interpolation with truncation toward
zero and last-sample hold. The Python checks use an independent convolution
and interpolation reference. The optional v5 integration test compares the
actual emulated ARM playback writes including padding at 75% and 100%.
Hardware listening is still required.

Linux rebuild: put arm-eabi-gcc 4.7 on PATH and run sh build.sh.
Test with Python, Unicorn, NumPy and SciPy:

    python3 test-cross.py
    python3 test-cross.py /path/to/originals /path/to/extracted-v5

The second command is optional and uses the local test-arm.py from your
trusted v5 build. No device or recordings are needed for the first command.
SHA256 of tely-cross: 055b217c9e755da6f9501c438f6b03c575134f5f56921b85ca1dd512dfd4eb87
