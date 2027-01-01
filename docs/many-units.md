# Working with many units

We have 20. This is the order we suggest:

1. **Label every unit** with a sticker: `unit01`, `unit02` and so on.
2. **Finish one unit completely.** Use it for a few days before touching the others.
3. **Back up every unit separately.** The `persist` and `modem` areas normally hold details that belong to one unit, such as network addresses. Never copy those between units.
4. **Compare the backups.** If the lines for `boot`, `system` and the startup parts in `MD5SUMS.txt` match, two units have the same software. Differences in `persist`, `modemst1` and `modemst2` are normal.
5. **Repeat the same steps** on the rest, one at a time.
6. **Keep one unit untouched** as a reference.

It's simplest to connect one Tely at a time. If you connect several, add the serial number shown by `adb devices`:

```
adb -s 1234abcd shell id
python tely_backup.py unit02 --serial 1234abcd
```

Keep a simple list:

| Unit | Backup done | Same software as unit01 | Tely app off | Used for |
|---|---|---|---|---|
| unit01 | | | | |
| unit02 | | | | |
