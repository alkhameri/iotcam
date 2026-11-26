# Fast wake, capture, upload, and sleep

**Current decision, November 23, 2026:** the owner is using **ESP32-S3 N16R8, Mega 5 MP and GME12864-11-12-13 OLED**, and accepts Creator for official Instagram publishing. See [setup](esp32-bringup.md) and [active BOM](../bom.csv). Chip/flash identification and read-only account authentication are tested. A PC queue/publisher is now implemented with simulated-service tests; USB bench firmware now implements capture/review/confirm and local posting-copy filters; startup, a 5 MP capture and filter previews are validated on hardware using the separate STM32 USB supply for the camera; the USB/PC path subsequently published three confirmed photos.

November 24 portable update: the owner requires operation without a PC, using an iPhone hotspot. The standalone firmware implements direct Cloudinary/PostPeer HTTPS uploads, saved originals and posting copies in internal flash, recovery with stable post IDs/keys, and a phone download page. Three owner-confirmed publications already passed through the earlier USB/PC path. GPIO4 remains the single capture/filter/confirm button, GPIO6 remains its grounded INPUT junction, and GPIO5 now controls the owned V919 vibration module. Camera power then came from the STM32 USB 5V supply; the photographed ESP32 pin is 5VIN, isolated from USB output by the matching board design. A shared regulated 5 V source is planned for portable power. Owned XMY 102050 3.7 V/1000 mAh batteries still need verified protection, charging and boost circuitry. See [portable setup and validation](portable-setup.md).

