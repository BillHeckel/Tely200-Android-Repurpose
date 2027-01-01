# 2. Connect with ADB

ADB (Android Debug Bridge) is Google's free tool for controlling an Android device from a computer. The Tely 200 comes with it turned on.

**Changes the Tely?** No.

## Install the tools

1. Download [SDK Platform-Tools from Google](https://developer.android.com/tools/releases/platform-tools) for your computer. It contains both `adb` and `fastboot`.
2. Unzip it somewhere easy to find, such as `C:\platform-tools`.
3. Open a terminal **in that folder**:
   - **Windows:** open the folder in File Explorer, click the address bar, type `cmd` and press Enter.
   - **macOS or Linux:** open Terminal and type `cd`, a space, and the folder's path.

> [!NOTE]
> On macOS and Linux, type `./adb` and `./fastboot` instead of `adb` and `fastboot`, or [add the folder to your PATH](https://developer.android.com/tools/variables).

## Plug in the Tely

1. Connect the HDMI cable, mouse and power.
2. Wait for the Tely to start. Give it a minute or two.
3. Connect the micro-USB cable to your computer.
4. Run:

   ```
   adb devices
   ```

You should see one line ending in `device`:

```
List of devices attached
1234abcd        device
```

| If you see | Do this |
|---|---|
| Nothing under the heading | On Windows, follow **Windows driver** below. Otherwise try another cable |
| `unauthorized` | Look at the TV and accept the "Allow USB debugging" message with the mouse |
| `offline` | Unplug the USB cable, wait 10 seconds, plug it back in |

## Windows driver

Do this only if `adb devices` shows nothing.

1. Download and unzip the [Google USB Driver](https://developer.android.com/studio/run/win-usb).
2. Open **Device Manager**. Look for a device with a warning icon.
3. Right-click it and choose **Properties**, then **Details**, then **Hardware Ids**. The one you want contains `VID_05C6&PID_9025` and `MI_01`.
4. Right-click it again and choose **Update driver**, then **Browse my computer**, then **Let me pick from a list**.
5. If asked for a type, choose **Show All Devices**. Click **Have Disk** and select `android_winusb.inf` from the folder you unzipped.
6. Choose **Android Composite ADB Interface** and accept the warning.
7. Run `adb devices` again.

Windows may also list Qualcomm diagnostics, modem or NMEA ports. Those are normal and you can ignore them.

## Turn on full control

```
adb root
adb wait-for-device
adb shell id
```

The last command should print a line starting with `uid=0(root)`. Root means full control, including the power to break things, so copy commands carefully.

## Look around

These commands only read information:

```
adb shell getprop ro.build.version.release
adb shell cat /proc/version
```

The first should print `4.4.2`. The second should mention Linux `3.4.0`.

If your version is different, your unit may not match the ones we tested. Stop after the backup in step 3 and compare it with the [hardware reference](../reference/hardware.md).

**Next:** [3. Make a backup](03-make-a-backup.md)
