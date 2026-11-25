param([switch]$Install)
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
Push-Location $repoRoot
try {
    $toolDir = Join-Path $repoRoot 'build/tools'
    New-Item -ItemType Directory -Force -Path $toolDir | Out-Null
    $cli = Join-Path $toolDir 'arduino-cli.exe'
    if ($Install -and -not (Test-Path -LiteralPath $cli)) {
        $release = Invoke-RestMethod 'https://api.github.com/repos/arduino/arduino-cli/releases/tags/v1.6.0'
        $asset = $release.assets | Where-Object { $_.name -eq 'arduino-cli_1.6.0_Windows_64bit.zip' }
        if (-not $asset -or -not $asset.digest.StartsWith('sha256:')) { throw 'Missing official CLI download/digest' }
        $archive = Join-Path $toolDir 'arduino-cli.zip'
        Invoke-WebRequest -UseBasicParsing -Uri $asset.browser_download_url -OutFile $archive
        if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLower() -ne $asset.digest.Substring(7)) {
            throw 'Arduino CLI download checksum mismatch'
        }
        Expand-Archive -LiteralPath $archive -DestinationPath $toolDir -Force
    }
    if (-not (Test-Path -LiteralPath $cli)) { throw 'Run scripts/build-firmware.ps1 -Install first' }
    $portableRoot = $repoRoot.Replace('\', '/')
    @"
board_manager:
  additional_urls:
    - https://espressif.github.io/arduino-esp32/package_esp32_index.json
directories:
  data: $portableRoot/build/arduino-data
  downloads: $portableRoot/build/arduino-downloads
  user: $portableRoot/build/arduino-user
"@ | Set-Content -LiteralPath build/arduino-cli.yaml -Encoding UTF8
    if ($Install) {
        & $cli core update-index --config-file build/arduino-cli.yaml
        if ($LASTEXITCODE) { throw 'Index download failed' }
        & $cli core install esp32:esp32@4.0.0 --config-file build/arduino-cli.yaml
        if ($LASTEXITCODE) { throw 'ESP32 core installation failed' }
        & $cli lib install 'Adafruit BusIO@1.17.4' 'Adafruit GFX Library@2.0.0' 'Adafruit SSD1306@2.5.17' 'JPEGDEC@1.8.5' 'bb_spi_lcd@2.9.10' 'JPEGENC@1.1.0' 'Arducam_Mega@3.0.0' 'ArduinoJson@7.4.3' --config-file build/arduino-cli.yaml
        if ($LASTEXITCODE) { throw 'Library installation failed' }
    }
    # Arducam 3.0.0 returns SPI.begin() from a void wrapper; ESP32 returns bool.
    # Apply the one-line compatibility fix to our local, ignored library copy.
    $spiWrapper = Join-Path $repoRoot 'build/arduino-user/libraries/Arducam_Mega/src/Arducam/ArducamSpi.cpp'
    $source = [IO.File]::ReadAllText($spiWrapper)
    if ($source.Contains('return SPI.begin();')) {
        [IO.File]::WriteAllText($spiWrapper, $source.Replace('return SPI.begin();', 'SPI.begin();'), [Text.UTF8Encoding]::new($false))
    } elseif (-not $source.Contains('SPI.begin();')) { throw 'Unexpected Arducam SPI wrapper version' }
    # Core 4.0.0 invokes a .cmd directly at prelink. Windows drops the first path's
    # quotes when it contains spaces. `cmd /c call` preserves the quoted path.
    $platformFile = Join-Path $repoRoot 'build/arduino-data/packages/esp32/hardware/esp32/4.0.0/platform.txt'
    $platform = [IO.File]::ReadAllText($platformFile)
    $oldHook = 'tools.configure_link_libs.cmd.windows="{runtime.platform.path}\tools\configure_link_libs.cmd"'
    $newHook = 'tools.configure_link_libs.cmd.windows=cmd /c call "{runtime.platform.path}\tools\configure_link_libs.cmd"'
    if ($platform.Contains($oldHook)) {
        [IO.File]::WriteAllText($platformFile, $platform.Replace($oldHook, $newHook), [Text.UTF8Encoding]::new($false))
    } elseif (-not $platform.Contains($newHook)) { throw 'Unexpected ESP32 prelink hook version' }
    & $cli compile --jobs 4 --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=default' --config-file build/arduino-cli.yaml --build-path "$portableRoot/build/firmware" "$portableRoot/firmware/iotcam"
    if ($LASTEXITCODE) { throw 'Firmware build failed' }
    Write-Output 'Build complete. This script does not flash the device.'
} finally { Pop-Location }
