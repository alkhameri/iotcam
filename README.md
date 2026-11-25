# Portable digital camera project

Build a Wi-Fi/BLE camera with at least 4 MP originals, local photo filters, preview, an automatic upload queue, quick shutter wake and low-power sleep, eventually on a custom PCB.

**Current prototype, November 24, 2026: ESP32-S3 N16R8 + owned Arducam Mega 5 MP + GME12864-11-12-13 V3.22 OLED.** The owner is using ESP32 instead of nRF7002 DK and has agreed to switch Instagram to Creator for official publishing. PostPeer is now the publishing provider because direct Meta developer verification is blocked. This supersedes the Nordic-first and personal-account-only plan.

Start with the [wiring and account setup guide](docs/esp32-bringup.md). [bom.csv](bom.csv) records the active hardware. The former $39 Nordic allowance is preserved in [bom-nordic-reference.csv](bom-nordic-reference.csv) and the [Nordic reference list](docs/nordic-parts-list.md); it is no longer the next shopping list.

## What exists

This repository contains design records, BOMs and a [PC uploader](docs/bench-software.md) with a durable local queue, Cloudinary uploads and PostPeer publishing/recovery. Matching ESP32 firmware implements capture/review/confirm, local posting-copy filters, OLED preview and USB transfer; software tests and the S3 N16R8 build pass. **Flashed November 24 after saving the previous 16 MiB flash image locally.** All four written segments passed verification. After failures on the ESP32 power path, moving camera VCC to the owned USB-powered STM32 Nucleo's 5V output restored camera communication. Grounds are shared; the boards' power outputs stay separate, and OLED VCC remains ESP32 3V3. The main camera application is restored and running, with Mega ID 0x85 and all image buffers allocated in 8 MB PSRAM. A 2592 x 1944 photo was captured and rendered, and the owner confirms preview and filter cycling work. The PC uploader is running; no photo has been published. Voltage/current and long-term power margin remain unmeasured. See the [separate-supply validation record](docs/bench-software.md#separate-stm32-usb-supply).

The display family uses four-pin SSD1306 I2C. It can show menus, upload status and a monochrome thumbnail, but cannot satisfy accurate color-filter preview. It has no SD socket; durable offline camera storage still needs implementation and possibly an SD interface. The exact carrier's regulator capacity needs checking.

## Current data path

~~~mermaid
flowchart LR
    CAM[Arducam Mega 5 MP] -->|SPI, 3.3 V signals| ESP[ESP32-S3 N16R8]
    ESP -->|I2C| OLED[SSD1306 status and monochrome thumbnail]
    ESP -->|USB after confirmation| PC[Computer: durable queue and publisher]
    PC --> HOST[Cloudinary: posting JPEG URL]
    PC -->|Publish and poll result| PP[PostPeer]
    HOST -->|Fetch posting JPEG| PP
    PP --> IG[Instagram Creator account]
~~~

The existing computer hosts the initial USB uploader and must remain awake and connected. Wi-Fi/BLE transport is still planned. Cloudinary hosts posting JPEGs; PostPeer provides publishing within the chosen plan's quota. No Pi is needed. The [setup guide](docs/esp32-bringup.md#account-setup-official-publishing-to-your-creator-account) covers connecting the Creator account through PostPeer and configuring Cloudinary. Both API credentials passed read-only authentication; the Creator integration is connected and its ID saved locally. Actual publication still needs validation.

The supplied credentials are saved in ignored .env; [.env.example](.env.example) contains placeholders only. PostPeer/Cloudinary credentials stay in the backend; the device will use Wi-Fi settings and a separate limited upload credential. Keep credentials, sessions, private photos and generated firmware out of Git.

## Features still to implement and validate

- Capture and retain originals above 4 MP; create a separate posting copy.
- Validate the implemented local Original/Rio/Paris/New York/Pixel presets and resizing on hardware. Independently adjustable saturation/contrast/hue and full-resolution filtered masters remain unfinished; proprietary filter matching is not claimed.
- Show capture/upload status on the OLED; accurate color review needs a suitable screen or host view.
- One button connects GPIO4 to GND: press to capture, then short-press to cycle Original/Rio/Paris/New York/Pixel with a monochrome preview; hold for 1.5 seconds to confirm upload. GPIO5 is unused. GPIO6 may serve as the button's ground junction when jumpered to real GND; firmware reserves it as an input. Release the capture press before reviewing.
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
| STM32 Nucleo and DE10-Lite | Owned alternatives; Nucleo marking unconfirmed |
| 64 GB SD card, bank, charger and tools | Owned; card form factor and bank electrical/low-load behavior unverified |

The [November 16 cart](docs/cart-review-2026-11-16.md), [IPS display selection](docs/display-options.md), [power review](docs/power-options.md) and [AliExpress sourcing](docs/aliexpress-sourcing.md) are historical Nordic records. Pending items are not assumed purchased. Reuse the owned Mega, ESP32 and OLED. Final battery circuitry, custom PCB and full-feature performance remain future work.
