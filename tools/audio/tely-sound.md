# tely-sound v5: full reference

> **Hardware status:** works on the stock kernel. Beeps, WAV files and 16 kHz
> recordings play through the built-in speaker. It refuses to run on the v5
> kernel because the sound card order differs. New here? Start with
> [the sound guide](../../docs/07-use-sound.md).

Start on the stock firmware with one unit connected by root ADB. This is a
userspace test, not an early-boot beep or a kernel change. It targets the
Qualcomm internal playback path, not HDMI or USB recording. No flashing,
GPIO writes, factory commands or library installation. Keep other audio,
calls, and camera tests idle. Do not put your ear next to the speaker.

## Windows Command Prompt

With adb on PATH and the prompt in this folder, run:

    Check-Tely-Speaker.cmd

This copies tely-sound to /data/local/tmp, sets mode 755, and logs the card,
PCM and control inventory in a local Tely-speaker-*.txt file. The info mode
only reads the sound subsystem. The arrows indicate proposed raw settings,
not changes. If the check fails, send the log; do not force any route.

Equivalent manual commands:

    adb push tely-sound /data/local/tmp/tely-sound
    adb shell chmod 755 /data/local/tmp/tely-sound
    adb shell /data/local/tmp/tely-sound info

## v5: compare the original two recordings on the tested stock unit

After installing the new executable, run adb shell, then:

    cd /data/local/tmp
    ./tely-sound info --gain 4

Confirm v5 and "Preflight OK. No writes." Run one command at a time. These
levels are for the original recordings on the unit already tested at gain 4.
On any new device or file start at 10 percent and gain 0. Stop if distorted
or if rollback is not confirmed. Do not raise the hardware gain further.

### Raise the level of the 16 kHz recording

    ./tely-sound play tely-mic16.wav 75 --loud --gain 4
    ./tely-sound play tely-mic16.wav 100 --loud --gain 4

Only try 100 if comfortable. Use --loud instead of --normalize. Both scan
the original file for a single linked peak across the two channels. The new
target of 30000 instead of 16384 gives +5.25 dB at equal percentage on these
files. At 75 percent the target becomes 22500, about +2.75 dB compared with
100 percent --normalize. The 64x maximum still applies. This does not raise
analog gain, change the original recording, or alter the microphone.

### Locate the hiss on the 48 kHz recording

Use the same original file, level and preset throughout. Reduce the level
for all tests if needed. Use the v4 result as a baseline or repeat here:

    ./tely-sound play tely-mic48.wav 100 --normalize --gain 4
    ./tely-sound play tely-mic48.wav 100 --normalize --mono --gain 4
    ./tely-sound play tely-mic48.wav 100 --normalize --lowpass --gain 4
    ./tely-sound play tely-mic48.wav 100 --normalize --mono --lowpass --gain 4

Compare hiss during pauses, speech clarity and any discrete clicks. If
mono helps, try each source channel through BOTH speaker paths:

    ./tely-sound play tely-mic48.wav 100 --normalize --left --gain 4
    ./tely-sound play tely-mic48.wav 100 --normalize --right --gain 4

- --mono averages L and R; --left and --right duplicate one input instead.
  Use at most one. Normalization always uses the same original stereo peak,
  so it does not undo cancellation. These modes test source differences,
  not each physical speaker. The 16 kHz input has identical channels.
- --lowpass applies a 41-tap Hamming-windowed FIR at the 48 kHz output,
  independently per channel. Its response is about -6 dB at 3.6 kHz and
  -51 dB at 6 kHz. It can dull speech. It adds 20 frames of group delay
  and drains 40 frames at the end, before period padding. If the reported
  clipped sample count exceeds zero, lower the percentage. Filtering is
  a diagnostic, not a repair for underruns or noise added downstream.
- Processing order: optional peak scaling, linear resampling, level,
  optional channel selection, optional filter. All v4 commands still work.
  The two original files should still take 469 audio periods each.
