# Board notes

These values were read from the kernel inside a stock Tely 200 `boot.img`, then used to build a custom kernel that boots. Pin names in capitals are the kernel's own labels.

## Boot image

| Item | Value |
|---|---|
| SHA-256 | `8e9ea6a3c81c330f9a0ab458ceaf7e7b85ba185521439193c7f8ca8b252970c0` |
| Kernel | Linux 3.4.0-g798d965-00048-g2408954, GCC 4.7, built 8 July 2018 |
| Kernel load address | `0x80208000` |
| Ramdisk load address | `0x82200000` |
| Tags address | `0x80200100` |
| Page size | 2048 |
| Command line | `console=ttyHSL0,115200,n8 androidboot.hardware=qcom user_debug=31 msm_rtb.filter=0x3F ehci-hcd.park=3 maxcpus=2` |
| After the ramdisk | 256 bytes at `0x694800` that look like an RSA-2048 signature |

## Board identity

- Machine name: `QCT APQ8064 IFC64B0`
- The kernel defines the IFC64B0 as machine ID 3956 (`0xF74`). The public IFC6410 code uses 3954.
- **The unit boots as ID 3948** (`0xF6C`, the Qualcomm APQ8064 CDP), not 3956. Confirmed on a running unit: `/proc/cpuinfo` reports `Hardware : QCT APQ8064 CDP`.
- The custom kernel accepts both IDs.

## Fastboot

`adb reboot bootloader` puts the unit into fastboot mode, USB ID `18D1:D00D`. Windows needs Google's USB driver, selected by hand as "Android Bootloader Interface". `fastboot getvar all` returns an empty list.

`fastboot boot` works: the stock image came up with `maxcpus=2` and an edited one with `maxcpus=4`, so images can be tested from RAM without writing to storage. The edited image was accepted, so this path doesn't enforce the boot image signature. `fastboot flash` hasn't been tested.

## Custom kernel tests

