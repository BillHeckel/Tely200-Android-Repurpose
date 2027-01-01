# Tools

New here? Follow [the guide](../README.md) instead. It tells you when to use each tool.

| Tool | Runs on | What it does | Status |
|---|---|---|---|
| [backup/tely_backup.py](backup/tely_backup.py) | Your computer | Copies and checks the Tely's partitions | Tested in simulation only |
| [camera/tely-grab](camera/tely-grab.md) | Tely | Takes photos and short videos | Works |
| [camera/tely-uvc](camera/tely-uvc.md) | Tely | Lists camera modes | Works |
| [audio/tely-sound](audio/tely-sound.md) | Tely | Plays sound on the speaker | Works on the original kernel |
| [audio/tely-audio](audio/tely-audio.md) | Tely | Records the microphone | Works on the original kernel |
| [audio/Check-Tely-Speaker.cmd](audio/Check-Tely-Speaker.cmd) | Windows | Installs `tely-sound` and runs its safety check | Used on hardware |
| [kernel-check/Check-Tely-v5.cmd](kernel-check/Check-Tely-v5.cmd) | Windows | Saves a status report | Used on hardware |
| [diagnostics/h264-stages](diagnostics/h264-stages) | Both | Investigates the v5 video crash | Log checker used on hardware; `tely-step` in emulation only |
| [diagnostics/audio-crossover](diagnostics/audio-crossover) | Tely | Investigates 48 kHz noise | Tested in emulation only |

The programs that run on the Tely are small, ready-to-use ARM files with no extension. Their C source is beside them. They need no installation and make no network connections.

Check downloads against [SHA256SUMS](../SHA256SUMS).
