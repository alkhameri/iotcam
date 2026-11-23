# Owned OV2640 camera assessment

**November 23 update:** active hardware is now [ESP32-S3 + Mega + GME12864 OLED, with Creator publishing](esp32-bringup.md). Nordic selections and purchasing status below are historical; pending cart items are not assumed owned. See [active BOM](../bom.csv).

The owner confirmed an **OV2640 camera on a flat ribbon cable**, rather than a separate board exposing SPI pins. Record it at **$0** as optional development hardware. The exact flex/module part number, connector pitch, contact orientation, pin assignment, fitted regulators and lens characteristics remain unknown. Ownership of an ESP32 camera carrier or an Arducam SPI/FIFO carrier has not been reported.

Source reviewed: the owner's local `~/Downloads/OV2640_FullDS_V2.2_Awin.pdf`, OmniVision OV2640 preliminary datasheet, **Version 2.2, February 23, 2007**, 47 PDF pages. The PDF describes the sensor chip, not the particular flex module. It remains outside the repository; page references below identify the evidence without copying the document into Git.

## What the datasheet establishes

| Finding | Evidence | Project implication |
| --- | --- | --- |
| Usable UXGA output is **1600 × 1200 = 1.92 MP**, commonly called 2 MP. The total sensor array is 1632 × 1232. | Pages 1–3 | Falls below the retained **4 MP minimum**. Upscaling cannot add captured detail. Image quality relative to the user's Kodak reference is still unmeasured. |
| The sensor has an 8/10-bit parallel video path with pixel-clock and frame/line timing signals; SCCB configures registers. | Block diagram on page 2; digital video port on page 6 | SCCB is the control path, not a serial image-download interface. A ribbon connector does not establish SPI or MIPI CSI compatibility. |
| JPEG/compressed output is supported. | Page 1 and `IMAGE_MODE` register 0xDA, bit 4, on page 19 | The camera can compress a frame, but the host still needs to capture the timed parallel byte stream. Compression does not supply an external SPI-readable frame buffer. |
| The image processor supports hue/saturation controls and scaling. | Pages 1 and 5 | Useful for basic effect experiments once capture works; does not establish exact Instagram preset matching or arbitrary local filter performance. |
| The chip specifies distinct core, analog and I/O supplies. | Page 1: core 1.3 V, analog 2.5–3.0 V, I/O 1.7–3.3 V | Do not infer that every ribbon supply pin can take 3.3 V, or that this particular module accepts the DK's 1.8 V directly. Identify the module's circuitry and pinout first. |

## Fit with the Nordic prototype

**Keep the planned 5 MP Arducam Mega path and the $39 remaining-parts allowance.** The owner now reports the Mega already purchased; verify its exact variant and do not buy another. The owned OV2640 neither meets the resolution requirement nor connects to the documented SPI camera pins as a substitute. The BOM now includes it as an optional owned item, not a required component.

This does not mean an OV2640 can never work with a Nordic host. A suitable capture bridge/controller with buffering could present the image over SPI, but selecting or building one is additional work and hardware. A passive ribbon-to-header adapter alone does not perform that conversion. The existing translator allocation is designed for the selected SPI camera, not all the parallel data, timing and SCCB signals of this module.

For comparison, the [Arducam Mini 2 MP](https://cdn.arducam.com/downloads/shields/ArduCAM_Mini_2MP_Camera_Shield_DS.pdf) explicitly adds a controller/frame buffer, exposes SPI for image transfer and uses I²C for sensor configuration. That is a different assembly from the owned flat-ribbon camera and from the selected Arducam Mega. Its pinout, driver and translation needs must not be substituted into the current plan without review.

## Useful ways to reuse it

- **ESP32 camera experiments:** a compatible ESP32/ESP32-S3 carrier with PSRAM can be a practical host. [Espressif's driver](https://github.com/espressif/esp32-camera) supports OV2640; its documented full-resolution use requires PSRAM. Match the actual module pinout, power and connector before selecting a carrier. This is an optional separate experiment, not a new purchase added to the Nordic BOM.
- **DE10-Lite capture exercises:** parallel camera input is a possible FPGA learning project. It needs the correct connector adapter, supplies, sensor clock, electrical interface and capture HDL before testing. No working design for this exact module has been established.

If trying either route later, first identify the flex/module marking and connector, establish its power/pin mapping, then prove low-resolution capture before adding preview, effects, storage and upload. No wiring, firmware or sensor measurements have been completed for the owned OV2640.
