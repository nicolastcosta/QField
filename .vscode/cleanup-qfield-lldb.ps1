$androidSdk = if ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } else { Join-Path $env:LOCALAPPDATA "Android\Sdk" }
$adb = Join-Path $androidSdk "platform-tools\adb.exe"
$package = "ch.opengis.qfield_debug"

$pidText = (& $adb shell pidof $package | Out-String).Trim()
$existingForward = & $adb forward --list | Select-String "tcp:5039"
if ($existingForward) {
    & $adb forward --remove tcp:5039
}
& $adb shell run-as $package pkill -9 -f qfield-lldb-server 2>$null
Start-Sleep -Milliseconds 500

if ($pidText) {
    & $adb shell run-as $package kill -CONT $pidText 2>$null
}

Write-Host "Sessao LLDB limpa; processo QField retomado."
