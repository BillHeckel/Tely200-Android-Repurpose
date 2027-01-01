@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ADB=adb.exe"
if exist "%~dp0adb.exe" set "ADB=%~dp0adb.exe"
set "OUT=%~dp0Tely-v5-%RANDOM%-%RANDOM%.txt"
if exist "%OUT%" exit /b 1
"%ADB%" get-state | findstr /x /c:"device" >nul
if errorlevel 1 (
  echo Connect one authorized Tely with ADB working. Put adb.exe beside this file or in PATH.
  exit /b 1
)
echo Reading Tely status. No changes will be made to the device.
call :status >"%OUT%" 2>&1
type "%OUT%"
findstr /l /c:"3.4.0-g40c971be" "%OUT%" >nul
if errorlevel 1 echo NOTE: Not the packaged v5 release. Saving the report for comparison.
call :details >>"%OUT%" 2>&1
findstr /l /c:"Brought up " /c:"FrameBuffer[0]" /c:"msm_thermal: enabled" /c:"Tely LED: stage" /c:"gpio-169" "%OUT%"
echo Report: "%OUT%"
exit /b 0

:status
echo === Kernel ===
"%ADB%" shell busybox uname -r
echo === Boot complete, uptime ===
"%ADB%" shell getprop sys.boot_completed
"%ADB%" shell cat /proc/uptime
echo === CPU masks: possible, present, online ===
"%ADB%" shell cat /sys/devices/system/cpu/possible /sys/devices/system/cpu/present /sys/devices/system/cpu/online
echo === Per-CPU counters ===
"%ADB%" shell "busybox grep '^cpu' /proc/stat"
echo === CPU0: governor, current kHz, maximum kHz ===
"%ADB%" shell "cd /sys/devices/system/cpu/cpu0/cpufreq && cat scaling_governor scaling_cur_freq scaling_max_freq"
echo === USB state and framebuffer IDs ===
"%ADB%" shell getprop sys.usb.state
"%ADB%" shell cat /proc/fb
echo === Android services ===
for %%S in (thermald thermal-engine mpdecision) do (
  echo %%S:
  "%ADB%" shell getprop init.svc.%%S
)
echo === Kernel thermal polling and core control ===
"%ADB%" shell cat /sys/module/msm_thermal/parameters/enabled /sys/module/msm_thermal/core_control/enabled
echo === Sensor types, modes and raw values where available ===
"%ADB%" shell "for z in /sys/class/thermal/thermal_zone*; do if test -r $z/type; then echo $z; cat $z/type; m=unknown; if test -r $z/mode; then m=$(cat $z/mode); fi; echo mode=$m; if test x$m != xdisabled; then cat $z/temp; fi; fi; done"
echo === Online after snapshot ===
"%ADB%" shell cat /sys/devices/system/cpu/online
exit /b 0

:details
echo === Device platform ===
for %%P in (ro.board.platform ro.hardware ro.product.device) do (
  echo %%P:
  "%ADB%" shell getprop %%P
)
echo === Thermal profiles present on disk, not proof of active selection ===
for %%F in (thermald-8064.conf thermald-8064ab.conf thermal-engine-8064.conf thermal-engine-8064ab.conf) do (
  echo === /system/etc/%%F ===
  "%ADB%" shell cat /system/etc/%%F
)
echo === Thermal daemon startup messages if retained ===
"%ADB%" shell "logcat -d -v brief -s ThermalEngine:V Thermald:V thermald:V ThermalDaemon:V '*:S' | busybox tail -n 60"
echo === GPIO 169 state if exposed by debugfs ===
"%ADB%" shell "busybox grep -E 'gpio-169([^0-9]|$)|IFC64B0CAM_LED' /sys/kernel/debug/gpio"
echo === Kernel log, including boot arguments when available ===
"%ADB%" shell "busybox dmesg -s 1048576 | busybox sed -e 's/androidboot.serialno=[^ ]*/androidboot.serialno=REDACTED/g'"
exit /b 0
