# Linux reference camera parts list

**November 23 update:** active hardware is owned ESP32-S3 N16R8, Mega 5 MP and GME12864 OLED, with official publishing to Creator. See [setup](esp32-bringup.md) and [bom.csv](../bom.csv). These three Pi builds remain references in [bom-pi-reference.csv](../bom-pi-reference.csv); the former Nordic kit is in [bom-nordic-reference.csv](../bom-nordic-reference.csv). Reference totals do not estimate completion of the ESP32 build.

November 25 storage policy: the active ESP32 firmware now implements automatic removal of its original and posting JPEG after confirmed Instagram publication, including older completed captures. Pending/failed jobs stay saved; the PC archive is unchanged. Offline checks and the build pass; see [installation status](portable-setup.md#automatic-cleanup-after-publication-november-25). No hardware or reference BOM prices change.

November 25 portable validation: full 5 MP capture, Pixel review, flash save and direct Cloudinary/PostPeer publication through the iPhone hotspot passed, following three earlier USB/PC publications. The owner confirmed the OLED success message and the device reported an empty queue. The Mac supplied USB power and diagnostics only. Camera VCC uses the working ESP32 3V3 supply pin; STM32 is removed, and 5VIN remains an input. GPIO4 is the capture/filter/confirm button, GPIO6 its grounded INPUT junction, and GPIO5 is reserved for the still-unwired V919 module. Phone downloads and power-loss recovery are implemented but still need hardware tests. Owned XMY 102050 batteries need verified protection, charging and conversion circuitry; electrical load margin and sleep remain unmeasured. See the [publication record](portable-setup.md#first-standalone-publication-november-25).

Prices checked November 14, 2026, in USD; owned inventory updated November 15. **Budget** means the amount reserved in the total, rounded to whole dollars. A **listing** is a displayed vendor price, sometimes from an indexed page; it is not a checkout quote. An **allowance** covers a specified part or accessory without a confirmed current one-unit price. Shipping, tax, duties, software hosting, and paid printing services are excluded.

Your nRF7002 DK, STM32 Nucleo, DE10-Lite FPGA, OV2640 flat-ribbon camera, 64 GB SD card, power bank, wall charger, wires, soldering tools, and breakout boards are already owned. The [OV2640 assessment](owned-ov2640.md) records it as optional development hardware: it does not replace the CSI cameras in these Pi builds, so their totals are unchanged. Confirm the card fits microSD sockets and the bank supplies the required 5 V current; neither compatibility nor low-load operation is established yet. No replacement development kit is included. All three priced builds reuse the Nordic DK; the Nucleo and FPGA are not required for those configurations. The [DE10-Lite alternative](design.md#using-the-existing-de10-lite-fpga) is a separate development direction, with different camera and display requirements.

## A Budget camera

**$99 parts budget.** This is an 8 MP camera with local filters and a screen suitable for composition and reviewing a captured photo. SPI limits screen refresh; include a zoom view for checking focus. Do not expect a phone-like viewfinder.

| Part and purchase reference | Qty | Budget | Price evidence and selection |
| --- | ---: | ---: | --- |
| [Raspberry Pi Zero 2 W](https://www.pishop.us/product/raspberry-pi-zero-2-w/) | 1 | $25 | Listing $17.25; stock limited. Reserve $25. Buy **Zero 2 W**, not Zero W or Pico W. |
| [Waveshare IMX219 camera series](https://www.waveshare.com/product/raspberry-pi/boards-kits/imx219-160-camera.htm) | 1 | $20 | Family listing $13.99–25.99; allowance for **IMX219-77, normal color**, not 77IR. Lens included; confirm selected-variant price. |
| [Waveshare 3.5 inch RPi LCD G](https://www.waveshare.com/product/raspberry-pi/displays/3.5inch-rpi-lcd-g.htm) | 1 | $20 | Listing $15.99, **out of stock**. IPS ST7796S, 320 × 480 rotated to landscape. Reserve $20. |
| Existing 64 GB SD card | 1 | $0 | Already owned; confirm microSD form factor and filesystem. Do not erase existing data during planning. |
| Existing power bank | 1 | $0 | Already owned; model, output rating, capacity, and low-load cutoff behavior to be checked. |
| [Pi Zero camera adapter ribbon](https://www.adafruit.com/product/5211) | 1 | $4 | Listing $3.95. 22-pin 0.5 mm to 15-pin 1 mm; ordinary camera ribbon alone will not fit Zero. |
| Micro-USB OTG host adapter to USB-A female | 1 | $5 | Allowance, for connecting the Nordic DK to the Pi's data USB port. |
| USB power and data cable set | 1 set | $8 | Allowance: bank USB-C to Pi micro-USB power; USB-A to the DK's connector, data capable. |
| GPIO header and shutter/menu buttons | 1 set | $5 | Allowance; DK's existing buttons can be used during bring-up. |
| Enclosure material, standoffs, lens protection | 1 set | $12 | Allowance for a simple prototype; not a custom commercial case. |
| Existing wall charger | 1 | $0 | Already owned; confirm compatibility with the power bank. |
| Existing nRF7002 DK | 1 | $0 | USB virtual serial control, BLE work, and subsequent Nordic Wi-Fi experiments. |
| **Total** | | **$99** | |

Use the display's supplied cable connection to Pi GPIO rather than assuming its pogo pins mechanically fit the Zero. The [manufacturer wiki](https://www.waveshare.com/wiki/3.5inch_RPi_LCD_%28G%29) specifies 5 V power, 3.3 V logic, SPI wiring, and Raspberry Pi driver setup. Connect this screen to the Pi, not directly to the Nordic's 1.8 V pins.

If the G display remains unavailable, the [3.5 inch HDMI IPS screen](https://www.waveshare.com/3.5inch-HDMI-LCD.htm) is a documented substitute: reserve $36 plus $8 for a mini-HDMI cable. That raises A to **$123**. Touch is SPI on this substitute; display video uses HDMI.

## B Autofocus Linux prototype

**$150 parts budget.** Retains the small Zero 2 W but upgrades the parts that most affect everyday use: autofocus and a clearer display. The [Camera Module 3](https://www.raspberrypi.com/products/camera-module-3/) has a 12 MP IMX708 sensor and an integrated autofocus lens. Select standard visible-light, 75° diagonal FoV. The separate $15 sensor assembly is not a complete plug-in camera board.

| Part and purchase reference | Qty | Budget | Price evidence and selection |
| --- | ---: | ---: | --- |
| [Raspberry Pi Zero 2 W](https://www.pishop.us/product/raspberry-pi-zero-2-w/) | 1 | $25 | Listing $17.25, availability constraint as above. |
| [Camera Module 3 Standard](https://www.adafruit.com/product/5657) | 1 | $30 | Listing $29.25, shown in stock. Lens included. **Not NoIR**. |
| [Waveshare 3.5 inch 480 × 800 LCD](https://www.waveshare.com/3.5inch-480x800-LCD.htm) | 1 | $45 | Listing $44.99. IPS, HDMI, USB capacitive touch. Rotate to 800 × 480. |
| Existing 64 GB SD card | 1 | $0 | Already owned; confirm microSD form factor and filesystem. |
| Existing power bank | 1 | $0 | Already owned; model, output rating, capacity, and low-load cutoff behavior to be checked. |
| [Pi Zero camera adapter ribbon](https://www.adafruit.com/product/5211) | 1 | $4 | Listing $3.95. |
| Mini-HDMI to full-size HDMI cable | 1 | $8 | Allowance; Zero uses **mini**, not micro HDMI. |
| Micro-USB OTG adapter plus small USB 2 hub | 1 set | $10 | Allowance; shares the data port between screen touch and Nordic DK. |
| USB power and data cable set | 1 set | $8 | Allowance; Pi power, screen USB-C, and DK USB. Subtract bundled cables when ordering. |
| GPIO header and shutter/menu buttons | 1 set | $5 | Allowance. |
| Enclosure material and standoffs | 1 set | $15 | Allowance for prototype fabrication. |
| Existing wall charger | 1 | $0 | Already owned; confirm compatibility with the power bank. |
| Existing nRF7002 DK | 1 | $0 | Controller and radio development platform. |
| **Total** | | **$150** | |

Keep full-resolution still capture separate from the lower-resolution live preview. The Zero's 512 MB RAM is adequate for a deliberately bounded pipeline, but simultaneous full-resolution floating-point image copies can exhaust it. Preview refresh and shutter-to-ready time need measurement. Camera Module 3's sensor HDR output is at most 3 MP, so use normal still mode for the requirement of at least 4 MP.

## C Optics and processing prototype

**$323 parts budget.** A larger handheld development build, with more CPU/RAM and a lens you can replace. The HQ camera has no autofocus; this is useful for experimenting with optics and deliberate photography, while B is easier for quick snapshots.

| Part and purchase reference | Qty | Budget | Price evidence and selection |
| --- | ---: | ---: | --- |
| [Raspberry Pi 4 Model B 2 GB](https://www.pishop.us/product/raspberry-pi-4-model-b-2gb/) | 1 | $68 | Supplier category lists $67.50; some older product snapshots show $55. Reserve current higher amount. |
| [Raspberry Pi HQ Camera M12](https://www.pishop.us/product/raspberry-pi-hq-camera-m12/) | 1 | $50 | Listing $50, shown in stock. 12.3 MP IMX477. Select **M12 mount**. |
| [8 mm 12 MP M12 portrait lens](https://www.pishop.us/product/8mm-12mp-portrait-lens-for-raspberry-pi-hq-camera-m12/) | 1 | $31 | Listing $30.95. Manual focus; included separately because camera alone has no lens. |
| [Waveshare 4 inch HDMI LCD C](https://www.waveshare.com/4inch-HDMI-LCD-C.htm) | 1 | $67 | Listing $66.99. **Square** 720 × 720 IPS, USB touch; not the round 720 × 720 model. |
| Existing 64 GB SD card | 1 | $0 | Already owned; confirm microSD form factor and filesystem. |
| [Waveshare UPS HAT B](https://www.waveshare.com/product/ups-hat-b.htm) | 1 | $23 | Listing $22.99. 5 V regulator up to 5 A; battery holders and protection onboard. |
| [Samsung 30Q flat-top 18650 cells](https://www.18650batterystore.com/collections/samsung-18650-batteries/products/samsung-30q) | 2 | $14 | Listing $6.99 each. Matched new cells; 65 mm length fits the stated under-67 mm holder requirement. |
| Matching 8.4 V charger for UPS HAT B | 1 | $10 | Allowance for correct vendor charger option; subtract if included in selected US bundle. |
| Camera ribbon, 15-pin to 15-pin | 1 | $0 | Included with HQ camera; confirm package. |
| Micro-HDMI to full-size HDMI cable | 1 | $8 | Allowance; Pi 4 uses **micro** HDMI. |
| 5 V power distribution or powered USB hub | 1 | $15 | Allowance for screen/DK supply without exceeding Pi USB current budget; avoid upstream backfeeding. |
| USB data and power cable set | 1 set | $8 | Allowance; match selected power distribution and screen ports. |
| Shutter and menu buttons | 1 set | $3 | Allowance. |
| Enclosure material, spacers, lens cap | 1 set | $20 | Allowance for a ventilated prototype. |
| Pi 4 heatsink | 1 | $6 | Allowance; allow airflow around processor. |
| Existing nRF7002 DK | 1 | $0 | Controller and radio development platform. |
| **Total** | | **$323** | |

C keeps a $47 allowance for its distinct UPS, cells, and matched 8.4 V charger; an ordinary USB wall charger is not a substitute for that charger. If the owned bank can supply the complete Pi 4, screen, and DK load through an appropriate power arrangement, omitting that subsystem would reduce C to $276. Do not buy it until the power architecture is settled.

Use an M12 lens with the M12 camera. A C/CS lens will not screw into it. The 8 mm lens gives a tighter view than B's standard camera; do not assume a reseller's lens FoV, measured on another sensor, is the resulting FoV on IMX477. The [HQ camera specification](https://www.raspberrypi.com/products/raspberry-pi-high-quality-camera/) gives the actual sensor dimensions and mount choices.

The [UPS HAT B documentation](https://www.waveshare.com/wiki/UPS_HAT_%28B%29) describes its charging and power protection. Feed the Pi through the intended pogo connection and peripherals from the regulated 5 V output. The 8.4 V connection is the charger input, not a Pi power input. Use the holder, matching cells, and specified charger; do not solder directly to cells. Software must shut Linux down before battery cutoff.

## Availability and cheaper sourcing

| Source checked | Finding | Purchasing implication |
| --- | --- | --- |
| [Alibaba IMX219 sample listing](https://www.alibaba.com/product-detail/Raspberry-Pi-V2-V3-8MP-IMX219_1600465950186.html) | $31.50 sample; $28.50 at 5–99 units, $17.50 at 100–999, $10.35 at 1000+. Descriptive text mixes fixed-focus and autofocus claims. | Poor value for one prototype. Confirm exact lens, IR filter, board pinout, and Pi driver support before considering volume orders. |
| [Waveshare IMX219 family](https://www.waveshare.com/product/raspberry-pi/boards-kits/imx219-160-camera.htm) | Family range $13.99–25.99 with several different optics. | Useful budget source; select the normal-color 77 variant and confirm its one-unit quote. |
| [PiShop Zero 2 W](https://www.pishop.us/product/raspberry-pi-zero-2-w/) and [Adafruit Zero 2 W](https://www.adafruit.com/product/5291) | $17.25 and $19.05 advertised; checked stock information indicates shortages. | Do not treat the $15 manufacturer headline price as a buy-now price. |
| [Waveshare SPI screen G](https://www.waveshare.com/product/raspberry-pi/displays/3.5inch-rpi-lcd-g.htm) | $15.99 advertised, out of stock. | Wait or use the explicit HDMI substitute above. |
| [PiShop current boards](https://www.pishop.us/product-category/raspberry-pi/raspberry-pi-boards/current-pi-boards/) | Pi 4 2 GB listed at $67.50; price varies between cached product views. | Reserve $68 and confirm stock and selected RAM at checkout. |

If Zero stock prevents starting B, substitute the Pi 4, use the camera's included 15-pin ribbon, switch to a micro-HDMI cable, use C's power arrangement, add a heatsink, and remove the Zero OTG hub. Retaining B's enclosure and control allowance, **B becomes $247** before shipping and tax. This is the practical larger substitute; it preserves autofocus and the 800 × 480 display.

Several Waveshare pages refused direct fetching; their indexed listings and accessible vendor documentation supplied the listed prices and specifications. All figures remain order-time checks, particularly variant selectors and stock. Generic cables, cards, and enclosure materials are allowances rather than researched supplier quotes. Buy genuine storage and batteries; a cheap connector or button is easier to substitute than an undocumented camera module.

## Purchase order if choosing the Linux alternative

Only follow this sequence if choosing a Linux build after reviewing the wake/sleep tradeoff. Secure the processor, then buy the camera and correct ribbon. Prove capture and local filtering on a desk before finishing the battery enclosure. For B, follow with the HDMI IPS screen and USB adapter/hub. Add portable power and the DK control link after the imaging path works. The current totals already credit owned storage, bank, and charger as described above.

No flash, optical stabilization, optical zoom, waterproofing, or cellular modem is included. Away from a Wi-Fi network, uploading requires a phone hotspot or waiting until the next connection. The DK makes the first assembly substantially larger than a pocket camera; miniaturization belongs to the later PCB stage.
