# Repurposing the Tely 200

The Tely 200 is a video conferencing unit made by Tely Labs: a camera, microphones, a speaker and a small Android computer in one box. It relied on Tely's online service, and [that service was shut down along with the company](https://reverseengineering.stackexchange.com/questions/16332/reverse-engineering-a-tely-200-camera).

The hardware is still useful, and you don't need to break any security to use it. This guide takes you from a dead unit to one you control, one step at a time. You don't need programming experience for steps 1 to 7.

![Main board with its parts labeled](images/main-board-labeled.jpg)

> [!WARNING]
> **Don't factory-reset the unit or hold its reset button.** One owner reported that [a reset wiped the firmware, and the unit then tried to download a new copy from Tely's dead server](https://www.reddit.com/r/sysadmin/comments/71lqhy/what_happened_to_tely_labs/).

## Start here

| Step | What you do | Changes the Tely? |
|---|---|---|
| [1. Before you start](docs/01-before-you-start.md) | Gather parts and learn the safety rules | No |
| [2. Connect with ADB](docs/02-connect-with-adb.md) | Control the Tely from your computer | No |
| [3. Make a backup](docs/03-make-a-backup.md) | Save a checked copy of its software | No |
| [4. Get past the Tely app](docs/04-get-past-the-tely-app.md) | Reach the normal Android home screen | Yes, can be undone |
| [5. Install apps](docs/05-install-apps.md) | Add a media player or other apps | Yes, can be undone |
| [6. Use the camera](docs/06-use-the-camera.md) | Take photos and record video | Temporary files only |
| [7. Use the sound](docs/07-use-sound.md) | Play sounds and record the microphone | Temporary files only |
| [8. Try the custom kernel](docs/08-try-the-custom-kernel.md) | Advanced: start our own system core from memory | Not installed; gone after a power cycle |
| [9. Project ideas](docs/09-project-ideas.md) | Choose what to build | Depends |

Do steps 1 to 3 in order. After that, skip to whichever step you need.

```mermaid
flowchart TD
    A[1. Before you start] --> B[2. Connect with ADB]
    B --> C[3. Make a backup]
    C --> D[4. Get past the Tely app]
    D --> E[5. Install apps]
    C --> F[6. Camera]
    C --> G[7. Sound]
    C --> H[8. Custom kernel]
    E --> I[9. Build a project]
    F --> I
    G --> I
    H --> I
```

Stuck? See [Troubleshooting](docs/troubleshooting.md). Unfamiliar word? See the [Glossary](docs/glossary.md). Have several units? See [Working with many units](docs/many-units.md).

## What works

"Yes" means it was seen working on a real Tely 200. The tests were done on one unit at a time, so yours could behave differently.

| Feature | Original software | Custom v5 kernel |
|---|---|---|
| Full (root) control over USB | Yes | Yes |
| Starting a system from memory | Yes | Yes |
| HDMI output | Yes | HDMI2 only, 1080p at 60 Hz |
| All four processor cores | Yes | Yes |
| Camera photos (JPEG) | Not recorded | Yes |
| Camera video (H.264, 720p) | Yes | Failed on the first try |
| Built-in speaker | Yes | Not tested |
| Microphone at 16 kHz | Yes | Not tested |
| Microphone at 48 kHz | Noisy | Not tested |
| Ethernet | Not tested | Driver loads, no link seen |
| Wi-Fi | Not tested | No, driver missing |
| HDMI input | Not tested | Not tested |

The evidence and full test history are in [What works](reference/what-works.md).

**Not yet tried on hardware:** the backup script (step 3) and turning off the Tely apps (step 4). Both pages say so where it matters.

## What's in this repository

```
docs/         The step-by-step guide
images/       Photos of the boards and a camera sample
tools/        Backup script, camera and sound programs, with source code
kernel/       Custom kernel, its source changes, and the image builder
reference/    Hardware details, pin lists, partition map and sample logs
```

Tely's own software isn't included. Where a step needs it, the tools use the backup from your own unit.

## Security

Android 4.4 is from 2013 and no longer gets security fixes. Anyone who can reach the unit's USB port has full control. Keep it on a separate or guest network, don't sign in to important accounts on it, and cover the camera when you aren't using it.

## Licenses

The guide, photos and tools are under [CC BY 4.0](LICENSE-CC-BY-4.0.txt). The kernel files are under [GPL version 2](kernel/source/COPYING). See [LICENSE.md](LICENSE.md) for details.

This is an independent hobby project with no connection to Tely Labs, Inforce Computing, Qualcomm or Google. You use it at your own risk.
