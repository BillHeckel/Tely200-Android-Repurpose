# 8. Try the custom kernel (advanced)

The kernel is the core of the system. It talks to the hardware. We built a replacement so that people can change how the Tely works, instead of being stuck with Tely's version.

**Changes the Tely?** The kernel isn't installed. It loads into memory and disappears when you unplug the power. Android still runs and saves its data as usual.

**Do you need it?** Probably not. For apps, camera and sound, the original works as well or better today. Try this if you're curious or want to help develop it.

## What you gain and lose

| With the v5 kernel | |
|---|---|
| Works | Android, ADB, four processor cores, HDMI2, camera photos |
| Doesn't work | HDMI1 and Wi-Fi |
| Not working reliably | Camera video failed on the first try |
| Not tested | Sound, HDMI input, long heavy use |
| Ethernet | The driver loads, but we didn't see a connection |

## 1. Build the image from your backup

The image needs startup files that belong to Tely, so you make it from your own backup. Open a terminal in this repository's `kernel` folder and run this with the path to your file (use `python3` on macOS or Linux):

```
python make_boot_image.py C:\platform-tools\tely-backups\unit01-20270101-120000\p07-boot.img
```

It should say it wrote `tely200-v5.img`. If it also says the image is **identical to the image tested on real hardware**, you have exactly what we ran.

If it stops and says the startup files differ, your unit has different software from ours. Please [tell us](../CONTRIBUTING.md) and don't force it.

Copy `tely200-v5.img` into your platform-tools folder.

## 2. Enter fastboot

Fastboot is a mode that runs before Android starts.

```
adb reboot bootloader
fastboot devices
```

You should see one line ending in `fastboot`. On Windows, you may need the driver again:

1. In Device Manager, find the new device. Its hardware ID contains `VID_18D1&PID_D00D`.
2. Follow [the driver steps from step 2](02-connect-with-adb.md#windows-driver), but choose **Android Bootloader Interface** this time.

## 3. Test with your original first

This proves the method works on your unit before you try anything new. Copy `p07-boot.img` into your platform-tools folder, then run:

```
fastboot boot p07-boot.img
```

The Tely should start normally. If it doesn't, unplug the power, plug it back in, and stop here.

## 4. Start the custom kernel

Plug the TV into HDMI2. That's whichever HDMI **out** port shows a picture with this kernel; the other one stays blank or solid blue.

```
adb reboot bootloader
fastboot devices
fastboot boot tely200-v5.img
```

> [!CAUTION]
> The command is `fastboot boot`, never `fastboot flash`.

Give it two minutes, then check:

```
adb shell busybox uname -r
```

`3.4.0-g40c971be` means the custom kernel is running.

On Windows, you can also copy `tools/kernel-check/Check-Tely-v5.cmd` into the folder and run it. It saves a report and changes nothing. The report contains your unit's details, so read it before you share it.

## 5. Go back

Unplug the power, wait 10 seconds, and plug it back in. The original kernel returns.

## Build it yourself

You need Linux and some experience. See [the build instructions](../kernel/source/BUILD.md).

**Next:** [9. Project ideas](09-project-ideas.md)
