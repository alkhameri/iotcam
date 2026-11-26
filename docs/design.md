# Linux camera reference design and shared feature plan

**November 23, 2026 update:** active hardware is ESP32-S3 N16R8 + Mega 5 MP + SSD1306 GME12864 OLED. The owner accepts Creator for official publishing. See [setup](esp32-bringup.md) and [bom.csv](../bom.csv). This document retains Linux/FPGA alternatives and shared requirements; its personal-account adapter is historical.

November 25 storage policy: the active ESP32 firmware now implements automatic removal of its original and posting JPEG after confirmed Instagram publication, including older completed captures. Pending/failed jobs stay saved; the PC archive is unchanged. Offline checks and the build pass; see [installation status](portable-setup.md#automatic-cleanup-after-publication-november-25). No hardware or reference BOM prices change.

## Processor roles

In the Linux alternative, the Pi handles imaging and the Nordic handles controls. The active ESP32 prototype implements local capture/filter review and direct HTTPS publication through an iPhone hotspot, with a flash queue and phone downloads. The first standalone publication passed November 25 after full 5 MP capture and Pixel review, following three earlier PC USB publications. Camera VCC uses the owner's working ESP32 3V3 supply pin; STM32 is removed. Phone downloads and power-loss recovery remain untested on hardware. The OLED remains monochrome; adjustable controls, full-resolution filtered masters, battery circuitry and low-power sleep remain unfinished. See the [publication record](portable-setup.md#first-standalone-publication-november-25) for current validation.

```mermaid
flowchart LR
    CAM[CSI camera] --> PI[Pi image processing]
    PI --> LCD[Processed preview]
    PI --> SD[Original and filtered JPEG on microSD]
    SD --> Q[Persistent upload queue]
    DK[nRF7002 DK buttons and BLE] <-->|USB virtual serial| PI
    Q --> WIFI[Pi Wi-Fi]
    WIFI --> IG[Experimental personal account uploader]
    Q --> PHONE[Phone handoff with manual publishing]
```

The initial USB connection uses the DK's documented virtual UART through its debugger. The application must implement a small message protocol; USB alone does not make the buttons control the camera. Use sequence numbers and acknowledgments for shutter events, filter selection, and status. The Zero needs an OTG host adapter; B also needs a hub for screen touch. Pi 4 has USB host ports.

**Do not connect Pi 3.3 V UART or display signals directly to Nordic GPIO.** The DK runs its nRF5340 GPIO at 1.8 V. USB avoids this interface problem. A later wired UART/SPI connection needs suitable directional 1.8 ↔ 3.3 V translation. [Nordic voltage explanation](https://devzone.nordicsemi.com/f/nordic-q-a/100241/nr7002dk-i2c-logic-level/428917), [DK interfaces](https://docs.nordicsemi.com/r/bundle/ug_nrf7002_dk/page/ug/nrf7002_dk/intro.html).

To exercise the nRF7002 Wi-Fi specifically, add a second stage: Pi sends the finished JPEG in bounded chunks over USB serial; Nordic streams it through HTTPS to an authenticated upload service. At 1 Mbaud, an illustrative 1 MB file already needs roughly 10 seconds at 8N1 before protocol overhead. Do not put live preview on that link. This server can run the personal-account adapter; its cost and maintenance are additional. The first version can run the adapter on the Pi and needs no cloud service.

## Image pipeline

Use Raspberry Pi OS with the supported libcamera/Picamera2 stack. All chosen cameras use the Pi's camera connector; a bare MIPI sensor cannot plug into an ordinary Nordic SPI header. [Raspberry Pi camera hardware documentation](https://www.raspberrypi.com/documentation/accessories/camera.html).

1. Expose and focus the camera; acquire a full-resolution still when the shutter fires.
2. Save an original JPEG and immutable capture ID before processing or uploading.
3. Apply orientation and the selected crop. Show that crop in preview.
4. Apply saturation, contrast, hue, and the chosen preset using a shared transform for preview and export.
5. Save a full-resolution filtered master when that mode is selected; produce the smaller posting copy separately.
6. Display the finished posting image and enqueue that exact file.

Use a low-resolution stream for interactive preview and bounded buffers for full-resolution export. Prefer compiled image operations over Python loops. A 12 MP RGB buffer is about 36 MB; a float32 RGB buffer is about 144 MB. Multiple copies matter on the Zero. A sensible target is a usable preview and a short wait after capture, with performance measured before committing to burst rates.

| Control | Proposed behavior |
| --- | --- |
| Saturation | Neutral at 1.0; allow desaturation through stronger color. |
| Contrast | A tone curve with highlight/shadow control. |
| Hue | Small signed hue rotation, independently adjustable. |
| Rio de Janeiro inspired | Initial artistic direction: stronger color and warm highlights. |
| Paris inspired | Initial artistic direction: gentler contrast and a warm neutral palette. |
| New York inspired | Initial artistic direction: contrasty monochrome. |
| Clean downscale | Resize with antialiasing to a chosen output size. |
| Pixel effect | Shrink to a low-resolution grid, then enlarge with nearest-neighbor sampling. |

These are proposed original looks, not reproductions of proprietary Instagram or Apple filters. Meta's publishing API does not apply Instagram filters, so the effect must already be in the exported image. [Meta media limitations](https://developers.facebook.com/documentation/instagram-platform/content-publishing).

Start with a JPEG/sRGB posting profile such as 1080 × 1080 or 1080 × 1350 and show the final framing. These are conservative design choices, not a claim that they are Instagram's only supported sizes. The at-least-4 MP requirement applies to the retained original/master; an intentionally downscaled posting copy can be smaller. Screen review uses the same rendered file, letterboxed rather than stretched, with a 1:1 crop zoom for focus. Cheap IPS panels are useful previews, not calibrated color references.

## Official publishing for the current prototype

The November 25 [filter expansion](filters.md) adds Golden, Coast, Rose, Film, Dusk and Edges to the existing review loop and strengthens Rio. The edge effect suppresses fine texture before extracting medium/large contours. All processing is local on the existing ESP32 hardware; unchanged originals and a separate reviewed posting JPEG remain the contract. These are original looks, not proprietary filter replicas. Installation and physical validation are recorded in [portable setup](portable-setup.md#expanded-filter-set-november-25).

The owner agreed November 23 to switch to Creator. November 24 selects PostPeer after direct Meta developer verification failed. Use [PostPeer and Cloudinary setup](esp32-bringup.md#account-setup-official-publishing-to-your-creator-account): capture -> local filter review -> long-press confirmation -> durable ESP32 flash queue -> Wi-Fi hotspot -> Cloudinary posting JPEG -> PostPeer publication; the PC queue remains a USB fallback. One button on GPIO4 to GND captures on the first press, cycles filters with wraparound on short releases, and confirms the selected version on a fresh 1.5-second hold. GPIO5 drives the V919 module; GPIO6 is reserved as an input for the button ground junction, with an external jumper to real GND. The initial capture hold cannot confirm its own photo. The OLED shows the chosen version in monochrome with its filter name, not a color-accurate preview. The standalone experiment provisions service keys into device NVS and preserves originals locally until confirmed publication, when the new retention policy removes both camera JPEGs; source/Git contain no keys. Three USB/PC publications and the first standalone Wi-Fi publication are tested; the latter used the Pixel posting copy and preserved its 5 MP original locally. Queue recovery requirements below still apply, but the private API is not selected.

### Close Friends: deferred November 25

The owner requested a distinct Close Friends gesture and a visible `CF` marker, then chose to defer the feature after the API check. The live [PostPeer OpenAPI schema](https://api.postpeer.dev/documentation/json) was inspected on November 25: `InstagramConfigurations` has no Close Friends/audience field and rejects additional properties. Meta's documented [image-container parameters](https://developers.facebook.com/documentation/instagram-platform/instagram-graph-api/reference/ig-user/media) also expose no Close Friends selector. This establishes no supported route in the current integration, not a claim about every unofficial service.

No CF gesture, indicator, queue mode or alternate login was added. Existing capture, filter and 1.5-second confirmation behavior remains in use. If this is revisited, triple-click to select the audience before a separate confirmation is the proposed interaction; a longer hold would overlap the existing 1.5-second publish threshold. Single filter taps would need a short recognition delay. A CF selection must never fall back to normal publication, and the badge must reflect an audience the publishing path can actually enforce. Manual phone sharing and an unofficial login service were discussed but neither was selected.

## Personal account publishing

**Historical alternative:** personal-account-only was withdrawn November 23. The following preserves the prior experiment; no personal-account login is requested now.

Keep personal-account support as an experimental adapter. [instagrapi's own documentation](https://github.com/subzeroid/instagrapi/blob/master/docs/index.md) describes password/2FA or session login and photo uploads. It is not Meta OAuth, and a successful initial upload does not establish long-term reliability. Session challenges can require the owner to intervene; account restrictions remain possible.

Set up the account through a private local interface on a phone/computer rather than typing a password on the camera. Store credentials/session data outside the repository with restricted access. The historical automatic mode enqueued each shutter capture; the active November 24 interaction requires a fresh long press after filter review. Show the selected account and clear states: queued, sending, posted, needs login, or failed.

Proposed queue behavior:

- Preserve original and processed files through power loss and loss of network.
- Retry temporary network failures with backoff; pause on authentication challenges or account restrictions.
- Record the returned post ID. If a request times out after it may have published, reconcile its outcome before retrying; local IDs alone cannot guarantee exactly-once remote posting.
- Let the user pause automatic posting and inspect pending photos. A phone handoff can recover the workflow when automatic posting is unavailable.

Buffer confirms that a personal account uses notification/manual publishing. Professional-account API publishing would be a different optional route if the account requirement changes later. It is not a prerequisite silently assumed by this design. [Buffer personal-account behavior](https://support.buffer.com/en-us/articles/scheduling-instagram-posts-reels-stories-and-notifications-3XA98S9Q5p).

Self-hosting on the camera has no required API subscription; paid providers and a cloud bridge are excluded from the hardware total. Reserve an estimated $5–10/month only if choosing a small hosted bridge. No hosted provider's personal-account publishing reliability or paid plan has been validated here.

## Power and portability

For A/B, the bank powers the Pi's dedicated power input, with screen/DK loads included in the 5 V budget. Check peripheral current and voltage drop during capture plus Wi-Fi transmission. Use a powered hub or separate regulated distribution if the selected peripherals exceed the available USB supply; do not connect multiple independent 5 V supplies together. A charging bank is not automatically an uninterrupted power supply, so shut down before changing its charging state unless that behavior is tested.

Your existing bank capacity is unknown. For an illustrative 37 Wh bank, the runtime estimate is `37 Wh × 0.8 / 5–8 W`, about **3.7–5.9 hours**. For C, two 3 Ah cells in series provide approximately `7.2 V × 3 Ah = 21.6 Wh`; at 80% usable energy and 7–12 W load, about **1.4–2.5 hours**. These are assumptions for sizing, not measured battery-life claims. The DK debugger, screen brightness, radio activity, and processing workload affect the result.

Use a software shutdown button and a visible safe-to-power-off state. A future embedded power circuit should monitor battery state and cut power only after Linux has shut down. The large development kit and prototype cabling determine first-build size; none of these lists promises a keychain-sized camera.

## Using the existing DE10-Lite FPGA

**The DE10-Lite is a capable platform for developing image-processing hardware. It is not selected for the current low-power camera experiment.** Owning the FPGA removes its purchase cost, but camera interfacing, storage, encoding, and display integration still determine the cost and effort of an FPGA build.

Terasic specifies a MAX 10 FPGA with 50,000 logic elements, 144 hardware multipliers, approximately 200 KB of internal block memory, and **64 MB external SDRAM**. The board exposes 3.3 V GPIO and analog VGA output. It is not the DE10-Nano with a hard ARM processor; it does not supply a ready-to-run Linux camera stack. [DE10-Lite specifications](https://www.terasic.com.tw/cgi-bin/page/archive.pl?Language=English&No=1021&PartNo=2), [Terasic board comparison](https://www.terasic.com.tw/cgi-bin/page/archive.pl?Keyword=DE10&Language=English&Method=Search).

The external memory provides more working space than the Nordic: two 5 MP RGB888 buffers take approximately 30 MB, which fits. Two 12 MP RGB888 buffers take approximately 72 MB, which does not. Full-frame buffers are not mandatory on either architecture; a streaming pipeline with line buffers avoids keeping every intermediate full frame. SDRAM control, arbitration, and bandwidth must be designed; available capacity alone does not establish a frame rate.

| Goal | Assessment |
| --- | --- |
| Saturation, contrast, hue, monochrome, tone curves | Good FPGA candidates using fixed-point color matrices and lookup tables. |
| Downscaling and pixel effects | Good streaming candidates; antialiased downscaling needs filtering as well as pixel selection. |
| Deterministic live preview | An FPGA can process pixels as they arrive; actual throughput depends on camera input, memory, timing closure, and display output. |
| Best photo quality with little development | Pi has the advantage of an established image pipeline. FPGA arithmetic alone does not improve focus, exposure, white balance, or sensor noise. |
| Quick wake and low standby power | Validate the Nordic camera path first; neither the FPGA board nor Pi has been measured against these goals. |
| Learning RTL and designing a custom image pipeline | DE10-Lite plus Nordic is the more relevant experiment. |

A possible architecture is `camera → FPGA image pipeline and SDRAM → display`, with the finished photo sent to the Nordic over a level-shifted link for Wi-Fi transfer. Personal-account publishing would still run in an experimental service on a laptop/server or Linux companion. The FPGA does not change Instagram account restrictions.

The main integration requirements are:

- **Camera:** the Pi Camera Module 3 cannot plug directly into the DE10-Lite. The board does not provide its CSI-2 connector/receiver path. Terasic's [D8M-GPIO](https://www.terasic.com.tw/cgi-bin/page/archive.pl?Language=Taiwan&No=1011&PartNo=2) supplies an 8 MP OV8865 camera and a MIPI-to-parallel bridge, advertised at **$120**. Terasic lists a [DE10-Lite D8M demonstration](https://www.terasic.com.tw/cgi-bin/page/archive.pl?CategoryNo=234&Language=English&No=1021&PartNo=4). This is a documented starting point, not a tested purchase recommendation; confirm availability and obtain the example before buying. Its Bayer output still requires image processing, and motorized focus control is not a complete autofocus algorithm. The older [D5M is phased out](https://www.terasic.com.tw/cgi-bin/page/archive.pl?Language=English&No=281&PartNo=5).
- **Encoding and storage:** a filtered RGB image needs JPEG encoding somewhere before posting. A sensor's JPEG of the original image cannot simply be reused after changing its pixels. Implementing or integrating JPEG, SD storage, and a filesystem adds significant work; initially let a host computer handle these steps.
- **Display:** the board's VGA connector cannot directly drive the HDMI panels in builds B/C. Use a VGA monitor for bench testing, then select an SPI/parallel panel or an appropriate display bridge. A direct panel needs FPGA timing/driver logic; USB touch adds its own host requirement.
- **Electrical interface:** DE10-Lite GPIO is 3.3 V; the Nordic DK GPIO is 1.8 V. Use suitable level translation for FPGA-to-Nordic signals and allocate camera, display, and radio-link pins together. Its USB-Blaster is a programming/debug interface, not the same USB virtual UART arrangement proposed for the Nordic-to-Pi link.
- **Power and size:** the FPGA board adds an approximately 97.5 × 80 mm board to the assembly. Measure power with the actual design and camera; neither the existing battery estimates nor a claim of lower power transfers to this build. [Board dimensions and supply](https://www.altera.com/partners/offering/po-2853/max-10-device-family-de10-lite-board).

Start FPGA development with test patterns or stored image tiles and compare its output against software reference filters. Then prove camera capture and VGA preview before integrating Nordic uploads or buying a portable display. Sending whole RGB frames from a Pi over a slow SPI link can erase the benefit of hardware acceleration, so an eventual live pipeline should receive camera pixels directly. Keep the FPGA as a development option until that interface and the desired learning scope justify a separate BOM.

The newly identified owned [OV2640 flat-ribbon camera](owned-ov2640.md) is a possible low-resolution FPGA capture exercise instead of purchasing another sensor solely for learning. This requires identifying its flex pinout, providing the proper rails/clock and implementing capture logic; it is not a tested direct connection to DE10-Lite. Its roughly 2 MP output does not meet the final camera's 4 MP minimum.

## Nordic only experiment and future PCB

The [Arducam Mega 5 MP autofocus SPI camera](https://www.arducam.com/arducam-new-5mp-mega-spi-autofocus-camera-module-for-any-mcu.html) was the **November 15 experiment candidate at $34.99**, excluded from the three Linux totals. Its [vendor documentation](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-5MP/) describes onboard buffering, JPEG output, and an 8 MHz SPI interface. It can enable capture and streamed upload without a full-frame buffer on the MCU. Voltage translation and a driver port still need checking. Arbitrary local full-resolution filters and processed preview remain benchmark requirements, not established capabilities of the complete proposed build.

For the Linux alternative, a [Compute Module 4](https://www.raspberrypi.com/products/compute-module-4/) carrier with camera/display connectors, charging, buttons, and a Nordic module is a practical transition. The historical Nordic direction instead starts from Nordic reference circuitry or modules, a smart camera connection, and switched peripheral power. Neither route establishes a completely module-free design. Raw Broadcom processor/DDR routing and Nordic RF circuitry are substantially more involved than an SOP breakout; the nRF5340 itself uses fine-pitch AQFN/WLCSP packages. See the [current PCB migration plan](low-power-architecture.md#can-it-become-our-own-pcb) and [Nordic package information](https://docs.nordicsemi.com/r/bundle/ps_nrf5340/page/chapters/ordering_info/doc/ordering_info.html).

Before final PCB selection, measure photo quality against the actual Kodak model, preview responsiveness, filter latency, upload recovery, maximum current, and battery runtime on the prototype.
