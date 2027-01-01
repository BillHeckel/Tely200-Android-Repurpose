# 7. Use the sound

**Changes the Tely?** No. Sound settings are put back after each test, and the files are temporary.

Do this on the original software, not the custom kernel. Close other apps that use sound.

## Play a sound

1. Copy these from `tools/audio` into your platform-tools folder: `tely-sound`, `tely-audio` and `chime.wav`.
2. Send them to the Tely:

   ```
   adb root
   adb wait-for-device
   adb push tely-sound /data/local/tmp/tely-sound
   adb push tely-audio /data/local/tmp/tely-audio
   adb push chime.wav /data/local/tmp/chime.wav
   adb shell chmod 755 /data/local/tmp/tely-sound /data/local/tmp/tely-audio
   ```

3. Check that it's safe to play:

   ```
   adb shell /data/local/tmp/tely-sound info
   ```

   Continue only if the last line is `Preflight OK. No writes.`

4. Play the chime quietly:

   ```
   adb shell /data/local/tmp/tely-sound play /data/local/tmp/chime.wav
   ```

You should hear two soft notes and see `Mixer rollback checked.`, which means the sound settings were put back.

### Make it louder

The number is the volume from 1 to 100. `--gain` is a second boost from 0 to 4. Go up in small steps and stop if it crackles:

```
adb shell /data/local/tmp/tely-sound play /data/local/tmp/chime.wav 50 --gain 2
adb shell /data/local/tmp/tely-sound play /data/local/tmp/chime.wav 100 --gain 4
```

On our test unit, a louder version of the chime (`chime-loud.wav`) at `100 --gain 4` was loud and clear.

### Play your own sound

Use a WAV file, not MP3. With [FFmpeg](https://ffmpeg.org/download.html) you can convert almost anything:

```
ffmpeg -i song.mp3 -ar 48000 -ac 2 -c:a pcm_s16le mysound.wav
adb push mysound.wav /data/local/tmp/mysound.wav
adb shell /data/local/tmp/tely-sound play /data/local/tmp/mysound.wav 15
```

## Record the microphone

This records five seconds. Tell anyone nearby first.

```
adb shell /data/local/tmp/tely-audio rec16
adb pull /data/local/tmp/tely-mic16.wav my-recording.wav
```

Play it on your computer, or on the Tely:

```
adb shell /data/local/tmp/tely-sound play /data/local/tmp/tely-mic16.wav 75 --loud --gain 4
```

Delete it before recording again:

```
adb shell rm /data/local/tmp/tely-mic16.wav
```

## Use 16 kHz, not 48 kHz

The microphone also offers 48 kHz. It sounds better on paper, but it recorded much more quietly and was noisy in every test on the Tely's speaker. We don't know why yet.

| | 16 kHz | 48 kHz |
|---|---|---|
| Loudest point in our test | 5,979 | 497 |
| Played on the Tely | Clear | Static and hiss |

These were separate recordings, so the levels are only a rough comparison.

More detail: [tely-sound reference](../tools/audio/tely-sound.md), [tely-audio reference](../tools/audio/tely-audio.md).

**Next:** [8. Try the custom kernel](08-try-the-custom-kernel.md), or skip to [9. Project ideas](09-project-ideas.md)
