# 1. Before you start

Read this page first. Everything on this page is safe. Nothing here changes the Tely.

## What you need

- A Tely 200 and its original power supply
- A computer. Our tests used Windows; macOS and Linux should work too
- A **data** micro-USB cable. Many cheap cables only charge
- An HDMI cable and a TV or monitor
- A USB mouse. A USB keyboard also helps
- About 2 GB of free space on your computer for each unit's backup
- [Python 3](https://www.python.org/downloads/) for steps 3 and 8. If the installer offers to add Python to PATH, say yes

You don't need to open the case for anything in this guide.

## Find the ports

![The ports along the edge of the main board](../images/ports-closeup.jpg)

From left to right: power, micro-USB, HDMI **in**, Ethernet, two HDMI **out** ports, and two USB ports.

- Your computer connects to the **micro-USB** port.
- Your TV connects to one of the two HDMI **out** ports. We haven't recorded which socket is "HDMI1" and which is "HDMI2", so if one is blank, try the other.
- Your mouse and keyboard connect to the USB ports.

## Six safety rules

1. **Don't hold the reset button.** On the original software, holding it for 5 seconds starts Tely's updater, which looks for a server that no longer exists.
2. **Don't choose "Factory reset" in any menu.** The Tely apps are stored in the area that a reset normally erases.
3. **Practice on one unit.** If you have several, leave the others alone until the first one works the way you want.
4. **Make the backup in step 3 before changing anything.**
5. **Never use `fastboot flash`.** This guide only uses `fastboot boot`, which loads into memory and disappears when you unplug the power. We've never tested flashing.
6. **Keep the original heatsink fitted.** The processor slowed itself down from heat with no heatsink, and with a small Raspberry Pi heatsink. It didn't with the original.

## If you do open the case

- Unplug the power first, and touch something metal and grounded.
- Use only the original power supply. The board is marked 5V, and a higher voltage could destroy it.
- Don't connect anything to the bare metal holes marked UART or RS232. We haven't measured their voltages.

## How to read the commands

You'll type commands into a window called a terminal. They look like this:

```
adb devices
```

Type one line at a time and press Enter. Wait for it to finish before typing the next.

Commands starting with `adb` or `fastboot` are typed on **your computer**. Where a command runs inside the Tely itself, the guide says so.

**Next:** [2. Connect with ADB](02-connect-with-adb.md)
