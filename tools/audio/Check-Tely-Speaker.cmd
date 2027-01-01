@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "LOG=Tely-speaker-%RANDOM%-%RANDOM%.txt"
adb get-state || goto fail
adb push tely-sound /data/local/tmp/tely-sound || goto fail
adb shell chmod 755 /data/local/tmp/tely-sound || goto fail
adb shell id > "%LOG%" 2>&1
adb shell cat /proc/asound/cards >> "%LOG%" 2>&1
adb shell cat /proc/asound/pcm >> "%LOG%" 2>&1
adb shell /data/local/tmp/tely-sound info >> "%LOG%" 2>&1
type "%LOG%"
echo Saved %LOG%. No playback requested.
findstr /C:"Preflight OK. No writes." "%LOG%" >nul || goto fail
popd
exit /b 0
:fail
echo Check did not pass. Do not run beep or play. Check adb and any log shown.
popd
exit /b 1
