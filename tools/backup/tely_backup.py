#!/usr/bin/env python3
"""Back up a Tely 200 over ADB, checking every copy.

It never writes to a partition. It copies each partition to a temporary
file in /data/local/tmp on the Tely, pulls that file to your computer, compares
checksums, then deletes the temporary file.

Needs: Python 3.8+, adb, one Tely connected with ADB working.
Usage: python tely_backup.py unit01
"""
import argparse
import hashlib
import shutil
import subprocess
import sys
from datetime import datetime
from pathlib import Path

NAMES = {
    1: "modem", 2: "sbl1", 3: "sbl2", 4: "sbl3", 5: "aboot", 6: "rpm",
    7: "boot", 8: "tz", 9: "pad", 10: "modemst1", 11: "modemst2",
    12: "system", 13: "userdata", 14: "persist", 15: "cache", 16: "misc",
    17: "recovery", 18: "fsg", 19: "ssd", 20: "grow", 21: "DDR",
}
SKIP = {13: "user data, too large to stage on itself", 15: "cache, not needed"}
TEMP = "/data/local/tmp/tely_backup.tmp"


class BackupError(Exception):
    pass


class Adb:
    def __init__(self, program, serial):
        self.base = [program] + (["-s", serial] if serial else [])

    def run(self, *args):
        p = subprocess.run(self.base + list(args), stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT)
        text = p.stdout.decode("utf-8", "replace").replace("\r", "")
        if p.returncode:
            raise BackupError("adb %s failed:\n%s" % (" ".join(args), text))
        return text

    def shell(self, command):
        return self.run("shell", command)


def choose_device(program, serial):
    out = subprocess.run([program, "devices"], stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT).stdout.decode("utf-8", "replace")
    devices = [line.split("\t") for line in out.replace("\r", "").splitlines() if "\t" in line]
    ready = [d[0] for d in devices if d[1].strip() == "device"]
    if serial:
        if serial not in ready:
            raise BackupError("That serial number is not connected and ready.")
        return serial
    if not ready:
        raise BackupError("No Tely is ready. Run 'adb devices' and see docs/02-connect-with-adb.md.")
    if len(ready) > 1:
        raise BackupError("More than one device is connected. Unplug the others or use --serial.")
    return ready[0]


def read_sizes(adb):
    sizes = {}
    for line in adb.shell("cat /proc/partitions").splitlines():
        f = line.split()
        if len(f) == 4 and f[3].startswith("mmcblk0p") and f[3][8:].isdigit():
            sizes[int(f[3][8:])] = int(f[2]) * 1024
    return sizes


def check_layout(adb, sizes):
    """Stop if this unit's partition names differ from the one we studied."""
    if set(sizes) != set(NAMES):
        raise BackupError("This unit does not have the expected 21 partitions. Nothing was copied.")
    found = {}
    for line in adb.shell("ls -l /dev/block/platform/*/by-name/").splitlines():
        if " -> /dev/block/mmcblk0p" in line:
            left, right = line.rsplit(" -> ", 1)
            number = right.strip()[len("/dev/block/mmcblk0p"):]
            if number.isdigit():
                found[int(number)] = left.split()[-1]
    wrong = ["p%d is '%s', expected '%s'" % (n, found.get(n, "missing"), name)
             for n, name in NAMES.items() if found.get(n) != name]
    if wrong:
        raise BackupError("Partition names do not match:\n  " + "\n  ".join(wrong))


def free_bytes(adb):
    lines = adb.shell("busybox df -k /data").split("\n")
    fields = " ".join(lines[1:]).split()
    try:
        percent = next(i for i, f in enumerate(fields) if f.endswith("%"))
        return int(fields[percent - 1]) * 1024
    except (StopIteration, ValueError, IndexError):
        raise BackupError("Could not read the free space on the Tely.")


