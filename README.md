# Portable digital camera project

Build a Wi-Fi/BLE camera with at least 4 MP originals, local photo filters, preview, an automatic upload queue, quick shutter wake and low-power sleep, eventually on a custom PCB.

**Current prototype, November 25, 2026: ESP32-S3 N16R8 + owned Arducam Mega 5 MP + GME12864-11-12-13 V3.22 OLED.** The owner is using ESP32 instead of nRF7002 DK and has agreed to switch Instagram to Creator for official publishing. PostPeer is now the publishing provider because direct Meta developer verification is blocked. This supersedes the Nordic-first and personal-account-only plan.

Start with the [wiring and account setup guide](docs/esp32-bringup.md). [bom.csv](bom.csv) records the active hardware. The former $39 Nordic allowance is preserved in [bom-nordic-reference.csv](bom-nordic-reference.csv) and the [Nordic reference list](docs/nordic-parts-list.md); it is no longer the next shopping list.

For the November 25 MacBook continuation, use the [Mac setup/build/test commands](docs/bench-software.md#macbook-setup) and the [native USB validation record](docs/portable-setup.md#native-usb-console-validation-november-25). Firmware and offline tests pass on Apple Silicon. The installed native-USB build preserves settings/photo storage. After buffer/configuration fixes, a **2592 x 1944 capture, filter review, flash save and direct Instagram publication through the iPhone hotspot passed**. The owner confirmed the OLED's `Posted to Instagram` message; the device reported an empty pending queue. See the [first standalone publication record](docs/portable-setup.md#first-standalone-publication-november-25).

## What exists

**November 25 storage update:** the owner wants camera-local photos deleted after confirmed Instagram publication. The new firmware removes both the original and posting JPEG, including older completed captures, while retaining pending/failed jobs. Installed and verified: startup reclaimed **3 posted captures**, leaving **10,346,496 bytes free**. Offline checks and the build pass; a new publication/cleanup cycle still needs a physical test. See [cleanup behavior and validation](docs/portable-setup.md#automatic-cleanup-after-publication-november-25). Cloud-hosted images and the PC archive are unchanged.

This repository contains design records, BOMs, ESP32 capture/filter firmware, and a PC uploader. **The first standalone publication passed on November 25, following three earlier USB/PC publications.** The [standalone version](docs/portable-setup.md) uses Wi-Fi to upload directly to Cloudinary/PostPeer and saves confirmed originals and posting copies in flash. Phone downloads, restart recovery and GPIO5 V919 feedback are implemented but still need physical tests; the motor remains disconnected. The successful capture/upload used the owner's working ESP32 3V3 camera supply, with STM32 removed and the Mac providing only USB power and diagnostics. The board's 5VIN is an input, not the USB-fed output assumed in earlier advice; see the [power correction](docs/portable-setup.md#current-camera-power-november-25). Electrical load margin, battery protection, charging, conversion and low-power behavior remain unverified.

The display family uses four-pin SSD1306 I2C. It can show menus, upload status and a monochrome thumbnail, but cannot satisfy accurate color-filter preview. It has no SD socket; larger offline storage needs a separate SD interface. The exact carrier's regulator capacity needs checking. Confirmed captures now have an internal flash queue; SD capacity remains a future addition.

## Current data path

~~~mermaid
flowchart LR
    CAM[Arducam Mega 5 MP] -->|SPI, 3.3 V signals| ESP[ESP32-S3 N16R8]
    ESP -->|I2C| OLED[SSD1306 status and monochrome thumbnail]
    ESP -->|Confirmation: save original and selected JPEG| FLASH[Internal flash queue until publication]
    FLASH -->|ESP32 Wi-Fi through phone hotspot| HOST[Cloudinary: posting JPEG URL]
    ESP -->|HTTPS: publish and poll| PP[PostPeer]
    HOST -->|Fetch posting JPEG| PP
    PP --> IG[Instagram Creator account]
    PP -->|Confirmed publication: delete local copies| FLASH
~~~

The standalone path requires an internet-connected Wi-Fi network, not a running PC. The iPhone hotspot supplies mobile-data internet. The USB uploader remains available when the device is unprovisioned; it needs an awake PC. Cloudinary hosts the selected JPEG and PostPeer publishes to the connected Creator account. See [portable provisioning](docs/portable-setup.md#provision-and-operate) and the [account setup guide](docs/esp32-bringup.md#account-setup-official-publishing-to-your-creator-account).

The supplied credentials are saved in ignored .env; [.env.example](.env.example) contains placeholders only. For the standalone own-device experiment, USB provisioning copies Wi-Fi and service credentials into ESP32 NVS, outside source/Git. NVS is not encrypted; a cloud relay with a limited device credential remains a future alternative. Keep credentials, sessions, private photos and generated firmware out of Git.

## Feature status and remaining validation

- A 2592 x 1944 original and separate 1080 x 810 Pixel posting copy passed capture, flash save and standalone publication. Only the posting copy uploads. The storage update retains both local files until confirmed publication, then deletes them.
- The [installed filter update](docs/filters.md) adds Golden, Coast, Rose, Film, Dusk and Edges, and strengthens Rio. Offline image tests, firmware build, flash verification and startup pass; the owner confirms all eleven menu options/previews appear, including Edges. Full-color review and measured device render timings remain separate checks. See [validation status](docs/portable-setup.md#expanded-filter-set-november-25). Independently adjustable saturation/contrast/hue and full-resolution filtered masters remain unfinished; proprietary filter matching is not claimed.
- Show capture/upload status on the OLED; accurate color review needs a suitable screen or host view.
- One button connects GPIO4 to GND: press to capture, then short-press to cycle the [eleven filters](docs/filters.md#order-and-appearance) with a monochrome preview; hold for 1.5 seconds to confirm upload. GPIO5 drives the V919 module's IN pin. GPIO6 may serve as the button's ground junction when jumpered to real GND; firmware reserves it as an input. Release the capture press before reviewing.
- Enqueue only confirmed photos, preserve them through offline periods and power loss, and recover without duplicate publication.
- Distinguish durable backend receipt from confirmed Instagram publication.
- Wake from a shutter, bound network attempts, manage peripheral power and measure complete-device sleep current.

The SPI camera buffers/compresses JPEGs for chunked transfer. Limited MCU RAM does not make JPEG capture impossible; filtering and preview need separate benchmarks. Even 8 MB PSRAM is smaller than a 2592 x 1944 RGB565 frame (10,077,696 bytes) before other allocations. No latency, runtime or photo-quality claim has been measured.

## Earlier designs and owned hardware

| Reference | Status |
| --- | --- |
| [Nordic architecture](docs/low-power-architecture.md) and [parts list](docs/nordic-parts-list.md) | Retained alternative: nRF7002 DK, IPS LCD and TI 1.8/3.3 V translation; not part of active ESP32 wiring |
| [Linux parts list](docs/parts-list.md) and [Pi BOM](bom-pi-reference.csv) | Historical A $99, B $150, C $323 before shipping/tax; not current recommendations |
| [Shared feature plan and Linux/FPGA assessment](docs/design.md) | Image-pipeline, queue and custom-PCB considerations |
| [OV2640 flat-ribbon camera](docs/owned-ov2640.md) | Owned, roughly 2 MP parallel sensor; unidentified connector/power, not a Mega replacement |
| STM32 NUCLEO-C031C6 and DE10-Lite | Nucleo model supported by USB label and owner photo; previous camera power source, now removed |
| XMY 102050 cells and V919 vibration module | Owned; battery protection/charger/boost still needed; GPIO5 reserved for module input |
| 64 GB SD card, bank, charger and tools | Owned; card form factor and bank electrical/low-load behavior unverified |

The [November 16 cart](docs/cart-review-2026-11-16.md), [IPS display selection](docs/display-options.md), [power review](docs/power-options.md) and [AliExpress sourcing](docs/aliexpress-sourcing.md) are historical Nordic records. Pending items are not assumed purchased. Reuse the owned Mega, ESP32 and OLED. Final battery circuitry, custom PCB and full-feature performance remain future work.
