# Bench software

The USB/CH343 bench path successfully captured, filtered and published three owner-confirmed photos on November 24 after camera power moved to the separate STM32 USB 5V supply. On November 25 the standalone application completed its first direct Wi-Fi publication: 5 MP capture, Pixel review, flash save, Cloudinary upload and PostPeer publication through the iPhone hotspot. The owner confirmed the OLED's success message and device status returned to `pending=0`. Camera power now comes from the owner's working ESP32 3V3 connection, with STM32 removed. See the [publication record](portable-setup.md#first-standalone-publication-november-25). The chronological tests below retain earlier failures, including the initial standalone Wi-Fi brownout, as diagnostic evidence.

The PC uploader reads service keys from ignored `.env`. Standalone firmware instead receives those settings over USB and stores them in unencrypted NVS; source and generated application binaries do not contain the credentials. The Windows PC publisher was stopped at handoff. On November 25 the owner removed STM32 and reports the camera working from a different ESP32 3V3 supply pin; see the [current power record](portable-setup.md#current-camera-power-november-25).

## MacBook setup

Use Python 3.11 or newer and Apple's C++ compiler (Xcode or Command Line Tools). From the repository root:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
# First checkout: download and verify Arduino CLI, install pinned dependencies, build.
.venv/bin/python scripts/build-firmware.py --install
# Subsequent builds reuse the project-local installation.
.venv/bin/python scripts/build-firmware.py
# For the ESP32 native USB connector used by the current Mac session:
.venv/bin/python scripts/build-firmware.py --console native-usb
# Python queue tests, native controls/publication tests and real JPEG export checks.
.venv/bin/python scripts/test-firmware.py
# List serial devices without opening a receiver or publishing anything.
.venv/bin/python -m serial.tools.list_ports -v
```

The Python scripts resolve paths relative to the repository, so they also work when invoked from another directory. CLI archives come from the [official pinned Arduino release](https://github.com/arduino/arduino-cli/releases/tag/v1.6.0), with its SHA-256 checked before extracting the executable. All toolchains, native binaries, synthetic JPEGs and firmware stay under ignored `build/`; the application also gets a `.bin.sha256` sidecar. `--sketch spi_probe` builds the diagnostic separately in `build/spi-probe/`. Neither script flashes, formats storage, provisions settings or runs a publisher. The build preserves 16 MB flash, OPI PSRAM and the existing partition scheme. Linux uses the same scripts but requires separate validation; Windows retains the PowerShell scripts below.

The default `--console uart` sends application logs, commands, provisioning and fallback photo transfers through UART0/CH343. `--console native-usb` instead enables hardware CDC/JTAG with CDC on boot and writes separate artifacts under `build/firmware-nativeusb/` (or `build/spi-probe-nativeusb/`). This matches the observed `303A:1001` native device at `/dev/cu.usbmodem101`; it does not turn that connector into a CH343 bridge. The native build is now installed on the Mac-connected prototype. No indefinite USB-host wait is added. Camera pins, PSRAM, flash layout and standalone Wi-Fi behavior are unchanged; switching console transport requires an application update. See the [hardware validation](portable-setup.md#native-usb-console-validation-november-25).

Ignored `.env`, photos, queue databases and flash backups do not arrive with Git. This Mac checkout initially has none of them. The already-provisioned ESP32 can boot with its NVS settings; do not create replacement credentials or re-provision just to build. Copy private settings/backups privately from Windows if needed. Use the actual `/dev/cu...` port instead of COM11, and stop any serial monitor before flashing or provisioning. Keep the PC publisher stopped during standalone testing.

## PC setup

From the repository root in PowerShell:

```powershell
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe uploader.py check
```

Use Python 3.11 or newer (tested on 3.14). To create a new environment, run `python -m venv .venv` first. The supplied keys are already saved; do not overwrite `.env`. A new checkout can copy `.env.example` and fill it locally.

`check` only authenticates and lists Instagram integration IDs/usernames. `connect` opens PostPeer's default Instagram authorization in a browser. After authorization, `check --save-account` saves the ID only if exactly one Instagram integration is present. Multiple accounts require selecting the intended ID in `.env`. The November 24 check found one account and saved its ID locally; three subsequent USB/PC publications succeeded. Existing account setup does not need repeating on the Mac.

## Receiver and publisher

The matching [ESP32-S3 firmware](../firmware/iotcam/iotcam.ino) is flashed. Run the PC receiver from the repository root:

```powershell
# Receive confirmed photos to local storage; no public image upload or posting.
.\.venv\Scripts\python.exe uploader.py bridge --port COM11

# Receive and automatically publish each photo confirmed with a fresh 1.5-second button hold.
.\.venv\Scripts\python.exe uploader.py bridge --port COM11 --publish

# Inspect saved jobs or advance one queued/pending job without the camera attached.
.\.venv\Scripts\python.exe uploader.py status
.\.venv\Scripts\python.exe uploader.py process --publish
```

Only run one receiver/worker at a time. The OS lock releases on exit/crash. Stop the local-only receiver before starting the publisher. `--publish` also processes previously confirmed queued photos. `--caption "..."` on the bridge sets a caption for newly received photos; default is empty. Starting the bridge does not capture or press the shutter.

A hidden receiver was started with `--publish` for the November 24 bench session, then stopped during power diagnosis. Its launcher PID and logs are under ignored `private/uploader.pid`, `private/uploader.log` and `private/uploader-error.log`. This is a session process, not an installed startup service; after a reboot, run the command above again. The receiver logs firmware `READY`, `REVIEW`, `ERROR` and `DIAG` messages to diagnose capture stages without logging image payloads.

The local SQLite database `private/queue.sqlite3` contains the original, exact reviewed posting JPEG, immutable capture ID, selected filter, caption and publication state. It commits with `synchronous=FULL` before acknowledging receipt to the camera. It is ignored by Git and contains private photos; back it up locally. Do not delete it to retry a post.

Only the posting copy goes to Cloudinary. The Cloudinary asset ID is stable and overwrite is disabled. The complete PostPeer request, including its account ID and idempotency key, is committed before submission. An uncertain request is replayed with the same payload/key; once `postId` exists, recovery polls that post instead. PostPeer documents project-scoped keys as non-expiring. HTTP 202 alone never means posted. [Create/idempotency documentation](https://www.postpeer.dev/docs/posts/create-post), [result polling](https://www.postpeer.dev/docs/posts/get-post).

Transient service failures retry with bounded backoff. Authentication, missing account, validation or quota errors pause the job. After fixing configuration, `python uploader.py resume CAPTURE_ID` resumes a paused job with its original identity. Provider-reported failed jobs remain failed: inspect PostPeer before requesting a provider retry. The implementation does not automatically create a replacement post or purchase credits. Changing `.env` to another account does not redirect existing jobs.

Posting copies remain hosted after success; Cloudinary cleanup/quota monitoring is still manual. The PC must remain awake and online to publish, and USB must stay connected to receive new photos. Camera PSRAM is volatile: until the PC reports receipt, an interrupted capture is not durable. This limitation applies to USB mode. The later [standalone firmware](portable-setup.md) adds internal flash and direct Wi-Fi publication; SD and low-power management remain unfinished.

## Serial protocol

921600 baud, 8N1, UART0 through the CH343 bridge by default; the native-USB build uses the ESP32 hardware CDC port with the same protocol. Each confirmed transfer begins with `IOTCAM1 ` and a single JSON line (maximum 2048 bytes). Fields: 32-hex `id`, `confirmed: true`, `filter`, `original_size`, `posting_size`, `original_sha256`, `posting_sha256`. Exactly the original bytes then posting bytes follow, then a newline. Limits: 4 MiB per image, original 2592 x 1944 (or the Mega revision's 2592 x 1936), posting 1080 x 810 JPEG.

The receiver verifies lengths, SHA-256 and JPEG decoding before committing. `RECEIVED ID` means stored on PC, not posted. `POSTED ID`, `FAILED ID`, or `PAUSED ID` reports subsequent publishing state. Retrying the same immutable transfer is safe; different content using an existing ID is rejected. No service credentials travel over this serial protocol. A future network receiver needs separate device authentication and transport security.

## Firmware and controls

Build from the repository root on Windows:

```powershell
# First checkout: install pinned tools/libraries under ignored build/, then compile.
.\scripts\build-firmware.ps1 -Install
# Subsequent builds:
.\scripts\build-firmware.ps1
```

This compiles only. It does not open the serial port, erase flash, upload firmware or format a filesystem. Build output is in ignored `build/firmware/`. The owner confirmed wiring and authorized flashing November 24. A complete backup was saved before replacement; see the validation record below. Stop the receiver before opening COM11 with a flashing tool. Before future replacement, preserve any needed existing flash image under ignored `private/` and recheck the current port.

Pinned tools: Arduino CLI 1.6.0; ESP32 Arduino core 4.0.0; Arducam_Mega 3.0.0; Adafruit SSD1306 2.5.17, GFX 2.0.0, BusIO 1.17.4; JPEGDEC 1.8.5; JPEGENC 1.1.0; bb_spi_lcd 2.9.10; ArduinoJson 7.4.3. The sketch explicitly initializes the vendor camera instance's `lowPowerMode` flag, which its constructor leaves unset even though capture polling reads it. A 1 MHz diagnostic trial did not establish successful startup; SPI is restored to the vendor-recommended 8 MHz. A five-second reset/idle preflight now precedes sensor-ID validation and vendor initialization. This shows a camera SPI/power error on timeout instead of entering the vendor's unbounded first wait; later vendor waits remain covered by the task watchdog. Both build scripts fix Arducam's `void` SPI wrapper returning the boolean result of `SPI.begin()` in their local downloaded copies. The already-initialized SPI bus retains GPIO12/13/11. The Windows script also adds `cmd /c call` to core 4.0.0's prelink batch invocation so paths containing spaces work; that Windows-only fix is not applied on macOS/Linux. All patches affect only ignored downloaded dependencies. [Arducam source](https://github.com/ArduCAM/Arducam_Mega), [ESP32 Arduino source](https://github.com/espressif/arduino-esp32), [JPEG decoder](https://github.com/bitbank2/JPEGDEC), [JPEG encoder](https://github.com/bitbank2/JPEGENC).

Target: ESP32-S3, quad 16 MB flash, octal PSRAM, 3 MB app/9.9 MB FAT partition layout. UART0/CH343 is the default console; the Mac native-USB option is described above. The original USB-only sketch did not mount the FAT region; standalone firmware uses it as LittleFS and only formats wholly erased storage, as documented in [portable setup](portable-setup.md). It verifies 8 MB PSRAM, scans OLED addresses 0x3C/0x3D and checks the Mega 5 MP sensor ID. Missing hardware/allocation errors stop capture. A 15-second task watchdog bounds vendor camera operations that otherwise wait indefinitely; a watchdog reset can lose a photo still in PSRAM.

Each capture explicitly reapplies JPEG and 5 MP configuration with bounded, stable-idle waits before entering the SDK's capture/FIFO path. This prevents cached settings alone from skipping a required configuration write. The decoded header must still report 2592 x 1944 or 2592 x 1936. Native delayed-busy/timeout tests exercise this sequence; see the [resolution investigation and hardware evidence](portable-setup.md#reasserting-capture-configuration-november-25).

On November 25, that sequence and the enlarged buffer passed a physical capture with the camera on the owner's ESP32 3V3 connection: 2592 x 1944 original (2,827,193 bytes), 1080 x 810 posting JPEG and owner-confirmed preview. The original exceeded the former 2.5 MiB limit. The hotspot was unavailable during this capture, so publication remains a separate check.

| State | One button on GPIO4 | Display |
| --- | --- | --- |
| Ready | Press to capture one 5 MP JPEG | Capture/tap/hold instructions |
| Capture/render in progress | Ignored; release before another action | Capture or rendering message |
| Reviewing | Short release advances filter; a fresh 1.5-second hold confirms the selected version | Filter name, index and monochrome image |
| Awaiting PC receipt | Fresh 1.5-second hold retransmits the same ID/files; short presses do nothing | Awaiting receipt |
| Saved on PC | Fresh press captures a new photo | Stored, posted, failed or paused as reported by PC |

Connect the normally-open button between GPIO4 and GND. The owner's physical placement connects GPIO4 -> button -> GPIO6, plus a separate jumper from GPIO6 to an actual GND pin. Firmware reserves GPIO6 as INPUT with no pull-up before other setup; it must never drive the grounded GPIO6 HIGH. GPIO6 without that ground jumper does not provide ground. The GPIO4 button input uses an internal pull-up and 35 ms debounce. GPIO5 is now reserved for the V919 success indicator. Capture fires on the debounced down edge; review short presses fire on release. A long press is recognized once, after 1.5 seconds from the debounced down edge, without first changing the filter. Release after a long press does not change the filter or capture another photo.

The initial capture hold cannot confirm its own photo. After processing, a stable release is required before another gesture. A receipt arriving during a retry hold cannot turn it into a new capture. Failed rendering never publishes the previous filter's JPEG; a short press retries that render. Discard/cancel is not yet implemented.

Every filter re-decodes the unchanged original at half resolution. A small central 4:3 crop is resized to **1080 x 810** and the preset is applied locally, then JPEG-encoded. This posting copy is intentionally below 4 MP; the **2592 x 1944 or 2592 x 1936 original** is preserved in the PC queue; standalone flash retains it until confirmed Instagram publication, then the [retention update](portable-setup.md#automatic-cleanup-after-publication-november-25) removes both local JPEGs. Full-resolution filtered masters and independently adjustable hue/saturation/contrast are not implemented. The [eleven presets](filters.md) include the November 25 stronger Rio, five new color looks and Edges. They are original looks, not proprietary filter reproductions. Edges borrows 194,400 bytes from the unused posting buffer before JPEG encoding, adding no fixed PSRAM allocation. The firmware logs filter-only duration and yields/feeds the watchdog during image passes.

The OLED's 72 x 54 letterboxed, dithered preview is generated by decoding the exact selected JPEG. It cannot show actual colors. Rendering/USB speed and visual quality on the physical screen have not been measured. Fixed image allocations now total **7,762,304 bytes (about 7.4 MiB)**: 3.5 MiB original JPEG, 1.5 MiB posting JPEG and a 1296 x 972 RGB565 work buffer. This leaves 626,304 bytes of the nominal 8 MiB PSRAM for other allocations; startup logs actual remaining PSRAM. The November 25 increase fixes valid approximately 2.8 MB camera images rejected by the former 2.5 MiB original limit. Sensor resolution and compression quality are unchanged. Larger originals still stop explicitly with `Camera JPEG too large`, and the serial log includes length/capacity; they are never truncated. No new original is accepted until the previous confirmed capture has been durably received by the PC (USB mode) or posted (standalone mode).

## Validation

```powershell
.\.venv\Scripts\python.exe -m unittest discover -s tests -v
# Native C++ tests also require MinGW g++ in PATH:
.\scripts\test-firmware.ps1
```

Ten Python tests use generated images and fake services: unconfirmed/corrupt transfers, durable restart, duplicate receipt, changed-content rejection, publishing only the posting copy, timeout replay, pending versus posted, provider failure, quota/auth pauses, account changes, receipt of all new filter names and fragmented serial transfer with acknowledgment only after commit. Native C++ tests exercise the shared controls/transforms and pinned codecs with both 5 MP dimensions: valid exports, eleven distinct filters, monochrome New York/Edges, unchanged originals, exact round-trip back to Original, single-button debounce, short/long boundary timing, one confirmation per hold, capture-hold suppression, processing release guards, retry/receipt transitions and millis rollover. Filter-specific tests cover tonal detail, stronger Rio, medium/large contours, fine-texture rejection and bounded workspace. The camera-size guard also checks the two observed rejected lengths and exact capacity boundaries. A deterministic noisy 2592 x 1944 JPEG (2,791,217 bytes with the pinned Pillow version) exercises the full filter/export path above the former 2.5 MiB limit. Native retention tests reject pending/failed/hosted-only or mismatched records, require durable publication proof, and inject failure at every deletion step to verify restart recovery and receipt-last ordering. Other captures remain untouched. Generated fixtures and optional sample contact sheets stay in ignored `build/`.

The ESP32-S3 N16R8 build passed on November 24: the single-button firmware fits the configured application and internal-RAM limits; see the local build output for the current byte counts. Read-only PostPeer and Cloudinary authentication also passed. The chronological results below end with successful capture and three USB/PC publications; the later [November 25 standalone publication](portable-setup.md#first-standalone-publication-november-25) passed too. Electrical power margin remains unmeasured.

### First flash: November 24, 2026

The owner confirmed wiring and requested flashing. Initial firmware source was commit `3e3ae16`; subsequent diagnostic builds preserve the specific failing capture/render stage on the OLED and report status, JPEG dimensions and codec errors over USB.

- Saved and SHA-256 checked the full 16,777,216-byte previous flash image at ignored `private/backups/esp32s3-before-20261124-214542.bin`. Backup manifests and logs also stay under `private/` because previous firmware may contain credentials.
- esptool 5.6.0 could not start its stub on this board. The Arduino core's bundled esptool 5.3.1 succeeded at 460800 baud for backup and writing. This observation does not establish the cause of the newer tool's failure.
- Wrote bootloader at 0x0, partition table at 0x8000, boot selection data at 0xe000 and application at 0x10000. All four segments passed device hash verification. No full-chip erase, padded merged-image write or FAT format was performed; the partition table was replaced.
- Startup reported `READY Mega sensor=0x85 PSRAM=8388608`. This is reached only after OLED I2C acknowledgment/driver initialization and allocation of all three PSRAM image buffers (about 6.4 MiB). The startup log does not identify which OLED address responded or establish visual image quality.
- The owner could read the OLED and the physical button triggered capture, but the first capture showed `Capture/render failed`. A more specific diagnostic build was flashed to identify the failing stage. Capture, filter preview and photo publication are not yet validated.
- Started the PC receiver with `--publish`; its initial queue was empty. Only a physical confirmation hold sends a photo for publication. No synthetic test fixture was uploaded.

### Capture failure and power diagnosis

The diagnostic firmware recorded `capture status=0 bytes=16777215` three times. `16777215` is 0xFFFFFF: all three FIFO size-register bytes were FF. No JPEG was read or decoded. This points to invalid camera communication, not a proven oversized image.

A diagnostic build explicitly initialized the vendor `lowPowerMode` flag, tried a conservative 1 MHz SPI clock, and logged sensor ID, status and FIFO registers before/after capture. Build and flash hash verification pass, but the subsequent application startup did not reach READY. A separate 115200-baud ROM log recorded 137 `BROWNOUT_RST` messages in four seconds. Brownout protection remains enabled; a software change has not been shown to fix capture.

The owner confirmed camera VCC is connected to 3V3 and that the board has a labeled 5V header. The requested test moves only camera VCC to 5V with USB unplugged, retaining OLED VCC at 3V3 and all signal/ground wiring. After reconnecting, the owner reported Starting camera. The actual camera supply voltage has not been measured. This removes camera load from the board's 3.3 V regulator, but the exact cause of the voltage drop and success of the change still need validation. The PC uploader is stopped during this test; no capture has entered its queue. A subsequent application log showed a watchdog timeout in `cameraBegin` -> `cameraWaitI2cIdle`, rather than a brownout reset. A 4-second passive ROM check showed no brownout messages; this limited observation does not prove the power margin.

The latest diagnostic build restores 8 MHz SPI and performs the vendor reset/idle sequence with a five-second deadline before validating the camera ID. It compiles, all four flashed segments pass hash verification, and a 25-second boot capture records `DIAG camera reset id=00 state=00 fifo=000000 lowPower=0` followed by `ERROR Camera SPI/power`. No READY or watchdog reset appears in that capture. This is a controlled initialization failure, not successful capture. The subsequent isolation and separate-supply tests below supersede this failed startup result.

Sources: [Arducam supply specification](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-5MP/), [Espressif brownout explanation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/fatal-errors.html#brownout).

### Connector and supply confirmation

The owner subsequently confirmed camera VCC on 5V, OLED VCC on 3V3, and reported every jumper checked against Arducam's B0401 connector image. That reference image orders the camera connector VCC/GND/SCK/MISO/MOSI/CS from left to right; the active firmware maps these to 5V/GND/GPIO12/GPIO13/GPIO11/GPIO10. `SPI.begin` takes SCK/MISO/MOSI/SS in that order, and the source uses exactly 12/13/11/10. Arducam's default ESP32 Node pin choices in the guide are different; use the explicit S3 mapping in [the wiring table](esp32-bringup.md#arducam-mega-six-wires-spi). The product illustration does not establish the owned unit's exact SKU or show its installed cable orientation.

A fresh boot check after this confirmation still reported reset ID/state/FIFO all 00 and Camera SPI/power. No firmware change or reflash was made for this pinout verification. The reported supply selections match the specification, but voltage at the camera, continuity, connector orientation and driver behavior are not independently verified.

### Independent SPI probe

[spi_probe.ino](../firmware/spi_probe/spi_probe.ino) is a temporary, register-only diagnostic. It uses the same camera GPIOs and keeps GPIO6 as an input, but excludes the Arducam library, photo buffers, capture commands, networking and publication. It checks output feedback on CS/MOSI/SCK, samples the MISO input with weak internal pull-up/down while CS is high, and compares hardware mode-0 SPI at 1 and 8 MHz with slow GPIO-generated SPI. It writes/restores the documented test register (0x00) and issues the documented reset command; these tests do not take a photo. The diagnostic ends with CS high and the clock low.

Build using the already-installed toolchain from the repository root:

```powershell
.\build\tools\arduino-cli.exe compile --jobs 4 --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=default' --config-file build/arduino-cli.yaml --build-path build/spi-probe firmware/spi_probe
```

The diagnostic build passed (353,289-byte sketch, 24,796-byte static RAM), its application-only flash at 0x10000 passed hash verification, and it completed the three bus tests on hardware. The production application binary remains preserved in ignored `build/firmware/`; its SHA-256 is checked before replacement/restoration. Restore the main camera application after diagnosis; the probe has no shutter or upload workflow.

With the owner-reported 5V camera supply and all camera wires attached, each of GPIO10/11/12 read back LOW when driven LOW and HIGH when driven HIGH at the MCU pads. MISO read 0 with both pull-up and pull-down. Hardware SPI started successfully, but ID/status/test-register reads were all 00 at both speeds and with GPIO-generated SPI. This reproduces the failure without the camera SDK or JPEG pipeline; MCU output feedback does not establish continuity to the camera.

The owner then disconnected only MISO from GPIO13 with USB unplugged and reconnected power. Both MISO checks now read pull-up=1, pull-down=0, demonstrating that the isolated ESP32 input responds. This locates the low level on the attached camera/cable path, without distinguishing intended camera drive, power, cable continuity or component failure. Reconnecting MISO and temporarily returning camera VCC to ESP32 3V3 prevented even this minimal diagnostic from starting: a reset-triggered 115200-baud ROM capture recorded 141 `BROWNOUT_RST` messages in four seconds. No SDK, photo buffers or capture commands were involved. The owner has no multimeter. The ESP32 USB device is downstream of a generic USB 2.0 hub (VID05E3/PID0610); this does not establish whether that hub is external or how it is powered. Logs remain under ignored `private/`.


### Separate STM32 USB supply

The owner then connected camera VCC to the owned USB-powered STM32 Nucleo's 5V output with common ground to the ESP32; SPI remained on GPIO10-13 and the OLED remained on ESP32 3V3. Camera VCC is separate from the ESP32 power outputs. Windows enumerated ST-LINK on COM10 and a `NOD_C031C6` mass-storage volume, supporting NUCLEO-C031C6 identification without confirming its printed marking. No firmware was written to the STM32.

Resetting the ESP32 without changing the diagnostic firmware now produced:

```text
PROBE MISO deselected pullup=1 pulldown=1
PROBE hardware 1MHz before=85/22 echo55=55 echoAA=aa after=85/22 ms=140
PROBE hardware 8MHz before=85/22 echo55=55 echoAA=aa after=85/22 ms=139
PROBE GPIO software SPI before=85/22 echo55=55 echoAA=aa after=85/22 ms=141
```

All three tests read sensor ID 0x85, idle state 0x22 and the correct test-register echoes. This establishes working bidirectional SPI with the separate supply. The change implicates the earlier power path, but does not distinguish regulator, USB cable/port/hub, connection resistance or an intermittent contact without measurements. Actual voltage/current remain unmeasured.

The preserved main application passed its local SHA-256 check, was restored at 0x10000, and passed device flash hash verification. Its boot log reported `DIAG camera boot id=85 state=22 fifo=000000 lowPower=0` and `READY Mega sensor=0x85 PSRAM=8388608`. The temporary probe is no longer installed. The PC receiver was restarted with `--publish` and an empty queue.

A physical shutter press then produced a **2592 x 1944 JPEG, 2,202,531 bytes**, successfully decoded on the ESP32. The 1080 x 810 posting JPEG decoded successfully as well: Original was 95,863 bytes and Rio 100,531 bytes, each followed by its `REVIEW` message. The owner confirms photo preview and filter cycling work. This validates an actual capture/render path, not just startup. Timing, visual color quality, repeated-capture stability and power margin are not measured; long-press transfer and publication remain untested. No image has been uploaded or published. Only an owner's fresh 1.5-second confirmation hold sends a photo to the running PC publisher.

For the NUCLEO-C031C6/MB1717, ST documents USB-powered 5V output on CN6 pin 5 or CN7 pin 18, default JP5 STLK [1-2], and a total 500 mA budget after successful enumeration. Match board labels, share grounds, and keep independent power outputs separate. This is reuse of an owned board for bench power, not a new portable-camera architecture. [ST UM2953, sections 6.5.1-6.5.2](https://www.st.com/resource/en/user_manual/um2953-stm32c0-nucleo64-board-mb1717-stmicroelectronics.pdf).


### Successful USB publication and standalone transition

After the separate-supply test, three physical confirmation holds completed USB receipt, Cloudinary upload and Instagram publication. The PC queue records three posted jobs with provider IDs and no errors; private photos and response records stay outside Git. The owner's later hardware photo shows Posted to Instagram on the OLED. The PC worker was stopped before the standalone firmware test; none of those existing posts are being replayed.

The owner now requests operation through an iPhone hotspot without a PC. See [portable setup](portable-setup.md) for direct HTTPS firmware, flash recovery, GPIO5 motor wiring, 5VIN isolation and battery requirements. This supersedes earlier statements that publication is untested, Wi-Fi is only proposed and all service credentials must remain on the PC.
