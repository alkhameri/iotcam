# Portable digital camera project

Build a camera with Wi-Fi, BLE, local photo filters, a useful preview screen, and an upload queue. **Start with the approximately $150 build: Raspberry Pi Zero 2 W, Camera Module 3, a 3.5 inch 800 × 480 IPS screen, and the nRF7002 DK you already own.** The Pi handles imaging; the Nordic board provides an embedded controller to develop buttons, BLE provisioning, and Wi-Fi features.

Research date: November 14, 2026. Prices are USD purchasing budgets for one prototype, before shipping and tax. These are component selections and a proposed architecture; camera firmware and upload software have not been implemented or tested on hardware.

## Three price points

| Build | Parts budget | Camera | Preview screen | Main tradeoff |
| --- | ---: | --- | --- | --- |
| A Budget | **$99** | 8 MP IMX219, fixed focus | 3.5 inch IPS, 480 × 320, SPI | Lowest cost; slower preview and more display setup |
| B Recommended portable prototype | **$150** | 12 MP IMX708 Camera Module 3, autofocus | 3.5 inch IPS, 800 × 480, HDMI | Better everyday photography and preview; modest processing speed |
| C Optics and processing prototype | **$323** | 12.3 MP IMX477 HQ Camera M12 plus 8 mm lens | 4 inch IPS, 720 × 720, HDMI | More processing headroom and interchangeable lenses; manual focus and larger body |

Updated November 15: your 64 GB SD card, power bank, and wall charger are already owned. A/B reserve $0 for those items, subject to compatibility checks. C retains its separate UPS, cells, and matching 8.4 V charger pending verification of your bank. All builds reuse your Nordic DK at $0. Allow roughly $15–35 shipping for A/B and $25–45 for C, plus applicable tax. See the [itemized parts list](docs/parts-list.md) and [spreadsheet CSV](bom.csv) for quantities, purchase links, price evidence, and exact variants.

**Availability affects the first two builds:** several Pi Zero 2 W suppliers currently show out of stock, and the budget SPI screen also shows out of stock. Budget allowances do not establish availability. The parts list includes substitution costs; secure the processor before ordering its accessories.

## Personal Instagram account requirement

You specified that the Instagram account must remain personal. **None of these builds can guarantee unattended posting through an official Instagram API under that constraint.** Meta documents publishing for professional accounts, and Buffer's personal-account support still requires finishing the post manually. Buying a third-party scheduling service does not automatically remove this restriction. [Meta publishing documentation](https://developers.facebook.com/documentation/instagram-platform/content-publishing), [Buffer account support](https://support.buffer.com/articles/connecting-your-instagram-account-to-buffer-n9Ad6veXsu).

An experimental uploader using [instagrapi](https://github.com/subzeroid/instagrapi) is technically plausible for your own account. Its maintainers describe private API automation as fragile. Login challenges, restrictions, and API changes can interrupt posting. The camera should save every photo locally and keep a recoverable queue. A phone handoff with manual publishing remains the fallback; it does not meet fully automatic posting.

## Why use two processors

Your nRF7002 DK combines the nRF7002 Wi-Fi companion with an nRF5340 host that supports BLE. Its application core has 512 KB RAM. A single 4 MP RGB image needs approximately **12 MB** before working buffers. Streaming processing is possible in principle, but full photo editing and a responsive preview would make this a much harder Nordic-only project. [Nordic DK hardware](https://docs.nordicsemi.com/r/bundle/ug_nrf7002_dk/page/ug/nrf7002_dk/intro.html), [nRF5340 specification](https://docs.nordicsemi.com/r/bundle/ps_nrf5340/page/chapters/soc_overview/doc/soc_overview.html).

Use the DK as a real controller connected to the Pi through its USB virtual serial port. Initially the Pi supplies the photo upload connection. A later Nordic Wi-Fi transport can stream processed JPEGs to a small upload server. This requires custom firmware; the DK is not a ready-made USB Wi-Fi adapter.

The exact STM32 Nucleo model is unknown. An appropriate STM32H7 system with external RAM could be a different camera architecture, but an unspecified Nucleo is insufficient evidence to select its camera, display, or memory interfaces.

You also own a **DE10-Lite FPGA board**. Its external SDRAM makes an FPGA camera pipeline a credible alternative to the Pi for learning hardware image processing. It requires different camera/display integration and more development work. See the [FPGA comparison](docs/design.md#using-the-existing-de10-lite-fpga) before choosing that route; the three priced builds above remain the Linux-based options.

## Feature plan

- Capture original photos above 4 MP and preserve them on microSD.
- Apply saturation, contrast, and hue adjustments locally.
- Provide original presets inspired by Rio de Janeiro, Paris, and New York. Exact Instagram or Apple filter matching requires visual reference images and tuning.
- Offer clean resizing and deliberately pixelated downscale effects.
- Show the actual processed photo, crop, and upload status on the screen.
- Queue each capture automatically for the chosen posting route; continue taking pictures while offline.

The [design notes](docs/design.md) cover the image pipeline, Nordic integration, power, upload behavior, and a future custom PCB. Megapixels alone do not establish that a prototype outperforms an unspecified Kodak camera; validate focus, low-light noise, and color with comparison shots. Build B is the best starting point for that quality target.