November 25 correction and validation: the owner removed STM32 and moved camera VCC to a working ESP32 **3V3 supply pin**. Keep that current connection; no IN-OUT bridge is required for it. Earlier advice treating 5VIN as an output was incorrect. Full 5 MP capture, Pixel review, flash save and direct Instagram publication through the hotspot passed on this connection, with the Mac supplying only USB power and diagnostics. The owner confirmed the OLED success message and the device reported an empty queue. Electrical load margin, battery operation and sleep remain unmeasured; see the [publication record](portable-setup.md#first-standalone-publication-november-25).

Current wireless path: camera SPI -> ESP32 flash queue -> Wi-Fi/iPhone hotspot -> Cloudinary -> PostPeer. USB/PC publishing remains a fallback. The OLED supplies monochrome thumbnails; the full-resolution original remains in local storage until publication. The [November 25 retention update](portable-setup.md#automatic-cleanup-after-publication-november-25) automatically removes both camera-local JPEGs after confirmed publication, retaining pending and failed jobs. Internal flash holds only a few captures; the 64 GB SD interface, quick wake and low standby power remain future work. Timing and power need measurement.

Use GPIO8/9 for OLED I2C and GPIO10-13 for SPI, with 3.3 V logic and verified power. Nordic's TI translators and 1.8 V rails are not part of this connection. The phone hotspot must provide internet for direct uploads; saved, hosted and published are separate states.

## Nordic reference architecture

The remaining Nordic-specific sections preserve the November 15-16 assessment. Its [$39 allowance](nordic-parts-list.md) and [archived CSV](../bom-nordic-reference.csv) are not the current shopping recommendation. Do not copy Nordic power modes or pins into ESP32 firmware. Historical personal-account constraints below are superseded by the Creator/API choice.

### November 16 direction

First validate the owned **nRF7002 DK with a buffered 5 MP SPI camera**. This tests the owner's preferred platform without committing to Linux boot time or a second application processor. Keep arbitrary local filters, an accurate processed-image preview, and at least 4 MP capture as requirements; the experiment has not yet demonstrated all of them.

If this path misses acceptable filter/preview latency, evaluate a camera-capable MCU with PSRAM before returning to a Pi. The existing Nucleo and DE10-Lite do not automatically solve the low-power portable design.

```mermaid
flowchart LR
    CAM[5 MP camera module with buffer and JPEG] -->|SPI with level translation| MCU[nRF5340 controller and BLE]
    MCU --> SD[SD originals and persistent queue]
    MCU --> LCD[SPI IPS preview]
    MCU <-->|DK radio connection| WIFI[nRF7002 Wi-Fi]
    WIFI -->|HTTPS image upload| SERVER[Durable upload service]
    SERVER --> IG[Experimental personal Instagram adapter]
    BTN[Shutter wake button] --> MCU
```

The server can run on a home computer or hosted machine. It need not be carried inside the camera. Camera-side filtering remains local; moving those filters to the server would change the offline preview requirement and is not an assumed shortcut.

## What the Nordic can and cannot establish yet

The DK contains **two chips**: nRF5340 runs the application and BLE; nRF7002 is the Wi-Fi companion. The nRF5340 application core has 512 KB RAM and runs at up to 128 MHz. Its documented peripherals do not include a native MIPI CSI/DVP camera input, an image signal processor, or a JPEG codec. External flash is storage, not additional general-purpose working RAM. [DK hardware](https://docs.nordicsemi.com/r/bundle/ug_nrf7002_dk/page/ug/nrf7002_dk/intro.html), [nRF5340 specification](https://docs.nordicsemi.com/r/bundle/ps_nrf5340/page/keyfeatures_html5.html).

**A 4 MP RGB888 frame requires about 12 MB, but that does not make 4 MP photography impossible on the Nordic.** A camera module can buffer and compress the frame, and the MCU can save or transmit the JPEG in small chunks. Tile/scanline processing can also avoid a full-frame allocation. The constraint is processing throughput, interfaces, and the combined memory budget, rather than resolution alone.

The [Arducam Mega 5 MP documentation](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-5MP/) describes an Arduchip FPGA controller, frame buffer, JPEG output, autofocus, 2592 × 1944 stills, and an 8 MHz SPI interface. At that SPI rate the theoretical payload ceiling is 1 MB/s: a hypothetical 1 MB JPEG needs at least one second of transfer; a 5 MP RGB565 frame needs about ten seconds before processing overhead. File size varies with image content and quality. These are transfer lower bounds, not measured shutter times.

| Feature | Nordic experiment |
| --- | --- |
| Capture, SD save, Wi-Fi transfer of a 5 MP JPEG | Plausible with bounded buffers and the smart camera module; driver, SD, and HTTPS integration still required. |
| Saturation and contrast | Camera SDK exposes controls; verify supported levels and results on the exact purchased revision. |
| Hue and Rio/Paris/New York inspired presets | Implement and benchmark the required transforms; the inspected SDK does not establish an arbitrary hue/LUT pipeline. |
| Downscaling and pixel effects | Decode/process in tiles or strips, then encode the posting file; memory savings do not remove CPU cost. |
| Preview | Start with low-resolution composition, then decode the actual completed posting JPEG for review. Do not present a differently filtered preview as the final image. |

The [vendor SDK](https://github.com/ArduCAM/Arducam_Mega/blob/main/src/Arducam/ArducamCamera.h) exposes saturation, contrast, image formats, and low-power controls. Those controls alone do not implement the requested preset library. Arbitrary edits to a compressed photo usually require decode, pixel processing, and re-encode; the camera's original JPEG cannot represent changed pixels.

A 480 × 320 RGB565 screen buffer alone uses 307,200 bytes. Budget the display in strips alongside JPEG work buffers, filesystem buffers, Wi-Fi/TLS, stacks, and the application. Lower-resolution interactive preview plus slower full-resolution still export is an option, subject to measured usability. Sensor-side effects may be baked into the captured file; preserving an unmodified original from the same exposure requires a different capture/processing path, not simply taking a second photograph.

## Wake and power behavior

Separate **wake-to-first-image**, **shutter-to-saved-photo**, and **shutter-to-confirmed-post**. Wi-Fi association, DHCP, TLS, autofocus/exposure, and Instagram response time can dominate different parts of the experience. No subsecond capture or posting promise is supported yet.

Proposed cycle:

1. Shutter button wakes the MCU. Restore settings, enable camera/display, and begin network connection in parallel where memory permits.
2. Capture without waiting for the internet. Save the image and recoverable queue entry, then finish the selected local transform and preview.
3. Send the exact posting file to the service with a capture ID and checksum. The service acknowledges only after durable storage.
4. On durable receipt, mark it **delivered to uploader**, shut down camera/backlight/radio, finish storage writes, and sleep. The server continues attempting Instagram publication.
5. If offline, retain **queued** status and sleep after a bounded attempt. Retry on a later wake; scheduled retries need an appropriate timer/wake design.

**Delivered is not posted.** If sleeping must occur only after Instagram confirms publication, the camera must remain awake waiting for that confirmation or obtain it on a later wake. Authentication challenges can prevent completion indefinitely; the design must preserve the photo and report that state. Personal-account automation remains experimental as described in the [publishing plan](design.md#personal-account-publishing).

Nordic System ON idle can retain execution state for a quick resume. System OFF powers down core functionality and wakes through a reset, so firmware must initialize again; this is still a much smaller startup problem than booting Linux. Use GPIO wake for the shutter. The nRF7002 and other peripherals need their own power management. Chip sleep figures do not describe the DK with debugger, LEDs, regulators, camera, and screen attached. [Nordic power modes](https://docs.nordicsemi.com/r/bundle/ps_nrf5340/page/chapters/pmu/doc/pmu.html).

The Pi can be kept running for faster access or powered down to save energy, then booted again. An optimized Linux image may improve boot time, but requires measurement. A Compute Module does not remove this tradeoff. Model-specific Pi shutdown controls also leave some board power paths active; do not apply Pi 4/5 EEPROM settings to a Zero 2 W. [Raspberry Pi boot/power documentation](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html#POWER_OFF_ON_HALT).

Use the owned bank and charger for bench work once their ratings are known. A bank that turns off at low load can defeat MCU sleep: after it removes power, the shutter cannot wake the unpowered MCU. Its model, output rating, capacity, and low-load behavior remain unknown. Do not add a wasteful keep-alive load as the default final solution.

The eventual battery circuit should provide a suitable protected cell, charging/power-path control, efficient regulators, and switched camera/display/SD rails. Prevent GPIO back-powering of disabled devices. Measure idle current and energy per capture/upload, including failed-network attempts. A hypothetical 10 µA at 3.7 V is 37 µW; even a 10-second, 1 W active cycle uses 10 J. This illustrates why both standby and active duration matter; neither value is a device measurement or battery-life estimate.

## Can it become our own PCB?

Yes, but distinguish a custom carrier using modules from a board integrating the individual chips.

| Prototype part | Practical custom-board path | Remaining dependency |
| --- | --- | --- |
| nRF7002 DK | nRF5340 + nRF7002 reference circuits, or suitable radio modules, with SWD and power measurement points | RF layout, antennas, decoupling, clocks, fine-pitch assembly, and radio coexistence need deliberate design. |
| Raspberry Pi | Compute Module on a custom carrier | The module retains processor/RAM and optional eMMC/radios. It is not equivalent to placing a readily documented bare Nordic MCU on the board. |
| Smart SPI camera | Connector for the complete camera/lens/controller module | Bare-sensor integration additionally needs the camera receiver, buffer, ISP/JPEG path. Do not assume the Arduchip hardware/bitstream can be reproduced from the host SDK. |
| SPI IPS display | Documented panel/controller and FPC connector, with controlled backlight supply | Confirm pinout, controller initialization, available supply rails, and signal voltages. HDMI driver boards are unnecessary for the MCU path. |
| SD socket on the selected display module | SD socket, supply, decoupling and interface protection/translation as needed | No separate SD breakout is required for the prototype. Confirm the owned card's form factor and filesystem support without erasing it. |
| Power bank | Battery connector, charging/power-path ICs, regulators, load switches | The owned bank is useful test equipment; its electronics are not the final low-standby power design. |

Raspberry Pi explicitly provides [Compute Module IO-board designs as carrier references](https://www.raspberrypi.com/documentation/computers/compute-module.html). That is the supported practical Pi route; a bare Broadcom-plus-DDR board is a substantially different sourcing and high-speed design project. Keeping a camera module or a radio module on a custom board is normal and can be the best first revision. A completely module-free board has not been established by this BOM.

The stock Nordic DK GPIO is 1.8 V. Confirm camera, display, and SD logic levels, provide suitable directional translation for push-pull SPI, and allocate pins/buses around onboard Wi-Fi and flash. Supplying a peripheral with 3.3 V does not make its signals safe for the DK. [Nordic GPIO voltage explanation](https://devzone.nordicsemi.com/f/nordic-q-a/100241/nr7002dk-i2c-logic-level/428917).

## Other owned hardware and fallback

The owner also has an **OV2640 camera on a flat ribbon cable**. The supplied sensor datasheet specifies 1600 × 1200 usable images and parallel video output, with SCCB register control and JPEG support. It is useful for a separate capture experiment with a compatible host, but does not meet the 4 MP requirement or directly replace the selected SPI module. The Mega is now purchased; keep the planned 5 MP camera and $39 remaining-parts allowance; see the [module assessment](owned-ov2640.md) before selecting an adapter or wiring it to either owned board.

The owner reported “stm nucleo c032c6 nd.” The likely match is [NUCLEO-C031C6](https://www.st.com/en/evaluation-tools/nucleo-c031c6.html), and the November 24 USB mass-storage label is `NOD_C031C6`; a later owner photo confirms NUCLEO-C031C6/MB1717. The board previously supplied camera VCC from its USB-fed 5V output during bench tests, without running camera firmware; it was removed from the setup November 25. Its [STM32C031C6](https://www.st.com/en/microcontrollers-microprocessors/stm32c031c6.html) is a 48 MHz Cortex-M0+ with 32 KB flash and 12 KB SRAM. It is useful for simple control experiments, not an upgrade over nRF5340 for this imaging workload. An STM32H7 would be a different, unowned board.

The DE10-Lite offers substantial parallel-processing potential and external SDRAM, but building camera input, encoding, storage, power control, and portable display support is a separate project. It is not selected for this fast-wake prototype; see the [FPGA assessment](design.md#using-the-existing-de10-lite-fpga).

On November 16 ESP32-S3 was an optional backup. **On November 23 the owner selected the owned ESP32-S3 N16R8 as the active prototype**; the following preserves the earlier fallback assessment. If local processing fails the Nordic benchmarks, first investigate an **ESP32-S3 with PSRAM using the already purchased SPI Mega**; do not buy a second camera by default. A separate raw OV5640/DVP route remains a possible redesign. The [S3-WROOM-2 family](https://documentation.espressif.com/esp32-s3-wroom-2_datasheet_en.html) offers Wi-Fi/BLE, camera/display interfaces and variants with up to 16 MB PSRAM. [Espressif's camera driver](https://github.com/espressif/esp32-camera) supports OV5640, but warns that RGB/YUV traffic and Wi-Fi can strain PSRAM throughput. The esp32-camera driver applies to the raw-sensor route, not the SPI Mega, which needs its own vendor driver. Prefer an 8 MB PSRAM variant for a new backup-board purchase; the screenshot selects N8R2 with 2 MB. See the [cart review](cart-review-2026-11-16.md). Neither route is a verified full-feature replacement. Nordic could remain a controller/radio if desired, but combining them would require an explicit transport and power design; it is not necessary merely to obtain Wi-Fi/BLE.

## Historical Nordic purchase plan and acceptance measurements

Use the [itemized Nordic prototype shopping list](nordic-parts-list.md) and [Nordic reference CSV](../bom-nordic-reference.csv), **$39 remaining before shipping/tax**, excluding the optional ESP32 backup. The owner has purchased the Mega; confirm it matches the planned Arducam New Mega 5 MP autofocus B040101. The remaining list selects the iPistBit MSP3525 3.5-inch IPS no-touch LCD with microSD socket, two TXU0304 and one TXU0104 translator ICs, adapters/passives, and a separate 3.3 V supply. The display uses 5 V VCC from the USB-C input, while the camera and translator B sides use regulated 3.3 V. The display item allowance is $9; its observed $9.12 shipping is extra. See the [display comparison](display-options.md). The list includes a proposed pin allocation checked against Nordic board definitions. Reuse owned storage and power where compatible. No Pi, HDMI display, CSI ribbon or separate SD breakout is required. This is an orderable experiment kit; the complete camera firmware, final portable battery circuit and performance remain to be validated.

Record these results before selecting the final processor or laying out a PCB:

- Cold startup and wake: first usable preview, autofocus/exposure stabilization, saved JPEG time.
- Full 5 MP capture and exact processed-preview correctness; compare sample photos with the actual Kodak model, not its megapixel count alone.
- Filter/export time, peak RAM, SD throughput, and UI responsiveness with Wi-Fi/TLS enabled.
- Complete-device sleep current, peak current, and energy per successful and failed upload.
- Durable queue recovery after interrupted power; distinguish backend receipt, publication confirmation, and login-required states.

Set numerical acceptance limits with actual usability measurements. Do not shrink capture below 4 MP or silently move required local filters online to make a benchmark pass.
