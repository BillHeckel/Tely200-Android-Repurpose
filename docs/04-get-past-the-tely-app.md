# 4. Get past the Tely app

The Tely starts its own app, which can't reach its servers. A normal Android home screen is still installed underneath. This step opens it.

**Changes the Tely?** Part A, no. Part B, yes, and you can undo it.

> [!IMPORTANT]
> We confirmed that the Android launcher is installed, and that the Tely apps are ordinary apps, separate from the system. **We haven't yet tried turning them off.** Do Part A first and make sure it works.

## Part A: a safe try

Connect a mouse and a TV, then run:

```
adb shell am start -n com.android.launcher/com.android.launcher2.Launcher
```

You should see a normal Android home screen. You can also open Settings directly:

```
adb shell am start -a android.settings.SETTINGS
```

Restarting the Tely takes you back to where you were. If the home screen didn't appear, **don't do Part B**.

## Part B: make it stick

1. List the Tely apps:

   ```
   adb shell pm list packages com.tely
   ```

   We found nine. Their jobs below are guesses from their names.

   | App | Probable job |
   |---|---|
   | `com.tely.device.application.ng` | Main screen |
   | `com.tely.device.service` | Signing in to Tely's servers |
   | `com.tely.device.sip` | SIP calls |
   | `com.tely.device.h323` | H.323 calls |
   | `com.tely.device.zscreen` | Screen sharing |
   | `com.tely.device.telywebbrowser` | Web browser |
   | `com.tely.device.utilities` | Admin tools |
   | `com.tely.device.telyAssets` | Pictures and sounds |
   | `com.tely.device.application.gcalsync` | Google Calendar |

2. Turn off the main screen only:

   ```
   adb shell pm disable com.tely.device.application.ng
   adb reboot
   ```

3. When it restarts, you should see the Android home screen. If Android asks which home app to use, choose **Launcher** and **Always**.

4. If Tely messages still appear, turn off the service too:

   ```
   adb root
   adb wait-for-device
   adb shell pm disable com.tely.device.service
   adb reboot
   ```

Turn off one app at a time and restart between them. That way you'll know which one caused any problem. Don't uninstall them.

## Undo it

ADB should keep working even if the screen is blank. Use `enable` with the same name:

```
adb root
adb wait-for-device
adb shell pm enable com.tely.device.application.ng
adb shell pm enable com.tely.device.service
adb reboot
```

**Next:** [5. Install apps](05-install-apps.md)
