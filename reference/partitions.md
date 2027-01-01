# Partitions

Read from a running unit. Storage is `/dev/block/mmcblk0`, 3,866,624 KB in 21 partitions.

| No. | Name | Size | Purpose | Safe to write? |
|---|---|---|---|---|
| p1 | modem | 64 MB | Firmware for the processor's helper chips | No |
| p2, p3, p4 | sbl1, sbl2, sbl3 | 128, 256, 512 KB | First startup code | **Never** |
| p5 | aboot | 512 KB | Bootloader, including fastboot | **Never** |
| p6 | rpm | 512 KB | Power control | **Never** |
| p7 | boot | 10 MB | Kernel and ramdisk | Experts, with a backup |
| p8 | tz | 512 KB | Secure startup code | **Never** |
| p9 | pad | 1 KB | Spacer | No |
| p10, p11 | modemst1, modemst2 | 3 MB each | Modem settings | No |
| p12 | system | 512 MB | Android | Experts, with a backup |
| p13 | userdata | 2 GB | Apps and settings | Used by Android |
| p14 | persist | 8 MB | Details of this one unit | No |
| p15 | cache | 512 MB | Temporary files | Used by Android |
| p16 | misc | 1 MB | Startup messages | No |
| p17 | recovery | 10 MB | Recovery system | No |
| p18 | fsg | 3 MB | Modem settings copy | No |
| p19, p20 | ssd, grow | 8, 5 KB | Small Qualcomm areas | No |
| p21 | DDR | 128 MB | Unknown. Unusually large for this name | No |

Purposes are the usual ones for Qualcomm devices of this age. We confirmed the names and sizes, not every purpose.

One unit has run from a boot partition with an edited boot image, so the bootloader accepts at least some changes there. The exact write command wasn't recorded, and `fastboot flash` is untested.