- With the original 48 kHz file, mono reduced average 4–6 kHz band power
  by about 8.4 dB relative to the mean stereo power while changing 300–1000
  Hz by less than 0.1 dB (Welch spectrum, 9600-sample Hann windows).
  This is a measured file difference, not proof of what produced the hiss.
  If neither option helps, compare the PC level-check copy without either
  normalization flag; send the output including elapsed time and rollback.

## Check a quiet microphone recording

Use the original tely-audio WAVs on the unit, not the boosted PC comparison
files. This does not require a new recording. Perform the preflight first.
From the device shell:

    cd /data/local/tmp
    ./tely-sound mic-info
    ./tely-sound play tely-mic16.wav 50 --normalize --gain 4
    ./tely-sound play tely-mic48.wav 50 --normalize --gain 4

Run each playback separately, at normal listening distance. Gain 4 was
tested with the comparison chime on this unit. For a new unit use a
lower preset first. Stop if you hear distortion or see a rollback warning.
If the first run is clear but too quiet, try 75 and then 100 percent.
For an A/B comparison, omit --normalize while keeping all other arguments.
The final PCM message includes audio periods and elapsed time including
silence and a tail wait. The two five-second files should each use 469
audio periods; real elapsed time should be roughly five seconds.
If the speaker is still noisy, try the boosted PC file on the device
without --normalize at the same percentage and gain. Report the full log,
whether the static begins immediately or after a delay, and which file.

### What the new options do

- mic-info locates USB ID 0b6a:4d52 on cards 0–31, opens that card's
  control device read-only and issues only ALSA ELEM_READ by name.
  It queries the first value of Mic Capture Switch (1 enabled, 0 muted)
  and Mic Capture Volume (ALSA relative index, not a dB reading) without
  setting controls or opening any recording stream. Playback still
  requires the stock card order. The reference kernel's sound/usb/mixer.c
  initializes the range to min 0, max 1, dBmin 0, dBmax 0 as a fallback in
  get_min_max_with_quirks. Those numbers alone do not prove fixed gain.
- --normalize is optional and only applies to play. The file is scanned
  before any mixer writes, then reread at the same path via the open
  descriptor. A single scale factor for both channels targets a 16-bit
  peak of 16384 (about -6.02 dBFS) before resampling and the percentage.
  Boost is capped at 64x. Silent files are rejected. No audio is saved,
  denoised, compressed or sent over the network. It increases existing
  noise too. Do not edit the source file while it plays. A large file
  takes longer to start. The previous defaults are unchanged.
- For the submitted 16 kHz recording the peak was 5979; for 48 kHz it was
  497. Both normalize to 16384 before applying the requested percentage.
  This is peak matching, not equal perceived loudness. At 100 percent the
  scaled inputs match the gain-only PC reference copies.

## Compare speaker gain

This build adds a temporary codec gain preset. All v2 commands still
work with the same defaults. No gain preference is saved. A preset is a
pair of raw ALSA targets, not a dB value, percentage or loudness ratio.

| Final argument | RX3 and RX5 | LINEOUT1–4 | Comparison |
|---|---:|---:|---|
| --gain 0 | 72 | 8 | v2 default |
| --gain 1 | 78 | 8 | First digital step |
| --gain 2 | 84 | 8 | Digital values from stock idle log |
| --gain 3 | 84 | 10 | First line-output step |
| --gain 4 | 84 | 12 | Highest allowed line-output target |

For the Tely already tested with the included chime at 100 in v2:
run Check-Tely-Speaker.cmd from the extracted v5 directory. Confirm that
the banner says v5 and preflight passes. Copy the same chime if needed:

    adb push chime.wav /data/local/tmp/chime.wav
    adb shell /data/local/tmp/tely-sound info --gain 1
    adb shell /data/local/tmp/tely-sound play /data/local/tmp/chime.wav 100 --gain 1

Listen from a normal distance, not next to the speaker. If it is still
quiet, check for “Mixer rollback checked.” before trying the same command
with --gain 2. If still needed, lower the WAV percentage before moving to
the line-output presets. Stop at the lowest satisfactory setting or at
any buzzing, crackle or distortion. Do not jump directly to preset 4.
With new audio or a different unit, start at 10 percent and preset 0.

