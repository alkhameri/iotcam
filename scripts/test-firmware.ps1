$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
Push-Location $repoRoot
try {
    & g++ -std=c++17 -O2 -static tests/test_filters.cpp -o build/test_filters.exe
    if ($LASTEXITCODE) { throw 'Filter test build failed' }
    & ./build/test_filters.exe
    if ($LASTEXITCODE) { throw 'Filter checks failed' }
    & g++ -std=c++17 -O2 -static tests/test_camera_config.cpp -o build/test_camera_config.exe
    if ($LASTEXITCODE) { throw 'Camera configuration test build failed' }
    & ./build/test_camera_config.exe
    if ($LASTEXITCODE) { throw 'Camera configuration checks failed' }
    & g++ -std=c++17 -O2 -static -I build/arduino-user/libraries/ArduinoJson/src tests/test_publication.cpp -o build/test_publication.exe
    if ($LASTEXITCODE) { throw 'Publication test build failed' }
    & ./build/test_publication.exe
    if ($LASTEXITCODE) { throw 'Publication checks failed' }
    & g++ -std=c++17 -O2 -static -I build/arduino-user/libraries/ArduinoJson/src tests/test_retention.cpp -o build/test_retention.exe
    if ($LASTEXITCODE) { throw 'Retention test build failed' }
    & ./build/test_retention.exe
    if ($LASTEXITCODE) { throw 'Retention checks failed' }
    # MinGW g++ and the pinned libraries installed by build-firmware.ps1 -Install.
    & g++ -std=c++17 -O2 -static -D__LINUX__ -I build/arduino-user/libraries/JPEGDEC/src -I build/arduino-user/libraries/JPEGENC/src tests/test_firmware.cpp build/arduino-user/libraries/JPEGDEC/src/JPEGDEC.cpp build/arduino-user/libraries/JPEGENC/src/JPEGENC.cpp -o build/test_firmware.exe
    if ($LASTEXITCODE) { throw 'Native test build failed' }
    & ./.venv/Scripts/python.exe tests/check_exports.py
    if ($LASTEXITCODE) { throw 'Photo export checks failed' }
} finally { Pop-Location }
