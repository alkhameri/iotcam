# Portable digital camera project

Build a camera with Wi-Fi, BLE, local photo filters, a useful preview screen, and an upload queue. **The current priority is quick wake, capture, automatic upload, and low-power sleep on a future custom PCB. First validate the owned nRF7002 DK with a buffered 5 MP SPI camera.** Arbitrary local filters and processed preview still need performance measurements before selecting the final processor.

Original BOM research: November 14, 2026. Architecture and inventory updated through November 16. Prices are USD purchasing budgets for one prototype, before shipping and tax. These are component selections and a proposed architecture; camera firmware and upload software have not been implemented or tested on hardware. Read the [current low-power decision](docs/low-power-architecture.md) before buying parts.

## Current shopping list: Nordic, no Pi

**Use the [Nordic parts list](docs/nordic-parts-list.md) and [bom.csv](bom.csv): $39 remaining before shipping/tax**, or $23 if the specified adapters, passives and USB cables are already owned. The display currently adds **$9.12 shipping**; other shipping/tax remains extra. The Mega camera is already purchased; its actual cost is not recorded. This allowance excludes the optional ESP32 backup and the cart's larger USB-C pack. See the [cart review](docs/cart-review-2026-11-16.md) before checkout. This is an experiment kit, not a tested complete camera.

It includes a 5 MP autofocus Arducam Mega, an iPistBit MSP3525 3.5 inch SPI IPS display with microSD socket, three directional voltage-translator ICs and their prototyping parts, and a 3.3 V peripheral supply. It reuses the Nordic DK, storage, bank, charger and tools where compatible. The list specifies exact models, purchase links, quantities, voltage domains and a proposed pin allocation. The [display comparison](docs/display-options.md) selects the **3.5inch IPS No Touch** variant, powered from 5 V with translated 3.3 V signals. The [AliExpress comparison](docs/aliexpress-sourcing.md) supplies cheaper adapter, USB-C and fixed 3.3 V buck sources and records exact variants, promotional prices, shipping and candidates that still need compatibility checks.

**There is no Raspberry Pi in the handheld MCU design.** A separate computer/server runs the experimental personal-account uploader; the existing development computer can host initial tests. Local filters and preview remain camera-side requirements to benchmark. The final battery/sleep circuit and custom PCB are deferred until those measurements. Do not also buy the Pi accessories below for this experiment.

The owned **OV2640 on a flat ribbon cable** is recorded at $0 as an optional development camera. Its 1600 × 1200 image is roughly 2 MP and its sensor interface is parallel, so it does not meet the retained 4 MP minimum or directly replace the buffered 5 MP SPI camera. The remaining parts allowance is $39; see the [datasheet assessment and reuse options](docs/owned-ov2640.md).

## Which build to choose

Ranked among the four costed builds for this owner's priorities: quick wake/sleep, eventual custom PCB, local filters and usable preview, with an interest in using the owned Nordic. This is an engineering recommendation, not a measured performance ranking.