What changes: percent scales the PCM samples; --gain changes mixer targets
only. 100 preserves the file's amplitude, it does not normalize the file.
The supplied chime peaks at about -5.2 dBFS. A subjective comparison with
the factory dual tone is not enough to calculate a gain correction.

## Play a WAV

After “Preflight OK. No writes.”, copy and play the supplied 0.4-second
two-note chime. The checker above installs the executable but does not
play anything. It replaces any previous /data/local/tmp/tely-sound.

    adb push chime.wav /data/local/tmp/chime.wav
    adb shell /data/local/tmp/tely-sound play /data/local/tmp/chime.wav

Syntax: tely-sound play FILE.wav [percent] [--normalize | --loud] [--mono | --left | --right] [--lowpass] [--gain 0..4]

The optional integer level is 1 to 100 and defaults to 10. It scales PCM
amplitude for this file only, not the Android volume or the mixer gain.
Start at the default. Increase gradually if needed. For a Windows path
with spaces, copy to a simple device filename first:

    adb push "C:\Audio\My clip.wav" /data/local/tmp/clip.wav
    adb shell /data/local/tmp/tely-sound play /data/local/tmp/clip.wav 15

Existing microphone recordings from tely-audio can be played in place:

    adb shell /data/local/tmp/tely-sound play /data/local/tmp/tely-mic16.wav
    adb shell /data/local/tmp/tely-sound play /data/local/tmp/tely-mic48.wav

Use a non-private recording. Do not record and play simultaneously.
When an interrupt reaches the device process, it checks pending signals
between WAV periods, stops and attempts mixer rollback. Closing a Windows
ADB client may not forward an interrupt to the device.

### Supported files

- Seekable little-endian RIFF/WAVE under 2 GiB, one format chunk and
  one nonempty data chunk. Unknown metadata chunks are skipped with
  word alignment. The reader checks file and chunk lengths before routing.
- Integer PCM or PCM WAVE_FORMAT_EXTENSIBLE, mono or stereo, 8–48 kHz.
  8-bit unsigned or signed 16/24/32-bit input. Float, ADPCM, compressed,
  RF64 and surround files are not supported. For conversion on a PC:

      ffmpeg -i input.wav -ar 48000 -ac 2 -c:a pcm_s16le clip.wav

- Streams up to 1024 input frames at a time. Mono is duplicated, stereo
  channels are preserved by default, and samples wider than 16 bits use their high
  16 bits. Linear interpolation converts lower rates to 48 kHz. The last
  output period is padded with silence. Prefer 48 kHz 16-bit PCM to avoid
  input conversion. The speaker's physical stereo wiring is not known.
- A complete write prints “PCM submitted: end of WAV.” Check also for
  “Mixer rollback checked.” These indicate software status, not measured
  sound. Send the full terminal log for any failures.

## Tone command

After the same preflight, request one short tone:

    adb shell /data/local/tmp/tely-sound beep

Default: 660 Hz for 160 ms with 10 ms fades. Optional: beep 880 150.
Use beep HZ MS PERCENT to set a peak between 1 and 100 percent of digital
full scale. Example: tely-sound beep 880 150 5 --gain 1. Start low.
Range: 220 to 1600 Hz, 50 to 500 ms. The default sample peak is 1024/32768
(about -30 dBFS), not a calibrated sound pressure level. Keep volume tests
brief. A successful PCM submission does not prove the unit made sound.

Expected messages include “PCM submitted” and “Mixer rollback checked.”
Run info again to compare raw readings. If the sound is absent, the check
blocks, or a control fails to restore, save the terminal output. Do not
repeat on a restore warning. Reboot normally if audio remains misrouted.
If finished, optionally remove only the copied test binary:

    adb shell rm /data/local/tmp/tely-sound

## Route and guards