def md5_file(path):
    h = hashlib.md5()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def copy_partition(adb, number, size, folder):
    name = NAMES[number]
    target = folder / ("p%02d-%s.img" % (number, name))
    adb.shell("rm -f " + TEMP)
    log = adb.shell("busybox dd if=/dev/block/mmcblk0p%d of=%s bs=1048576" % (number, TEMP))
    words = adb.shell("busybox md5sum " + TEMP).split()
    if not words or len(words[0]) != 32:
        raise BackupError("No checksum for %s. Output was:\n%s" % (name, log))
    adb.run("pull", TEMP, str(target))
    adb.shell("rm -f " + TEMP)
    # /proc/partitions rounds down to whole kilobytes.
    if not size <= target.stat().st_size < size + 1024:
        raise BackupError("%s has the wrong size. Do not rely on this backup." % target.name)
    local = md5_file(target)
    if local != words[0].lower():
        raise BackupError("%s does not match the Tely. Do not rely on this backup." % target.name)
    return target, local


def main():
    ap = argparse.ArgumentParser(description="Back up a Tely 200 over ADB.")
    ap.add_argument("name", help="a label for this unit, such as unit01")
    ap.add_argument("--serial", help="ADB serial, needed if several devices are connected")
    ap.add_argument("--adb", default="adb", help="path to adb if it is not in PATH")
    ap.add_argument("--output", type=Path, default=Path("tely-backups"))
    args = ap.parse_args()
    if not args.name.replace("-", "").replace("_", "").isalnum():
        raise BackupError("Use only letters, numbers, - and _ in the unit name.")
    if not shutil.which(args.adb):
        raise BackupError("adb was not found. Put this script's terminal in the platform-tools "
                          "folder or use --adb with the full path.")

    adb = Adb(args.adb, choose_device(args.adb, args.serial))
    if "uid=0(" not in adb.shell("id"):
        raise BackupError("ADB is not running as root. Run 'adb root', wait, and try again.")
    sizes = read_sizes(adb)
    check_layout(adb, sizes)
    wanted = [n for n in sorted(NAMES) if n not in SKIP]
    need = max(sizes[n] for n in wanted) + 50 * 1024 * 1024
    if free_bytes(adb) < need:
        raise BackupError("The Tely needs %d MB free on /data for temporary files." % (need >> 20))
    total = sum(sizes[n] for n in wanted)
    folder = args.output / ("%s-%s" % (args.name, datetime.now().strftime("%Y%m%d-%H%M%S")))
    folder.mkdir(parents=True)
    if shutil.disk_usage(str(folder)).free < total + 500 * 1024 * 1024:
        raise BackupError("Your computer needs about %d MB free." % ((total >> 20) + 500))

    print("Saving to %s (about %d MB, plus the installed apps)" % (folder, total >> 20))
    sums = []
    try:
        for n in wanted:
            print("  p%d %s ..." % (n, NAMES[n]), end=" ", flush=True)
            path, digest = copy_partition(adb, n, sizes[n], folder)
            sums.append("%s  %s" % (digest, path.name))
            (folder / "MD5SUMS.txt").write_text("\n".join(sums) + "\n")
            print("checked")
    finally:
        try:
            adb.shell("rm -f " + TEMP)
        except BackupError:
            print("Could not delete %s on the Tely." % TEMP)
    print("  installed apps (/data/app) ...", end=" ", flush=True)
    adb.run("pull", "/data/app", str(folder / "data-app"))
    apps = [p for p in (folder / "data-app").rglob("*.apk") if p.stat().st_size]
    if not apps:
        raise BackupError("The partitions are saved, but no installed apps were copied.")
    print("%d files copied" % len(apps))
    print("\nBackup finished: %s" % folder)
    for n, why in SKIP.items():
        print("Not copied: p%d %s (%s)" % (n, NAMES[n], why))
    print("Keep this folder private. It holds this unit's own data and Tely's software.")


if __name__ == "__main__":
    try:
        main()
    except BackupError as e:
        sys.exit("\nSTOPPED: %s" % e)
    except KeyboardInterrupt:
        sys.exit("\nSTOPPED by you. The backup is not complete.")