1. **Nordic prototype — $39 remaining:** recommended first experiment. Reuses the preferred DK and investigates the MCU power architecture. The smart SPI camera makes buffered JPEG capture practical; arbitrary local filters and preview remain the largest technical uncertainty. Proceed only as a development project, not a guarantee that this processor will meet every final requirement. [Camera interface documentation](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-5MP/).
2. **Pi build B — $150:** strongest alternative if getting the complete photography/filter workflow working sooner matters most. Camera Module 3 provides autofocus and a supported libcamera imaging stack, with an 800 × 480 preview screen in this BOM. Linux startup and standby power still need work. Choose B first if schedule and implementation certainty outweigh MCU wake/sleep goals. [Camera Module 3 documentation](https://www.raspberrypi.com/products/camera-module-3/).
3. **Pi build A — $99:** choose for the lowest Linux parts budget. Its fixed-focus camera and lower-resolution SPI preview save $51 versus B, but compromise the everyday camera experience. It retains the Linux startup/power tradeoff.
4. **Pi build C — $323:** choose specifically for interchangeable optics and greater processing headroom. Its size, manual focus and larger power budget make it a weaker fit for this compact quick-snapshot project.

The DE10-Lite is a separate RTL/image-pipeline learning route, not a costed ready-to-order replacement. The likely C031C6 Nucleo is not an imaging upgrade. The owner confirmed the ESP32-S3 in the cart is an optional backup; Nordic remains primary. The full ESP32 alternative is not yet costed or wired. Keep the current Nordic BOM as the next purchase; none of these choices resolves the personal-account publishing uncertainty.

## Three Linux reference price points

These preserve the earlier Pi options for comparison. They are not validated fast-wake/sleep designs, and the MCU experiment has a different camera/display interface. Do not buy Pi-specific accessories for the Nordic experiment.

| Build | Parts budget | Camera | Preview screen | Main tradeoff |
| --- | ---: | --- | --- | --- |
| A Budget | **$99** | 8 MP IMX219, fixed focus | 3.5 inch IPS, 480 × 320, SPI | Lowest cost; slower preview and more display setup |
| B Autofocus Linux prototype | **$150** | 12 MP IMX708 Camera Module 3, autofocus | 3.5 inch IPS, 800 × 480, HDMI | Better everyday photography and preview; modest processing speed |
| C Optics and processing prototype | **$323** | 12.3 MP IMX477 HQ Camera M12 plus 8 mm lens | 4 inch IPS, 720 × 720, HDMI | More processing headroom and interchangeable lenses; manual focus and larger body |

Updated November 15: your 64 GB SD card, power bank, and wall charger are already owned. A/B reserve $0 for those items, subject to compatibility checks. C retains its separate UPS, cells, and matching 8.4 V charger pending verification of your bank. All builds reuse your Nordic DK at $0. Allow roughly $15–35 shipping for A/B and $25–45 for C, plus applicable tax. See the [Linux reference parts list](docs/parts-list.md) and [Pi reference CSV](bom-pi-reference.csv) for quantities, purchase links, price evidence, and exact variants.

**Availability affects the first two builds:** several Pi Zero 2 W suppliers currently show out of stock, and the budget SPI screen also shows out of stock. Budget allowances do not establish availability. The parts list includes substitution costs; secure the processor before ordering its accessories.

## Personal Instagram account requirement

You specified that the Instagram account must remain personal. **None of these builds can guarantee unattended posting through an official Instagram API under that constraint.** Meta documents publishing for professional accounts, and Buffer's personal-account support still requires finishing the post manually. Buying a third-party scheduling service does not automatically remove this restriction. [Meta publishing documentation](https://developers.facebook.com/documentation/instagram-platform/content-publishing), [Buffer account support](https://support.buffer.com/articles/connecting-your-instagram-account-to-buffer-n9Ad6veXsu).

An experimental uploader using [instagrapi](https://github.com/subzeroid/instagrapi) is technically plausible for your own account. Its maintainers describe private API automation as fragile. Login challenges, restrictions, and API changes can interrupt posting. The camera should save every photo locally and keep a recoverable queue. A phone handoff with manual publishing remains the fallback; it does not meet fully automatic posting.

## Why start with the Nordic now

Your nRF7002 DK combines the nRF7002 Wi-Fi companion with an nRF5340 host that supports BLE. Its application core has 512 KB RAM. A single 4 MP RGB888 image needs approximately **12 MB**, but a full-frame allocation is not required to capture or upload a JPEG: a smart camera can buffer/compress it, and Nordic can stream small chunks. Local decode/filter/re-encode, preview, and Wi-Fi/TLS must then fit the CPU and RAM budgets. [Nordic DK hardware](https://docs.nordicsemi.com/r/bundle/ug_nrf7002_dk/page/ug/nrf7002_dk/intro.html), [nRF5340 specification](https://docs.nordicsemi.com/r/bundle/ps_nrf5340/page/keyfeatures_html5.html).

The [Arducam Mega 5 MP autofocus camera](https://www.arducam.com/arducam-new-5mp-mega-spi-autofocus-camera-module-for-any-mcu.html) is the planned Nordic camera. The owner reports already purchasing an Arducam Mega; verify its exact 5 MP/autofocus variant before firmware bring-up. It now contributes $0 to remaining purchases, not $0 to project acquisition cost. Its controller and frame buffer make SPI capture practical. It does not by itself establish arbitrary hue/preset processing or a smooth preview. The new BOM supplies the display/storage interface and 1.8 ↔ 3.3 V translation; firmware integration and performance testing remain.

The personal-account uploader can run on a home/server machine, with the camera sending HTTPS images and sleeping after durable receipt. Receipt and successful Instagram publication are separate statuses. There is no need to carry a Pi solely to run the uploader.

Your Nucleo marking likely refers to **NUCLEO-C031C6**, pending confirmation; that 12 KB RAM MCU is not an imaging upgrade. The owned **DE10-Lite FPGA** remains useful for learning a hardware image pipeline, with substantially more integration work. See the [other-board assessment](docs/low-power-architecture.md#other-owned-hardware-and-fallback) and [FPGA comparison](docs/design.md#using-the-existing-de10-lite-fpga).

For the PCB, Nordic chips/modules can replace the DK. A Pi normally becomes a Compute Module on a custom carrier, retaining the module's processor and memory. The smart camera may also remain a module: its controller is not automatically reproducible from the host software. The [PCB migration table](docs/low-power-architecture.md#can-it-become-our-own-pcb) tracks these distinctions.

## Feature plan

- Capture original photos above 4 MP and preserve them on microSD.
- Apply saturation, contrast, and hue adjustments locally.
- Provide original presets inspired by Rio de Janeiro, Paris, and New York. Exact Instagram or Apple filter matching requires visual reference images and tuning.
- Offer clean resizing and deliberately pixelated downscale effects.
- Show the actual processed photo, crop, and upload status on the screen.
- Queue each capture automatically for the chosen posting route; continue taking pictures while offline.
- Wake from the shutter, bound connection attempts, and switch off inactive peripherals before sleeping.

The [low-power decision](docs/low-power-architecture.md) defines the current hardware experiment and measurements. The [earlier design notes](docs/design.md) retain the Linux/FPGA alternatives and shared filter/upload behavior. Megapixels alone do not establish that a prototype outperforms an unspecified Kodak camera; validate focus, low-light noise, and color with comparison shots.
