# Portable ESP32 camera

November 24, 2026: the owner requires operation without a computer. The selected transport is **ESP32 Wi-Fi through an iPhone Personal Hotspot**, calling Cloudinary and PostPeer directly. BLE alone does not provide this uploader with internet; a BLE relay would require separate phone software. Home Wi-Fi also works. Personal Hotspot normally uses the phone's mobile data and requires carrier support. Enable **Allow Others to Join** and **Maximize Compatibility** for the S3's 2.4 GHz Wi-Fi. [Apple hotspot setup](https://support.apple.com/en-ae/guide/iphone/-iph45447ca6/ios), [ESP32 Wi-Fi station mode](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/wifi.html).

The earlier USB prototype successfully published three owner-confirmed photos through the PC queue. The **first standalone publication passed November 25**, using the ESP32's Wi-Fi and the iPhone hotspot, with the Mac supplying only USB power and diagnostics. The owner confirmed `Posted to Instagram` on the OLED and the device reported no pending job. See the [publication record](#first-standalone-publication-november-25). Phone downloads, restart recovery and physical GPIO5 haptics still need tests; portable battery operation must not be inferred from this USB-powered network test.

## Current camera power: November 25

The owner removed the STM32 supply, identified **5VIN as an input**, moved camera VCC to a **different ESP32 3V3 pin**, and reports that the camera now works properly. The current connection is **camera VCC to that working 3V3 supply pin, camera GND to ESP32 GND**, with the existing SPI allocation. The STM32 is no longer part of the setup. Preserve this reported working connection; no IN-OUT solder modification is needed for it.

Earlier assistant wiring advice treated 5VIN as a USB-powered output; that was incorrect for the board's documented input-isolation arrangement. The V1.4 schematic below was visually inspected during Mac resumption and confirms D3's direction. The prior failing 3V3 connection and this successful alternative connection do not establish which earlier contact, cable or power condition caused the failure. No multimeter is available; exact pin position, voltage/current and simultaneous camera/Wi-Fi load margin remain unmeasured. Subsequent serial checks and an owner-confirmed capture/upload cycle passed on this connection, as recorded [below](#first-standalone-publication-november-25); this functional result does not measure supply margin.

## Why the ESP32 power pin did not run the camera

The owner's actual board photos show **5VIN**, dual USB-C, CH343 and an apparently open **IN-OUT** solder-jumper footprint, matching the YD-ESP32-S3 board layout. The manufacturer's V1.4 schematic puts **D3 between header J1 pin 21 and the internal 5 V rail**, conducting from the header into the board. This blocks USB power from feeding back out to that header unless the parallel IN-OUT link is closed. That is a concrete explanation consistent with the observed failure; the exact clone/revision and voltage remain unmeasured. The earlier advice incorrectly assumed this header supplied USB 5 V. The owner has no multimeter. [Manufacturer schematic](https://github.com/vcc-gnd/YD-ESP32-S3/blob/main/5-public-YD-ESP32-S3-Hardware%20info/YD-ESP32-S3-SCH-V1.4.pdf).

ESP32 3V3 produced brownout resets with the camera attached. The purported ESP32 5V connection produced zero register reads. Powering camera VCC from the separate STM32 USB 5V supply restored register communication, capture, filters and publication. This does not establish the camera's current draw or the ESP32 regulator rating. See the [bench evidence](bench-software.md#separate-stm32-usb-supply).

An alternative future portable supply can feed the camera and ESP32 from **the same regulated 5 V source in separate branches**, as shown below. The camera need not draw through an ESP32 power header. This is a proposed alternative to the owner's current working 3V3 connection, not an instruction to restore the STM32 supply.

```text
One regulated 5 V output ----+---- ESP32 5VIN
                            +---- Arducam VCC
Supply GND -----------------+---- ESP32 GND ---- camera GND
ESP32 3V3 ----------------------- OLED VCC
```

Do this with USB and batteries disconnected. When using external 5VIN power, disconnect the computer USB power connection and the STM camera supply; do not join independent supply outputs. Do not bridge unidentified solder pads. A USB-fed output modification is separate from feeding this pin as an input. [Board manufacturer's hardware files](https://github.com/vcc-gnd/YD-ESP32-S3/tree/main/5-public-YD-ESP32-S3-Hardware%20info).

## Existing batteries and missing power hardware

The owner has multiple **XMY 102050, 3.7 V, 1000 mAh, 3.7 Wh** batteries and connector-to-wire leads. Cell protection, chemistry/charge limits, maximum discharge current and connector polarity have not been independently verified. The numbers printed on the pack do not establish those limits. Use one cell for the prototype; do not wire loose packs in series or parallel.

The leads are only connections. A conventional single-cell 3.7 V LiPo reaches 4.2 V when charged: direct connection to ESP32 3V3 can overvoltage it, while direct connection to 5VIN is not a regulated 5 V supply. The board is not a verified LiPo charger. [Battery voltage](https://learn.adafruit.com/li-ion-and-lipoly-batteries/voltages), [protection requirements](https://learn.adafruit.com/li-ion-and-lipoly-batteries/protection-circuitry).

| Required function | Selection requirement |
| --- | --- |
| USB charger | For the exact single-cell chemistry/charge voltage; adjustable charge current no higher than the pack's specified limit |
| Protection | Undervoltage cutoff, overcharge, overcurrent/short-circuit protection; verify whether the pack already has it |
| Boost regulator | Regulated 5 V; target at least 1 A output capability for bench headroom, then measure actual combined load and transients |
| Power path/load sharing | Required if the camera should operate while charging; a basic charger board alone does not provide this or a 5 V boost |
| Switch, connections and enclosure | Correct battery polarity, strain relief, insulated conductors and protection of the pouch from puncture |

An integrated charger/protection/boost board can supply these functions, but its actual specifications must be checked; “TP4056 board” alone does not imply load sharing or 5 V output. A 5 V, 1 A load could require over 1.5 A from a low battery, so 1000 mAh capacity alone does not establish sufficient current capability. No module purchase or battery connection is authorized by a guessed rating. No new parts have been purchased.

The quickest power test uses the **already-owned USB power bank**, followed by a suitable 5 V breakout/distribution connection for the two branches above. Its connector, output rating and low-load cutoff remain to be checked. This avoids experimenting with raw cells before charging/protection hardware exists. As an illustration only, 3.7 Wh at 85% conversion efficiency and a measured average 2 W load would give about 1.6 hours; actual runtime, sleep current and wake behavior are unmeasured.

## V919 vibration module

The owner confirms a module marked **Vibration Motor V919** with **IN/VCC/GND**, not a bare two-wire motor. The V919 supplier lists a 3.3-5 V supply and separate digital/PWM input. Start at 3.3 V. Match labels, not header order. [V919 specification](https://sfelectronica.es/products/modulo-motor-vibracion).

| V919 label | ESP32 connection |
| --- | --- |
| IN | GPIO5 |
| VCC | 3V3 |
| GND | Common GND |

Disconnect both USB supplies before wiring. GPIO5 controls the module's driver; it does not power the motor winding. GPIO6 remains the grounded button junction and must stay INPUT. Firmware holds GPIO5 LOW and emits two 120 ms pulses only after a confirmed Instagram publication. Receiving a photo, uploading to Cloudinary, or an HTTP 202 is not success. The explicit USB command `HAPTIC_TEST` is a bench motor test and does not publish anything. Physical motor operation/current are not yet verified.

## Provision and operate

Keep real settings in ignored `.env`. Existing service credentials and the selected PostPeer account are reused. Set `WIFI_SSID` and `WIFI_PASSWORD`; `scripts/provision-device.py` generates `CAMERA_LOCAL_PASSWORD` if missing. `HAPTIC_ENABLED=false` disables the motor. Then, with the PC bridge stopped and the camera in Ready/Saved state:

```powershell
.\scripts\build-firmware.ps1
# Flash the built application using the established backup/hash-verification workflow.
.\.venv\Scripts\python.exe scripts/provision-device.py --port COM11
```

The provisioning script sends settings over physical USB without printing them; the firmware stores them in its NVS settings and restarts. Keys are absent from source/Git, but **NVS is not encrypted** on this prototype: physical flash access can recover them. The former PC-only credential restriction is superseded for this own-device standalone experiment. A hosted relay and device-specific credentials remain a future alternative. HTTPS uses the core's built-in trusted CA bundle, hostname validation and a synchronized clock; no insecure TLS or credential redirects are allowed.

After configuration, the ESP32 uses Wi-Fi automatically; the PC publisher is unnecessary and should remain stopped during standalone tests. Until provisioned, USB transfer remains available. A boot-time/read-only API check verifies PostPeer authentication, the selected Instagram integration and Cloudinary ping. USB power during this test does not mean the computer is performing the upload.

Controls remain: **press to capture, short release to cycle filters, fresh 1.5-second hold to confirm**. Confirmation stores the original, selected JPEG and job record before publishing. Only the selected JPEG is uploaded. One pending job blocks another capture until it posts; failures keep the files, and a fresh hold retries the same job. Account mismatches block upload. Authoritative provider failures require checking PostPeer; retries do not silently create a new post.

The existing 0x610000/0x9E0000 storage partition is used as LittleFS. Firmware initializes it only if every byte is erased; mount failure on a nonblank partition never triggers automatic formatting. **The November 25 retention change deletes the local original and selected JPEG only after confirmed Instagram publication.** Pending, failed and merely hosted photos stay saved. Older captures with valid posted receipts are reclaimed at startup and before saving another photo. See [implementation and installation status](#automatic-cleanup-after-publication-november-25). Posting retries reuse a persisted payload and idempotency key, and known post IDs are polled after restart. The provider documents nonexpiring project-scoped keys. [PostPeer idempotency](https://www.postpeer.dev/docs/posts/create-post).

After Wi-Fi connects, serial output reports a local `http://.../` address. Open it from the iPhone and sign in as **camera** using `CAMERA_LOCAL_PASSWORD` from `.env`. Downloads are available only while files remain on the camera; automatic cleanup does not wait for a download. The page uses HTTP on the trusted local hotspot, not a public internet endpoint; do not expose it through port forwarding. Its manual cleanup requires authentication, a form token and a valid posted receipt, and refuses the active pending capture. Internal flash holds only a few large photos; the owned 64 GB card is not connected. Reviews that have not been saved, including a confirmation rejected with `Storage full`, remain in RAM and are lost on power-off or firmware update.

## Validation and limits

The USB path has three successful publications recorded in the private PC queue. The first standalone publication also passed on November 25: a full 5 MP capture reached review, confirmation saved the original and selected Pixel JPEG, and direct Cloudinary/PostPeer publication completed through the hotspot. The owner confirmed the OLED's success message; device status returned to `pending=0`. No PC publisher ran. Native checks cover pending versus published/failed provider responses, stable retry payloads, controls, filters, JPEG bounds and camera configuration. The full offline suite and installed native-USB build pass; application-only flashing and preserved-region digest checks passed before the test.

The first Wi-Fi attempt had triggered a brownout, as retained in the historical handoff below. The successful test uses the owner's later ESP32 3V3 camera connection with STM32 removed; brownout protection remains enabled. Power-loss recovery with a queued photo, phone downloads, physical haptics, battery safety/rating, measured runtime, low-power sleep and BLE phone provisioning remain unvalidated. See the [latest physical results](#first-standalone-publication-november-25).

## MacBook handoff: November 25

This historical handoff records the state before moving computers; the [later 3V3 correction](#current-camera-power-november-25) supersedes its STM32 power instructions. At handoff, the requested direct-port/alternate-cable test had **not** been performed.

- The ESP32 currently has the standalone application, with hotspot and service settings saved in NVS. Those settings survive unplugging. Flash verification, camera startup and provisioning passed; Wi-Fi caused a recorded brownout before a successful API check. The latest source also adds `NETSTATUS` and disconnect-reason/storage diagnostics; that diagnostic-only follow-up was compiled but **not flashed** before handoff.
- Keep camera VCC on STM32 USB 5V, shared ground, OLED VCC on ESP32 3V3. Reconnect STM32 power before ESP32 power. The next useful test is ESP32 USB from the MacBook with a good cable, leaving the SPI wiring unchanged. Keep iPhone hotspot enabled with Maximize Compatibility. Do not disable brownout protection. No raw battery or IN-OUT solder modification has been tested.
- The Windows PC USB publisher is stopped. Three earlier confirmed photos are already posted; do not recreate/replay them as new jobs. Standalone photo upload, power-loss recovery, phone downloads and physical motor feedback remain unverified.
- `.env`, private photos/SQLite queue, flash backups and generated builds are ignored and will **not** arrive with `git pull`. Preserve/copy `.env` privately if needed for rebuilding or provisioning; do not commit it. The provisioned board does not need another copy of the credentials just to boot. The pre-change 16 MiB flash backup and the working USB-only application remain on the Windows machine under `private/`.
- Recreate the Python environment on macOS using `python3 -m venv .venv`, activate it, and install `requirements.txt`. Discover the serial port with `python -m serial.tools.list_ports`; use the actual `/dev/cu...` device instead of COM11. `scripts/provision-device.py --port ...` is cross-platform, but re-provisioning is not required unless settings change.
- `scripts/build-firmware.ps1` and `scripts/test-firmware.ps1` are still Windows-oriented; no macOS build was tested. Use the pinned Arduino CLI/core/library versions recorded in [bench software](bench-software.md), including ArduinoJson 7.4.3. The Arducam `void` SPI-wrapper compatibility patch is still needed; the Windows `cmd /c call` prelink workaround does not apply on macOS. Preserve the 16 MB/OPI PSRAM/3 MB application partition settings and the existing NVS/photo partition when flashing.

Resume by reading this record and the current board log, rather than treating the firmware build as proof of a completed portable camera.

## MacBook build validation: November 25

This first build-only checkpoint precedes the native-USB update below.

Pulled `a09ed16` into the clean Mac checkout. Added [build-firmware.py](../scripts/build-firmware.py) and [test-firmware.py](../scripts/test-firmware.py); see the [Mac commands](bench-software.md#macbook-setup). Python 3.14.7, Apple clang 21.0.0 and the pinned Arduino CLI/core/libraries were used on arm64. The build script verifies the CLI download digest, applies the existing Arducam compatibility patch locally and preserves the flash/PSRAM/partition options. It does not flash a device.

- Full standalone firmware build passed: **1,381,408 bytes** of the 3,145,728-byte application limit; **76,684 bytes** static internal RAM. Application SHA-256: `4dd42070d7cccf7af0297619ccb2af62c71b9e2d414304d7414a16182e219923`.
- All **nine Python queue tests** passed with fake services, plus the native publication and controls/codec tests. Both 2592 x 1944 and 2592 x 1936 synthetic originals produced the expected 1080 x 810 JPEGs, distinct presets and exact wrap back to Original.
- No flash/provision/publisher command was run. Windows private data and `.env` were absent on this Mac; device NVS and photo storage have not been changed. The rebuilt diagnostic application remains unflashed.
- The Mac enumerated an ESP32 native USB JTAG/serial device at `/dev/cu.usbmodem101` (VID:PID 303A:1001). This firmware has CDC-on-boot disabled and logs through UART0/CH343; use the board's UART USB connector for those logs. A native-USB enumeration alone does not establish camera supply or application startup.

## Native USB console validation: November 25

After the owner reconnected, the Mac again enumerated `303A:1001` native USB, not a CH343 bridge. Opening it initially produced only ROM boot output because the installed application used UART0. The manufacturer reference labels the right connector UART with the antenna up and connectors down, but that layout reference does not override the observed USB device identity. Added the [native console build option](bench-software.md#macbook-setup) to use the working connection.

- Native build passed with the same pinned dependencies: **1,369,588 bytes** application usage and **76,684 bytes** static internal RAM. The binary file is 1,369,744 bytes including image metadata; SHA-256 `982c930418db17428506052b06f8b4473bf3b6c56eefb16d8e23432ad4d20dd1`.
- Saved a complete **16,777,216-byte** flash backup and SHA-256 manifest under ignored `private/backups/`, with restricted file permissions. The 460800-baud attempt failed before reading; the 115200 attempt succeeded. Confirmed the existing partition table exactly matches the build.
- Wrote only the application at **0x10000**. Device digest checks passed for the application, the unchanged **0x000000-0x00FFFF** boot/partition/NVS/OTA-data region and the unchanged **0x310000-0xFFFFFF** second application/photo-storage/coredump region, before reboot. No credentials were re-provisioned and no photo partition was erased.
- Native application output now reports **Mega ID 0x85**, **8,388,608 bytes PSRAM**, and ready flash storage. `NETSTATUS` reports `configured=1 storage=1 pending=0`; saved provisioning was retained. The serial opening also produced a `USB_UART_CHIP_RESET` boot record, so this was not a reset-free observation.
- In the approximately 38-second check, no brownout appeared, but Wi-Fi remained disconnected: reason **201 (`NO_AP_FOUND`)**, interspersed with **36 (`STA_LEAVING`)** during reconnect activity. `wifi=6 clock=0`; no API authentication or standalone publication passed. Reason names were checked against the installed ESP32 core's ESP-IDF headers. Keep the phone's Personal Hotspot page open with Allow Others to Join and Maximize Compatibility enabled for the next check.
- No new photo was captured/published and no motor test was run. V919 remains unwired because the owner lacks jumpers. Camera VCC stays on the owner's working ESP32 3V3 connection; STM32 remains removed. This short startup observation does not measure supply margin under capture plus Wi-Fi load.

Private backup and serial logs stay outside Git. The PC publisher remains stopped. Hotspot connectivity subsequently passed as recorded below.

## Hotspot and service checks: November 25

After the owner enabled the iPhone hotspot, native USB `NETSTATUS` reported `configured=1 wifi=3 storage=1 pending=0 clock=1` and RSSI between -32 and -36 dBm in the initial samples. `NETCHECK` completed with **WiFi/API ready**. This means the ESP32 connected to Wi-Fi, synchronized its clock, authenticated to PostPeer, found the configured Instagram integration, and passed Cloudinary's authenticated ping. Existing device NVS settings were reused; no re-provisioning or firmware change was needed. The earlier `NO_AP_FOUND` condition no longer appeared in this check.

These were read-only service checks through the camera's own Wi-Fi; the Mac provided USB power and diagnostics, with no PC publisher running. They do not establish successful image upload or Instagram publication. The next test is a physical capture, filter review and fresh 1.5-second confirmation hold by the owner. The V919 remains disconnected. Private serial logs stay under ignored `private/diagnostics/`.

## Detailed-photo buffer fix: November 25

The owner's next two shutter presses reported successful camera status (`status=0`) and FIFO lengths **2,805,792** and **2,846,752 bytes**, then displayed `Camera length/status`. Both exceed the firmware's former **2,621,440-byte (2.5 MiB)** original allocation. The guard rejected them before any FIFO copy, render or queue submission. Wi-Fi remained connected with `pending=0`; this observed failure is a buffer limit, not an authentication failure or evidence of bad wiring.

Raised the original capacity to **3,670,016 bytes (3.5 MiB)**, retaining the exact full-resolution JPEG and existing sensor-quality setting. Shared buffer limits now include a compile-time PSRAM budget check, startup reports remaining PSRAM, and camera status/empty/oversize failures have distinct messages. The full offline suite passes, including both 5 MP dimensions and a deterministic **2,791,217-byte** noisy JPEG through every filter, preview and export. The observed failing lengths and capacity boundaries are covered too. These regression checks do not substitute for retesting the physical camera after the application update.

The native-USB build passes: 1,369,848 bytes application usage, 76,684 bytes static internal RAM; application SHA-256 `258ffa2896c1e3ae007552e0cd2c8623c6dcb421113fb9ad9043367e1733f6d4`.

The buffer fix is now installed at app0 (0x10000), after a new complete 16 MB private backup. Device digest verification passed for the new application and the unchanged boot/NVS/partition region plus second application/photo-storage region. After reboot, `configured=1 wifi=3 storage=1 pending=0 clock=1` and `WiFi/API ready` returned. Reaching configured standalone operation requires the image allocations and camera startup to have succeeded.

The first physical capture after this update reached JPEG parsing: 1,152,032 FIFO bytes, 1,151,889 JPEG bytes, but its header reported **1600 x 1200**, despite requesting `CAM_IMAGE_MODE_WQXGA2`. The firmware correctly refused this below-requirement frame with `JPEG dimensions`; nothing was queued or published. Investigate camera resolution configuration/first-frame behavior before changing the dimension guard. A second capture without uploading was requested to distinguish a first-frame transition from a persistent resolution error. This is a separate issue from the proven original-size limit.

## Reasserting capture configuration: November 25

The second capture also returned **1600 x 1200** (1,134,624 FIFO bytes, 1,134,309 JPEG bytes). The owner confirmed the repeated dimension error. The pinned Arducam 3.0 driver caches format/resolution before writing them and uses a single idle sample as completion; retries can skip those writes. This code inspection identifies a possible persistent configuration failure, not a measured proof of the camera's internal timing. [Vendor driver](https://github.com/ArduCAM/Arducam_Mega/blob/master/src/Arducam/ArducamCamera.c).

The application now reapplies JPEG format and 5 MP resolution before every capture, with a 10 ms command guard, 20 ms continuously idle status and a 3-second timeout for each wait. These are prototype guard values, not vendor-specified timing guarantees. Sensor 0x85 uses mode 0x0D; legacy 5 MP IDs 0x81/0x83 use 0x09, matching the pinned SDK. The SDK cache is updated only after the explicit sequence completes so `takePicture` proceeds straight to capture. Firmware logs the requested mode, configuration result/duration, module firmware metadata and actual JPEG dimensions. Write-only format/resolution registers are not treated as readable confirmation; the JPEG dimensions remain authoritative.

Native tests cover delayed busy assertion, repeated configuration, both mode mappings, timeouts, timer rollover and rejection of 1600 x 1200. The full offline suite, including the large JPEG regression, passes. The 5 MP dimension guard and 3.5 MiB buffer remain in place.

The native-USB build passes at 1,370,480 bytes application usage and 76,684 bytes static internal RAM; application SHA-256 `f4e37e75e35aff79f4e52391a3773d53cf899b56b4a95c1999347599d59afb77`. Before updating, the current application was preserved locally and verified on-device, and the existing backup's boot/NVS/partition/storage regions were verified unchanged. This reuses the complete backup without another full 16 MB read.

**Installed and physically validated:** application-only update and device digest checks passed, including the preserved regions. Startup reports 488,516 bytes free PSRAM after image allocations, Mega ID 0x85, and module firmware fields date 26/3/26, version 0x30. The next physical shutter press completed configuration in 91 ms, captured 2,827,296 FIFO bytes, and decoded a **2592 x 1944 original of 2,827,193 bytes**. The selected Original posting JPEG decoded as **1080 x 810, 92,637 bytes**, followed by `REVIEW Original`. The owner confirmed that the preview appears. This validates this full-resolution capture after the change; it does not prove the exact internal cause of the earlier missed setting or repeated-capture reliability.

The hotspot had become unavailable again (`NO_AP_FOUND`), while capture/render continued successfully offline. The photo remained in volatile review memory until the owner confirmed it for the publication test below. No reset or reflash interrupted that review; V919 remained disconnected.

## First standalone publication: November 25

The owner cycled through the filters, selected **Pixel**, and confirmed the photo with a fresh 1.5-second hold. The **2592 x 1944 original (2,827,193 bytes)** and exact selected **1080 x 810 Pixel JPEG (24,218 bytes)** were saved to internal flash. Only the Pixel JPEG went to Cloudinary and PostPeer; the original remained local. Firmware validates the saved files' hashes before upload. This is the first recorded standalone publication, following three earlier USB/PC publications.

Native USB diagnostics recorded `Photo saved: Waiting for hotspot`, `pending=1`, `Uploading photo...`, `Submitting post...`, then **`Posted to Instagram`** and **`configured=1 wifi=3 storage=1 pending=0 clock=1`**. The owner independently reported `Posted to Instagram` on the OLED. This verifies the device's completed provider-publication path and cleared queue, not a separate visual inspection of the Instagram feed. The initial hotspot interruption recovered without recreating the job.

The ESP32 performed the save and HTTPS upload through the iPhone hotspot; the Mac supplied USB power and diagnostic logging only, with no PC publisher running. Camera VCC stayed on the working ESP32 3V3 pin and STM32 stayed disconnected. No credentials were re-provisioned, no existing post was replayed, and no further firmware update was needed. Private logs and photographs remain outside Git.

A subsequent physical capture also decoded at **2592 x 1944 (2,793,898 bytes)** and reached `REVIEW Original` with a **1080 x 810, 94,783-byte** posting copy. This gives two successful full-resolution captures after the configuration fix, not a long-duration reliability measurement. That later capture is separate from the publication recorded above.

V919 remains unwired. Phone downloads, recovery across power loss, battery operation and low-power sleep still need physical validation. Do not erase/reset the device or replay completed jobs to repeat this test; protect any later photo still in review.

## Expanded filter set: November 25

The owner requested five additional color presets, a stronger Rio and an edge detector that suppresses fine detail. [Filter implementation and tests](filters.md) now cover Golden, Coast, Rose, Film, Dusk and Edges, with eleven total menu options. Every selection still starts from the original and needs a fresh confirmation hold to post. No hardware or credential changes are required.

The full offline suite, sanitizer checks and native-USB build pass. Public coffee/portrait comparison images were rendered through the actual firmware algorithms and inspected locally. The owner confirmed there was nothing unsaved before installation, and read-only device status reported configured storage with no pending job.

**Installed:** saved a fresh full 16 MiB flash backup, including photos written since the previous update, with a private SHA-256 manifest. The backup's application matched the prior working binary and its partition table matched the new build. A full on-device digest verification passed before writing only app0 at **0x10000**. The new **1,373,008-byte binary** matched SHA-256 `955722b05848f9dc3e03ae795a9c6be7cbb96da23f954bc1d0074b08b4c8ed2f`; on-device checks passed for that application and the unchanged **0x000000-0x00FFFF** and **0x310000-0xFFFFFF** regions, preserving boot metadata, NVS, and photo storage.

The first serial opening after esptool's reset was silent. Reopening with DTR false produced a `USB_UART_CHIP_RESET` and normal startup: Mega ID **0x85**, **8 MiB PSRAM**, **488,516 bytes free PSRAM** after image allocations, and **4,571,136 bytes free flash storage**. `NETSTATUS` reported **configured=1 storage=1 pending=0**. No wiring, credentials or storage format changed. The hotspot was unavailable (`NO_AP_FOUND`) during this startup check; publication was not attempted. Avoid resetting any later photo still in review.

The owner then took a photo and checked the menu/previews, reporting **“All appear, including Edges”** in response to the all-eleven-filter check. This confirms the new filters and `Edges 11/11` reach their previews on the physical camera without a reported error. It does not establish measured render timings, a new publication or the owner's assessment of the full-color JPEGs; the existing OLED is monochrome. No subsequent reset/reflash was performed, preserving any photo still in review.

## PostPeer response timeout and recovery: November 25

The owner subsequently reported `Upload waiting: PostPeer HTTP -11`, then confirmed the photo posted after a long wait. In the pinned ESP32 HTTP client, **-11 is a response read timeout**, not an HTTP status returned by PostPeer. The current request timeout is **20 seconds**; a service failure schedules another attempt after **30 seconds**, and a known pending post is polled approximately every **10 seconds** after each completed check. Network request time adds to these intervals. [ESP32 HTTP client error definitions](https://github.com/espressif/arduino-esp32/blob/4.0.0/libraries/HTTPClient/src/HTTPClient.h).

PostPeer documents that immediate publication can outlast a client's timeout. Replaying the saved request with the same project-scoped idempotency key returns the existing post; once its ID is known, the camera queries that post instead of creating another. This is the existing retry behavior, not a new firmware change. [PostPeer publication and idempotency](https://www.postpeer.dev/docs/posts/create-post).

Read-only native USB monitoring found `configured=1 wifi=3 storage=1 pending=1`, followed by repeated `Checking Instagram...` / `Instagram processing: Photo saved safely`, then **`Posted to Instagram`** and **`pending=0`**. This verifies a completed publication on the expanded-filter firmware and recovery after the reported timeout. The selected filter was not recorded by this diagnostic, and total latency/the initial timeout's exact network or server cause were not measured. No reset, firmware update, re-provisioning, manual POST or replacement capture was needed; only `NETSTATUS` was sent. Private diagnostics remain outside Git.

## Automatic cleanup after publication: November 25

The owner reported `Storage full / Download on phone` and then requested deleting photos once posted. The old firmware archived every completed original and posting JPEG in the roughly 9.9 MiB LittleFS partition; a few approximately 2.8 MB originals can fill it. The owned 64 GB card is not connected. This change supersedes indefinite camera-local original retention; the historical publication records above describe the earlier behavior.

The new firmware records confirmed Instagram publication durably, re-reads that receipt, removes the matching original/posting JPEGs and their temporary files, and removes the receipt last. A failure leaves the receipt for local retry after 30 seconds or restart, without creating another post. Cleanup also runs offline. Startup and the next save reclaim old archived photos only when their matching record contains a confirmed `posted` state and provider post ID. Pending, failed, Cloudinary-only, mismatched and unclassified files are not removed. Instagram posts, Cloudinary files and PC backups/queue archives are unchanged. The original remains byte-for-byte intact during filter review and upload retries.

`NETSTATUS` now reports used/total/free flash bytes. Cleanup logs report captures removed and bytes reclaimed. If storage still cannot hold an unsaved capture, the OLED reports `Storage full / Unposted photos kept`; it does not erase unposted files to make room.

**Validation:** the full offline suite passes, including failure injection at every unlink, receipt-last ordering, restart recovery, durable-proof rejection, pending/failed protection and the existing filter/control/publication regressions. AddressSanitizer and UndefinedBehaviorSanitizer pass for the retention checks. The native-USB build passes with **1,376,428 bytes application usage** and **76,700 bytes static internal RAM**. Application SHA-256: `d17095285552a4fcc0b4a6f63c7e14f1f010feaf447d771c10d83cbe87c8506e`.

**Preflight:** the device was queried without reset: `configured=1 wifi=3 storage=1 pending=0`. The photo rejected by the space check could still exist only in review RAM. The camera's local HTTP page was not reachable from this Mac, so existing posted files could not be removed through that route to save the current review. The owner then explicitly authorized discarding that unsaved photo and installing the update. No further discard permission is needed for that photo; protect any later review.

**Installed and verified:** saved a fresh full **16,777,216-byte** flash backup with restricted permissions and a private SHA-256 manifest. Its application matched the installed filter firmware and its partition table matched the new build. Full-backup device verification passed before writing the **1,376,576-byte** application at **0x10000**. Device checks passed for the new application and unchanged **0x000000-0x00FFFF** and **0x310000-0xFFFFFF** regions before reboot, preserving boot metadata, NVS and photo storage through the flash step.

On monitored startup, Mega **0x85**, **8 MiB PSRAM** and saved configuration initialized successfully. Automatic cleanup removed **3 posted captures**, reclaimed **8,417,280 bytes**, and left **10,346,496 bytes free** of **10,354,688 bytes total** (only **8,192 bytes used**). `NETSTATUS` reports `configured=1 storage=1 pending=0`, with `cleanup=0`; no deletion retry is pending. This physically validates cleanup of the older completed photos that filled the camera. The discarded review was never uploaded.

The hotspot was unavailable during this observation (`wifi=6`, disconnect reason 201 among the connection logs). No shutter or publication command was sent. A fresh capture/publication/cleanup cycle, power-interruption recovery and phone downloads remain separate physical checks. Existing Instagram posts and cloud-hosted JPEGs were not removed; private flash backups and diagnostics remain outside Git.
