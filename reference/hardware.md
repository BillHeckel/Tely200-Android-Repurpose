# Hardware reference

Identified from the boards themselves and from a running unit. Serial numbers and network addresses are masked in the photos.

## Main board

![Main board](../images/main-board-labeled.jpg)

| Part | Details |
|---|---|
| Board | PCA#500140 RevP6, labeled IFC64B0-00-P3, "Inforce Computing Inc. 2014" |
| Processor | Qualcomm APQ8064, four cores, up to 1.728 GHz |
| Power chip | Qualcomm PMM8920 |
| Memory | 4x Nanya NT5CC256M16CP-DI, about 2 GB total |
| Storage | SanDisk SDIN7DP2-4G, 4 GB eMMC |
| HDMI1 output | ITE IT6263 bridge chip |
| HDMI2 output | Built into the processor |
| HDMI input | Toshiba TC358743 |
| Ethernet | Atheros AR8151, gigabit |
| Wi-Fi and Bluetooth | Qualcomm Atheros QCA6234X |
| Sound | Qualcomm WCD9311 |
| USB hub | SMSC USB2514 |
| Software | Android 4.4.2 (KOT49H), `userdebug`, Linux 3.4.0 |
| USB ID, normal | `05c6:9025` |
| USB ID, fastboot | `18d1:d00d` |

### Debug headers

![Debug headers](../images/debug-headers-labeled.jpg)

None has pins fitted, and we haven't measured any of them. The kernel's console is `ttyHSL0` at 115200 8N1, but we don't know which header carries it.

### Back of the board

![Back of the board](../images/board-back-buttons-labeled.jpg)

SW4 is power and SW5 is recovery. SW2, marked DLOAD MODE, has no button fitted. We haven't confirmed what SW3 does, so don't press it.

## Camera board

![Camera board](../images/camera-board-labeled.jpg)

![Lens module](../images/camera-lens-module.jpg)

| Part | Details |
|---|---|
| Board | ASSY-001923-REVP2 |
| Processor | Maxim MAX64380, firmware 4.3.25 |
| Sensor | OmniVision OV2710 |
| Memory | Nanya NT5TU64M16HG-AC, 128 MB |
| Firmware storage | 25L1606 flash chip, 2 MB |
| Lens module | Wuxi Vision JK02E R3.0 |
| USB ID | `0b6a:4d52` |
| Video | Up to 1280 x 720 |
| Microphone | Stereo, at 8, 16, 24 or 48 kHz |

### Device names

The numbers change between kernels. The programs in this repository find the right one by themselves.

| | Original | Custom v5 |
|---|---|---|
| Camera, H.264 only | `/dev/video2` | `/dev/video0` |
| Camera, all formats | `/dev/video3` | `/dev/video1` |
| HDMI input | `/dev/video0`, `video1` | `/dev/video2`, `video3` |
| Main sound card | card 0 | card 1 |
| Camera microphone | card 1 | card 0 |

## Heat

| Cooling | Result |
|---|---|
| No heatsink | Slows down from heat |
| Small Raspberry Pi heatsink | Slows down from heat |
| Original heatsink | No slowdown seen |

Main sensor at idle: about 46 °C on both kernels. We haven't measured long heavy use on v5.

## More

[Board notes: pins, I2C addresses, remote control codes](board-notes.md) · [Partitions](partitions.md) · [Camera USB details](camera-usb-descriptors.md) · [What works](what-works.md)
