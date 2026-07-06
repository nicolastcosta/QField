$ErrorActionPreference = "Stop"

$androidSdk = if ($env:ANDROID_SDK_ROOT) { $env:ANDROID_SDK_ROOT } else { Join-Path $env:LOCALAPPDATA "Android\Sdk" }
$ndkRoot = if ($env:ANDROID_NDK_HOME) { $env:ANDROID_NDK_HOME } else { Join-Path $androidSdk "ndk\29.0.14206865" }
$buildDir = if ($env:QFIELD_BUILD_DIR) { $env:QFIELD_BUILD_DIR } else { "C:\qfb\x64" }
$adb = Join-Path $androidSdk "platform-tools\adb.exe"
$server = Join-Path $ndkRoot "toolchains\llvm\prebuilt\windows-x86_64\lib\clang\21\lib\linux\x86_64\lldb-server"
$package = "ch.opengis.apropria"
$activity = "$package/.QFieldActivity"
$qfieldModule = (Join-Path $buildDir "android-build\lib\libqfield_x86_64.so").Replace("\", "/")
$runtimeCommands = Join-Path $buildDir "qfield-lldb-runtime.txt"

& $adb wait-for-device

$installedPackage = (& $adb shell pm path $package | Out-String).Trim()
if (-not $installedPackage) {
    throw "QField nao esta instalado. Use Build + Install + Launch antes do Attach Only."
}

$existingPid = (& $adb shell pidof $package | Out-String).Trim()
if (-not $existingPid) {
    Write-Host "QField nao esta rodando; iniciando $activity..."
    & $adb shell am start -n $activity
    if ($LASTEXITCODE -ne 0) {
        throw "Falha ao iniciar $activity."
    }

    $deadline = (Get-Date).AddSeconds(20)
    do {
        Start-Sleep -Milliseconds 500
        $existingPid = (& $adb shell pidof $package | Out-String).Trim()
    } while (-not $existingPid -and (Get-Date) -lt $deadline)

    if (-not $existingPid) {
        throw "QField foi iniciado, mas o processo nao apareceu em ate 20 segundos."
    }
}

& $adb shell run-as $package pkill -9 -f qfield-lldb-server 2>$null
Start-Sleep -Milliseconds 500
& $adb shell run-as $package kill -CONT $existingPid 2>$null

$existingForward = & $adb forward --list | Select-String "tcp:5039"
if ($existingForward) {
    & $adb forward --remove tcp:5039
}

& $adb push $server /data/local/tmp/qfield-lldb-server

$copyCommand = "cat /data/local/tmp/qfield-lldb-server | run-as $package sh -c 'cat > files/qfield-lldb-server'"
& $adb shell $copyCommand
if ($LASTEXITCODE -ne 0) {
    throw "Falha ao copiar lldb-server para a pasta privada do app."
}

& $adb shell run-as $package chmod 700 files/qfield-lldb-server
& $adb forward tcp:5039 tcp:5039

$pidText = (& $adb shell pidof $package | Out-String).Trim()
if (-not $pidText) {
    throw "QField nao esta rodando."
}

Start-Process -WindowStyle Hidden -FilePath $adb -ArgumentList @(
    "shell",
    "run-as",
    $package,
    "files/qfield-lldb-server",
    "gdbserver",
    "0.0.0.0:5039",
    "--attach",
    $pidText
)

Start-Sleep -Seconds 3

$serverProcess = & $adb shell ps -A | Select-String "qfield-lldb-server"
$forward = & $adb forward --list | Select-String "tcp:5039"
$tracerLine = & $adb shell run-as $package cat "/proc/$pidText/status" | Select-String "TracerPid"
$tracerPid = if ($tracerLine) { $tracerLine.ToString().Split(":")[1].Trim() } else { "0" }
if (-not $serverProcess -or -not $forward -or $tracerPid -eq "0") {
    throw "O lldb-server nao iniciou corretamente na porta 5039."
}

$moduleMap = & $adb shell run-as $package cat "/proc/$pidText/maps" |
    Select-String "libqfield_x86_64.so" |
    Select-Object -First 1
if (-not $moduleMap) {
    throw "Nao foi possivel localizar libqfield_x86_64.so na memoria do processo."
}

$loadBase = "0x" + (($moduleMap.ToString() -split "-")[0].Trim())
"target modules load --file $qfieldModule --slide $loadBase" |
    Set-Content -Path $runtimeCommands -Encoding ASCII

Write-Host "LLDB server anexado ao PID $pidText pela porta 5039 (tracer PID $tracerPid)."
Write-Host "Simbolos QField preparados no endereco $loadBase."