See [what-works.md](what-works.md#kernel-history) for the history of every build.

`/proc/last_kmsg` doesn't exist on this board because the kernel sets up no RAM console, so a failed boot leaves no log there.

## Main chip pins

| GPIO | Use |
|---|---|
| 8 / 9 | I2C bus GSBI3, data / clock |
| 12 / 13 | HDMI input chip I2C, data / clock |
| 14-17 | Bluetooth UART: TX, RX, CTS, RFR |
| 20 / 21 | I2C bus GSBI1, data / clock |
| 27 | Ethernet (PCIe) reset |
| 39 | Audio codec pin group |
| 40 / 41 | SLIMbus audio |
| 56 | `LVDS_HDMI_DETECT#`, cable detect for the IT6263 output |
| 59 | `USBCAM_OCP_FLAG`, USB camera overcurrent input |
| 63-68 | Wi-Fi SDIO: data 3-0, command, clock |
| 70 / 71 / 72 | HDMI output DDC clock / data / hot-plug |
| 77 | External 3.3 V enable |
| 47-50 | Speaker I2S pin group |
| 82 / 83 | GSBI7 UART TX / RX. Probably the `ttyHSL0` console; header not traced |
| 88 | IR receiver |

## Power chip pins

Linux number = PM8921 GPIO + 151, or MPP + 195.

| PM8921 pin | Linux number | Use |
|---|---|---|
| GPIO 5 | 156 | `USBCAM_PWR_EN`, driven low at boot |
| GPIO 6 | 157 | Ethernet (PCIe) wake |
| GPIO 13 | 164 | Ethernet (PCIe) power |
| GPIO 18 | 169 | `IFC64B0CAM_LED#`, camera LED |
| GPIO 28 | 179 | HDMI input chip reset (`CAM_RESET`), 10 ms low then high |
| GPIO 26 | 177 | Display backlight PWM |
| GPIO 34 | 185 | Audio codec reset |
| GPIO 35 | 186 | `IFC64B0_RST_BTN#`, active low |
| GPIO 36 | 187 | Display enable, high = on |
| GPIO 43 | 194 | Wi-Fi reset |
| GPIO 44 | 195 | Bluetooth reset |
| MPP 7 | 202 | External 5 V enable |
| MPP 12 | 207 | `HDMI_INPUT_DETECT_GPIO#` |

## I2C addresses

| Chip | Address | Bus |
|---|---|---|
| TC358743 HDMI input | `0x0F` | GSBI4 |
| IT6263 HDMI output | `0x4C` | GSBI3 (bus 3) |

The stock kernel feeds the IT6263 1920x1080 at 60 Hz over dual-channel LVDS.

## SATA

The stock kernel doesn't set up SATA on this board.

## Reset button warning

When `IFC64B0_RST_BTN#` is pressed, the kernel starts a 5-second timer. If the button is still held when it expires, the kernel runs `/system/xbin/tely_updater` as root. Releasing it within about 5 seconds cancels the timer. Tely's update server is gone, so don't hold this button. We believe it is the rear reset button, but haven't tested it. The custom v5 kernel treats it as an ordinary key.

## Services that start Tely code

The ramdisk's `init.target.rc` starts these as root:

- `/system/etc/init.tely.misc.sh`
- `/system/etc/init.tely.camera.sh`

## IR remote codes

The receiver uses the `rc-tely-nec` map. Codes are what the kernel receives.

    0x0102 KEY_BACK
    0x0103 KEY_UP
    0x0104 KEY_MENU
    0x0105 KEY_RIGHT
    0x0106 KEY_LEFT
    0x0107 KEY_ENTER
    0x010b KEY_DOWN
    0x8a11 KEY_ZOOMOUT
    0x8a16 KEY_ZOOMIN
    0x8a07 KEY_UP
    0x8a12 KEY_LEFT
    0x8a08 KEY_ENTER
    0x8a17 KEY_RIGHT
    0x8a09 KEY_DOWN
    0x8a14 KEY_MENU
    0x8a22 BTN_TRIGGER_HAPPY
    0x8a13 KEY_F3
    0x8a23 KEY_BACK
    0x8a15 KEY_1
    0x8a10 KEY_2
    0x8a01 KEY_3
    0x8a21 KEY_4
    0x8a20 KEY_5
    0x8a18 KEY_6
    0x8a05 KEY_7
    0x8a06 KEY_8
    0x8a04 KEY_9
    0x8a02 KEY_0
    0x8a03 BTN_TRIGGER_HAPPY2
    0x8a19 BTN_TRIGGER_HAPPY3
    0x6b02 KEY_Q
    0x6b03 KEY_W
    0x6b04 KEY_E
    0x6b05 KEY_R
    0x6b06 KEY_T
    0x6b07 KEY_Y
    0x6b08 KEY_U
    0x6b09 KEY_I
    0x6b10 KEY_O
    0x6b11 KEY_P
    0x6b12 KEY_A
    0x6b13 KEY_S
    0x6b14 KEY_D
    0x6b15 KEY_F
    0x6b16 KEY_G
    0x6b17 KEY_H
    0x6b18 KEY_J
    0x6b19 KEY_K
    0x6b20 KEY_L
    0x6b21 KEY_BACKSPACE
    0x6b41 KEY_Z
    0x6b23 KEY_X
    0x6b22 KEY_C
    0x6b24 KEY_V
    0x6b25 KEY_B
    0x6b26 KEY_N
    0x6b27 KEY_M
    0x6b28 KEY_DOT
    0x6b29 KEY_UP
    0x6b30 KEY_ENTER
    0x6b40 KEY_MENU
    0x6b31 KEY_LEFTSHIFT
    0x6b32 KEY_SPACE
    0x6b35 KEY_COMMA
    0x6b36 KEY_LEFT
    0x6b37 KEY_DOWN
    0x6b38 KEY_RIGHT
    0xca95 BTN_TRIGGER_HAPPY4
    0xca90 BTN_TRIGGER_HAPPY5
    0xca81 BTN_TRIGGER_HAPPY6
    0xcaa1 BTN_TRIGGER_HAPPY7
    0xcaa0 BTN_TRIGGER_HAPPY8
    0xca85 BTN_TRIGGER_HAPPY9
    0xca86 BTN_TRIGGER_HAPPY10
    0xca84 BTN_TRIGGER_HAPPY11
    0xca82 BTN_TRIGGER_HAPPY12
    0xcaa4 BTN_TRIGGER_HAPPY13
    0x8a24 BTN_TRIGGER_HAPPY14
    0xcaa5 BTN_TRIGGER_HAPPY15
    0xcaa6 BTN_TRIGGER_HAPPY16
    0x8a26 BTN_TRIGGER_HAPPY17
    0xcaa7 BTN_TRIGGER_HAPPY18
    0x8a27 BTN_TRIGGER_HAPPY19
    0x8a28 BTN_TRIGGER_HAPPY20
    0xcaa8 BTN_TRIGGER_HAPPY21
    0xca12 BTN_TRIGGER_HAPPY22
    0xca25 BTN_TRIGGER_HAPPY23
    0xca22 BTN_TRIGGER_HAPPY24
    0xca14 BTN_TRIGGER_HAPPY25
    0xca04 BTN_TRIGGER_HAPPY26
    0xca15 BTN_TRIGGER_HAPPY27
    0xca16 BTN_TRIGGER_HAPPY28
    0xca17 BTN_TRIGGER_HAPPY29
    0xca09 BTN_TRIGGER_HAPPY30
    0xca18 BTN_TRIGGER_HAPPY31
    0xca19 BTN_TRIGGER_HAPPY32
    0xca20 BTN_TRIGGER_HAPPY33
    0xca27 BTN_TRIGGER_HAPPY34
    0xca26 BTN_TRIGGER_HAPPY35
    0xca10 BTN_TRIGGER_HAPPY36
    0xca11 BTN_TRIGGER_HAPPY37
    0xca02 BTN_TRIGGER_HAPPY38
    0xca05 BTN_TRIGGER_HAPPY39
    0xca13 BTN_TRIGGER_HAPPY40
    0xca06 KEY_BRL_DOT1
    0xca08 KEY_BRL_DOT2
    0xca24 KEY_BRL_DOT3
    0xca03 KEY_BRL_DOT4
    0xca23 KEY_BRL_DOT5
    0xca07 KEY_BRL_DOT6
    0xca41 KEY_BRL_DOT7