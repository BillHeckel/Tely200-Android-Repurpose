# Custom kernel

To try it, follow [step 8 of the guide](../docs/08-try-the-custom-kernel.md).

| File | Purpose |
|---|---|
| `make_boot_image.py` | Combines the kernel with the startup files from your own backup |
| `prebuilt/zImage-v5` | The compiled kernel, version 3.4.0-g40c971be |
| `source/qualcomm-to-tely-v5.patch` | All our changes, from Qualcomm's public kernel to v5 |
| `source/v4-to-v5.patch` | Only the last set of changes |
| `source/tely200.config` | Build settings |
| `source/BUILD.md` | How to build it |
| `source/COPYING` | The kernel's license, GPL version 2 |

The base is [Qualcomm's public kernel](https://git.codelinaro.org/clo/la/kernel/msm) at revision `7afc0a7043d103e831b9060c52088b4cb6f44b56`. The patch includes [Inforce's public changes for the IFC6410](https://github.com/pramod-ifc/inforce-ifc6410-rel3.1), a similar board, plus our support for the Tely board.
