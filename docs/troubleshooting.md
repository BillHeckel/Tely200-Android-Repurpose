# Troubleshooting

**First thing to try:** unplug the power, wait 10 seconds, and plug it back in. Nothing in steps 2, 3, 6, 7 or 8 replaces the installed system, so this normally brings it back.

## Connecting

| Problem | Try |
|---|---|
| `'adb' is not recognized` or `command not found` | Open the terminal in the platform-tools folder. On macOS and Linux type `./adb` |
| `adb devices` is empty | Use a different cable, then another USB port on your computer, then [the Windows driver](02-connect-with-adb.md#windows-driver) |
| `unauthorized` | Accept the message on the TV |
| `more than one device` | Unplug other phones and units, or [use `-s`](many-units.md) |
| `Permission denied` | Run `adb root`, then `adb wait-for-device`, and try again |
| `python` isn't found | Try `py` on Windows or `python3` on macOS and Linux |

## Screen

| Problem | Try |
|---|---|
| Blank on the original software | Use the other HDMI **out** port. Check that you aren't using HDMI **in** |
| Solid blue or blank with the custom kernel | Use the other HDMI **out** port. HDMI1 doesn't work yet |
| No sound over HDMI | Turn the TV on first, then replug the HDMI cable. If the Tely can't read the TV's details, it sends a picture without sound |
| Blank after step 4 | Run [the undo commands](04-get-past-the-tely-app.md#undo-it) |

## Fastboot

| Problem | Try |
|---|---|
| `fastboot devices` is empty | On Windows, install the driver again and choose **Android Bootloader Interface** |
| `fastboot getvar all` shows nothing | This is normal on the Tely |
| No picture and no ADB after `fastboot boot` | Wait two minutes, then unplug the power. The installed system returns |

## Camera and sound

| Problem | Try |
|---|---|
| `errno=17` | The file already exists. Delete it with `adb shell rm` |
| `errno=13` | Run `adb root` |
| `errno=16` | Close any app using the camera or microphone |
| `tely-sound info` doesn't say `Preflight OK` | Restart the Tely. Make sure you're on the original software |
| Recording is hissy | Use `rec16`, not `rec48` |
| The chime plays but you hear nothing | Raise the volume in small steps, up to `100 --gain 4` |

## Tely screen still appears

Something may have restarted its service. See [step 4, Part B](04-get-past-the-tely-app.md#part-b-make-it-stick).

## Getting help

Open an issue and include the command you typed, everything it printed, and which step you were on. Remove serial numbers and network addresses first.
