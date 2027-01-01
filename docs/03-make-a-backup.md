# 3. Make a backup

This saves a copy of the Tely's software on your computer. Tely's servers are gone and we know of no public copy, so yours may be the only one you can get.

**Changes the Tely?** No. It uses a temporary file, then deletes it.

> [!IMPORTANT]
> The backup script passed its tests against a simulated Tely, but **hasn't run on a real one yet**. It reads partitions and never writes to them. Please [report how it goes](../CONTRIBUTING.md).

## Run the backup

1. Finish step 2, so that `adb shell id` shows `uid=0(root)`.
2. Download this repository: on its GitHub page, click **Code**, then **Download ZIP**, and unzip it.
3. Copy `tools/backup/tely_backup.py` into your platform-tools folder.
4. In the terminal you used for step 2, run one of these:

   ```
   python tely_backup.py unit01
   ```

   On macOS or Linux:

   ```
   python3 tely_backup.py unit01 --adb ./adb
   ```

   `unit01` is just a label. Write the same label on a sticker on the Tely.

5. Wait. It copies roughly 750 MB. Don't unplug anything.

Each part should say `checked`, and the last lines should start with `Backup finished`. If you see `STOPPED`, read the message after it. The Tely is fine, but that backup isn't complete.

## What you get

A folder such as `tely-backups/unit01-20270101-120000` containing:

| Item | What it is |
|---|---|
| `p07-boot.img` | The part that starts the system. Needed for step 8 |
| `p12-system.img` | Android itself |
| `p14-persist.img` | Settings that belong to this one unit, so they can't be swapped between units |
| `data-app` | Installed apps, including Tely's |
| `MD5SUMS.txt` | Checksums to prove the files haven't changed |
| The other `.img` files | Startup code and small settings areas |

Two areas are skipped: `cache`, which isn't needed, and `userdata`, which is too large to copy this way. That means **settings inside apps aren't saved**.

## Keep it safe

- Copy the folder to a second drive.
- Don't post it online. It contains this unit's own data and software that belongs to Tely and others.

## About restoring

We **haven't tested restoring** a backup. This guide avoids the need: steps 6 to 8 don't change the installed system, and steps 4 and 5 can be undone with a command.

Never write to `sbl1`, `sbl2`, `sbl3`, `aboot`, `rpm` or `tz`. They start the processor, and a mistake there could leave the unit unable to turn on.

**Next:** [4. Get past the Tely app](04-get-past-the-tely-app.md)
