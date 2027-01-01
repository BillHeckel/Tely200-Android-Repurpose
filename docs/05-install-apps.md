# 5. Install apps

**Changes the Tely?** Yes. You can remove an app at any time.

## Choose apps that will run

Most current apps won't run on a system this old. Look for a version that meets all three rules:

- It supports **Android 4.4** (also called KitKat or API 19).
- It's built for **armeabi-v7a**, also called ARMv7. Versions for `arm64` or `x86` won't work.
- It comes from the developer's own site or a source you trust.

The Tely has only 4 GB of storage, so keep apps small.

## Example: Kodi media player

[Kodi 17 and later need Android 5.0](https://kodi.wiki/view/Android), so use version 16.1. We haven't installed it on a Tely yet.

1. Download `kodi-16.1-Jarvis-armeabi-v7a.apk` from [Kodi's own archive](https://mirrors.kodi.tv/releases/android/arm/old/) into your platform-tools folder.
2. Install it:

   ```
   adb install kodi-16.1-Jarvis-armeabi-v7a.apk
   ```

   It should say `Success`.

3. Start it from the home screen, or run:

   ```
   adb shell monkey -p org.xbmc.kodi -c android.intent.category.LAUNCHER 1
   ```

## What happened with VLC

We installed a recent VLC. It started, then failed because Android couldn't find the parts it needed (`libvlcjni.so`). An older ARMv7 version may work. If an app closes as soon as it opens, an app that's too new is a likely cause.

## Fix the date first

The Tely's clock can start in 2009. Secure websites often fail when the date is wrong. Check it:

```
adb shell date
```

Connect the network and turn on automatic date and time in Settings.

## Remove an app

```
adb uninstall org.xbmc.kodi
```

**Next:** [6. Use the camera](06-use-the-camera.md)