- Stock mapping required: 00-00 MultiMedia1 playback, /dev/snd/controlC0
  and /dev/snd/pcmC0D0p. Stops on reversed USB-first card order, an open
  MultiMedia1 playback stream, an active HDMI Mixer MultiMedia1 switch,
  or missing/incompatible controls. It cannot detect every concurrent
  Android policy or DSP change. Do not run multiple instances.
- Uses the stereo selections of audible FTM case 11: SLIM_0_RX Channels
  Two, RX3 and RX5 from RX1 and RX2, RX4 and RX6 DSM_INV and LINEOUT1-4.
  This is not a byte-for-byte replay. It defaults to line levels (8/12),
  RX3/5 digital levels (72/124), and WAV or synthesized samples instead
  of the factory dual tone. No persistent volume command. It does not
  switch off HDMI or try to change amplifier pins.
- Saves mixer readings, verifies changes, and tries to restore in reverse
  order on success and handled failures. It defers common interrupt signals
  during the transaction and avoids overwriting a different live value on
  cleanup. SIGKILL, power loss, driver hangs, or another mixer client can
  prevent restoration. A 750 ms poll timeout does not bound driver calls.
- 48 kHz stereo S16_LE, eight 512-frame periods. Writes full 2048-byte
  periods with leading and trailing silence, waits for the tail, then drops
  and closes PCM. Status 0 = check or submission completed, 1 = blocked
  or failed, 2 = invalid command. Older adb versions may hide exit status.

## Evidence and reproduction

Observed on hardware by owner: internal speaker audible on tests 7, 11 and
12; silent on 3, 5, 6, 8, 9, 13, 14, 15 and 16. Stock PCM 01-00 is
USB capture only. Exact amplifier wiring remains unverified.

Binary-based inspection: stock mm-audio-ftm SHA256
6861ba9d09467a15358a4545ee10502389f15d79bb4908fd968eb925f6d5c1dd,
case table at file offset 0x12a98, case 11 enable code 0xc4ac.
libalsa-intf.so exports mixer_open, mixer_get_control, mixer_ctl_set,
mixer_ctl_select and pcm_write; libaudioalsa.so exports msm_mixer_open,
msm_get_device_list and msm_route_stream. Static ELF tools and ARM
objdump were used, not runtime tracing. REA 6.5.0 had no configured native
analysis provider. No vendor binaries are bundled or needed by this tool.

Source-assisted ABI and routing checks: local APQ8064 kernel tree,
include/sound/asound.h, sound/soc/msm/apq8064.c,
sound/soc/codecs/wcd9310.c, sound/soc/msm/qdsp6v2/msm-pcm-q6-v2.c
and msm-pcm-routing-v2.c. This is reference source, not proof of the OEM
driver configuration.

Build on Linux with arm-eabi-gcc 4.7 on PATH: sh build-tely-sound.sh
Run python3 test-arm.py with Unicorn installed from this directory.
The 164 included emulated ARM checks exercise mock ALSA responses, waveform,
WAV decoding, resampling, all gain presets, invalid inputs, interrupt
handling and rollback. They do not validate hardware or Windows. The harness runs
the actual binary with simulated system calls, not a physical Tely.
The owner confirmed audible WAV and beep on v2, and a clear boosted chime
on v3 at gain 4. On v4 the original 16 kHz recording sounded clear but
quiet, whereas the 48 kHz recording had hiss on the unit, not the PC.
Both showed 469 periods and 5071 ms. The owner then confirmed that 16 kHz playback works well on v5 and that the 48 kHz recording is noisy in every test.
Four additional local tests compared both actual recordings at 50 and 100
percent to independent PC copies after accounting for resampling, output
level and silence padding. Seven more checked v5 against independent sample
calculations including direct convolution. To repeat, set TELY_REFERENCE_DIR to a folder
containing tely-mic16.wav, tely-mic48.wav and their matching files ending
in -level-check.wav. The user's audio is not bundled.
Binary SHA256: dc22b79f562c53caeaab27ddfd81a6f4ba165d5412be5e5c287e7a3330b97f51
