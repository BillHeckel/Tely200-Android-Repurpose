@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ADB=adb.exe"
if exist "%~dp0adb.exe" set "ADB=%~dp0adb.exe"
set "OUT=%~dp0Tely-H264-check-%RANDOM%-%RANDOM%.txt"
if exist "%OUT%" exit /b 1
"%ADB%" get-state | findstr /x /c:"device" >nul
if errorlevel 1 (
  echo No single authorized ADB device. Check adb devices. No reboot or retry attempted.
  exit /b 1
)
echo Taking a read-only snapshot. No stream, reboot, root restart or log clearing.
call :snapshot >"%OUT%" 2>&1
if errorlevel 1 (
  echo ADB may have disconnected. Keep any partial report.
)
echo Report: "%OUT%"
echo Review before sharing. No captured image, video, or full tombstone is copied.
exit /b 0

:snapshot
set "KW=uvc video4linux v4l2 vb2_ videobuf max64380 tely-grab ehci 0b6a 4d52 watchdog panic oops BUG: segfault last_kmsg_unavailable"
echo === Camera and fault lines from current kernel; first available evidence ===
"%ADB%" shell dmesg | findstr /i /l "%KW% usb 1-1: [< allocation killed memory handle error trace permission denied"
echo === Kernel version and uptime in seconds ===
"%ADB%" shell cat /proc/version /proc/uptime
echo === Current boot complete, ADB shell identity ===
"%ADB%" shell getprop sys.boot_completed
"%ADB%" shell id
echo === Previous kernel log if exposed; may be absent, stale or unrelated ===
"%ADB%" shell "if [ -r /proc/last_kmsg ]; then cat /proc/last_kmsg; else echo last_kmsg_unavailable; fi" | findstr /i /l "%KW% usb 1-1: [< allocation killed memory handle error trace permission denied"
echo === Camera identity from sysfs; no camera node opened ===
"%ADB%" shell "for f in /sys/class/video4linux/video*/name; do echo $f; cat $f; done"
"%ADB%" shell cat /sys/bus/usb/devices/1-1/idVendor /sys/bus/usb/devices/1-1/idProduct /sys/bus/usb/devices/1-1/devnum
echo === File sizes only; old samples may predate the incident ===
"%ADB%" shell ls -l /data/local/tmp/tely-grab /data/local/tmp/tely.h264 /data/local/tmp/tely-alt.h264
echo === Running capture process, if any ===
"%ADB%" shell ps | findstr /i /l /c:"tely-grab"
echo === Android native fault lines, if logged ===
"%ADB%" shell logcat -d -v brief | findstr /i /l /c:"tely-grab" /c:"Fatal signal" /c:"SIGSEGV" /c:"SIGBUS" /c:"SIGABRT" /c:"SIGILL" /c:"SIGFPE" /c:"SIGKILL"
echo === End of snapshot: ADB state ===
"%ADB%" get-state
exit /b %errorlevel%
