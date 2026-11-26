# Nordic camera prototype: reference parts list

**November 23 update:** use [ESP32-S3 wiring and Creator setup](esp32-bringup.md) and the [active BOM](../bom.csv). The $39 allowance and Nordic wiring below are retained references; do not buy these parts for ESP32/OLED. TI translation remains required if returning to Nordic.

November 25 storage policy: the active ESP32 firmware now implements automatic removal of its original and posting JPEG after confirmed Instagram publication, including older completed captures. Pending/failed jobs stay saved; the PC archive is unchanged. Offline checks and the build pass; see [installation status](portable-setup.md#automatic-cleanup-after-publication-november-25). No hardware or reference BOM prices change.

November 25 portable validation: full 5 MP capture, Pixel review, flash save and direct Cloudinary/PostPeer publication through the iPhone hotspot passed, following three earlier USB/PC publications. The owner confirmed the OLED success message and the device reported an empty queue. The Mac supplied USB power and diagnostics only. Camera VCC uses the working ESP32 3V3 supply pin; STM32 is removed, and 5VIN remains an input. GPIO4 is the capture/filter/confirm button, GPIO6 its grounded INPUT junction, and GPIO5 is reserved for the still-unwired V919 module. Phone downloads and power-loss recovery are implemented but still need hardware tests. Owned XMY 102050 batteries need verified protection, charging and conversion circuitry; electrical load margin and sleep remain unmeasured. See the [publication record](portable-setup.md#first-standalone-publication-november-25).

Reviewed November 15, 2026; camera ownership, cart and regulator updated November 16. **Historical November 16 selection; no longer the active shopping list.** The archived [bom-nordic-reference.csv](../bom-nordic-reference.csv) now contains these Nordic parts; the old three Pi builds are preserved in [bom-pi-reference.csv](../bom-pi-reference.csv) and the [Linux reference parts list](parts-list.md).

**Remaining parts allowance: $39 before shipping/tax** (the display currently adds **$9.12 shipping**), including allowances for adapters, passives, and USB cables you might already own. This is a bench-development kit for 5 MP capture, preview, storage, filtering experiments, and Wi-Fi transfer. Firmware still needs implementation, and full-resolution filter performance and personal-account Instagram publication are unproven. The Arducam Mega is already purchased; this allowance excludes the optional ESP32 backup and the ten-pack USB-C upgrade in the [cart review](cart-review-2026-11-16.md). It is not a completed portable camera or a final low-power PCB BOM.

In this reference design, the camera would send photos through Nordic Wi-Fi to an uploader running on a computer/server. Use the existing development computer for initial tests; it must remain awake and reachable. A home Pi could optionally host that service, but purchasing one is unnecessary. Away from home, the camera needs internet access and a reachable service; a laptop that is asleep or unreachable will not publish the queued images. The former personal-account adapter is superseded by the November 23 Creator/API choice.

## Historical component selection

USD budgets are rounded allowances, not checkout quotes. Some prices/availability came from indexed supplier pages; verify the exact SKU and stock at checkout. The owner has purchased the Mega camera; the displayed AliExpress cart is still pending. The [AliExpress sourcing review](aliexpress-sourcing.md) selects cheaper adapter PCBs and a USB-C breakout, with direct links and exact variants below. The [display review](display-options.md) selects iPistBit MSP3525 from AliExpress; do not order another camera; translator ICs retain their explicit TI part numbers. AliExpress new-shopper prices are not assumed to apply to every item in one order.

| Item and purchase link | Qty to order | Budget | Selection / evidence |
| --- | ---: | ---: | --- |
| Arducam Mega SPI camera — already purchased | **0 to buy** | **$0 remaining** | Owner confirmed November 16. Planned model is 5 MP autofocus B040101; exact purchased variant and actual price were not supplied. Confirm the label before wiring/firmware; do not buy twice. |
| [iPistBit 3.5-inch IPS SPI LCD, MSP3525](https://www.aliexpress.us/item/3256805809616969.html) | 1 | $9 | Select **3.5inch IPS No Touch**. Observed **$8.85 + $9.12 shipping = $17.97** before tax. ST7796 family, 320 × 480 IPS, microSD socket, 14-pin 2.54 mm header. Supply VCC with **5 V**; use the existing TI translators for signals. Do not select the default 2.8-inch variant. |
| [TI TXU0304PWR, DigiKey cut tape](https://www.digikey.com/en/products/detail/texas-instruments/TXU0304PWR/14641567) | 2 ICs | $4 | Indexed one-unit price $1.05 each, shown in stock. Three forward channels and one return channel; one IC for camera SPI, one for display/SD SPI. Select **PWR / TSSOP-14**, cut tape, not a full reel or QFN package. |
| [TI TXU0104PWR, DigiKey cut tape](https://www.digikey.com/en/products/detail/texas-instruments/TXU0104PWR/14641439) | 1 IC | $2 | Indexed one-unit price $1.05, shown in stock. Four forward channels for display CS, data/command, reset and backlight control. Same TSSOP-14 package. |
| [AliExpress SOP14/TSSOP14 adapter ten-pack](https://www.aliexpress.us/item/3256804594100167.html) | 1 pack, if needed | $2 | Page showed $1.09 new-shopper offer, $1.68 crossed reference, free shipping. Budget is an allowance, not a confirmed returning-customer quote. Photo shows 14 pins and **0.65 mm** / 1.27 mm sides; use the 0.65 mm side. Three adapters used; headers separate. Skip if owned. [Adafruit 1210 fallback](https://www.adafruit.com/product/1210) adds $3 to the allowance. |
| Translator passives and 2.54 mm headers | 1 set, if needed | $6 | Allowance: at least six 100 nF ceramic bypass capacitors, two 10 µF capacitors rated ≥6.3 V, six 10 kΩ resistors, three 40-pin male header strips. Reuse matching stock. Includes spare pull resistors; do not install arbitrary pull-ups on data lines. |
| [AliExpress MP1584EN assembled fixed-output buck module](https://www.aliexpress.us/item/3256811841882528.html) | 1 | $6 | Select **Black 3.3V**. Observed $1.09 limited promotion, $5.22 crossed reference, free shipping; returning-customer price unverified. Fixed 3.3 V output from 5 V USB input for camera/TI supplies. Components assembled; solder only wires/headers. Measure output before connection. See [power review](power-options.md); SparkFun AP63203 remains a fallback adding $2. |
| [AliExpress USB-C breakout with two 5.1 kΩ CC pull-downs](https://www.aliexpress.us/item/3256806808082811.html) | 1 board | $2 | Select **blue 1pcs**; the page initially selected six boards. One-board page showed $1.09 new-shopper offer, $1.59 crossed reference, free shipping. Photo shows two resistors marked 512 and VBUS/GND pads. Check each CC pin has its own ≈5.1 kΩ path to GND on receipt. Use VBUS/GND to feed the buck; not a PD trigger or charger. [Adafruit 4090 fallback](https://www.adafruit.com/product/4090) adds $1 to the allowance. |
| USB cable allowance | 1 set, if needed | $8 | Data cable fitting the owned DK's USB connector, plus a cable from the bank/charger to the USB-C breakout. Confirm the DK revision/connector and bank's output connector before selecting cables. Reuse owned cables; use owned short jumpers for the display header; the included FPC cable is unnecessary for this prototype. |
| **Remaining total reserved** | | **$39** | Shipping, tax, hosting and optional future hardware excluded. |

If the adapter pack, passives and USB cables are already covered, subtract $16: **$23**. Do not buy spares merely to meet the budget. Standard passives are appropriate low-cost marketplace purchases; match capacitance, resistor value, package and header pitch. Price evidence: [display comparison](display-options.md), [regulator review](power-options.md).

The selected display has **no touch hardware; the initial UI uses the DK's two buttons**. Adding touch later requires a different display variant, bidirectional I²C translation and integration. No separate SD breakout, external Wi-Fi/BLE board, programmer, lens, HDMI cable, Pi CSI ribbon, or replacement SD card is needed for this bench kit. The owned SD card must physically be microSD to use the display socket; if it is full-size SD, resolve that before ordering a replacement.

## Exact breakout boards for the TI chips

Order **one [AliExpress ten-pack of SOP14/SSOP14/TSSOP14-to-DIP adapters](https://www.aliexpress.us/item/3256804594100167.html)**, using the **14-pin, 0.65 mm-pitch side**. Both **TXU0304PWR** and **TXU0104PWR** use this footprint: two boards for the former and one for the latter, **three identical adapters total**. The 1.27 mm side is for a different package; do not use it for these chips. If your existing adapters have the matching TSSOP-14 footprint, reuse them.

These are empty PCBs: solder one IC and two seven-pin lengths of **2.54 mm male header** to each board (42 header pins total). Add the supply bypass capacitors described below. The listing was rechecked November 15: $1.09 new-shopper offer and $1.68 crossed reference for ten boards; the BOM reserves $2, subject to checkout pricing. [Adafruit 1210](https://www.adafruit.com/product/1210) is an alternative six-pack at $4.95 before shipping/tax, also without headers.

The owner declined the $21-each assembled Pmod boards; they are excluded from this shopping list. The [archived alternative](assembled-translators.md) records that decision.

## Reuse what is already owned

| Owned item | Role / remaining check |
| --- | --- |
| Arducam Mega SPI camera | Already purchased; check received SKU against planned 5 MP autofocus B040101. Acquisition cost unreported. |
| nRF7002 DK | Application/BLE on nRF5340 and Wi-Fi on nRF7002; onboard programmer and two buttons. |
| OV2640 camera on a flat ribbon cable | Optional $0 development hardware, not used in the current wiring plan. Roughly 2 MP parallel output; exact connector, flex pinout and power circuitry unknown. Does not replace the 5 MP SPI camera or reduce this budget. See [OV2640 assessment](owned-ov2640.md). |
| 64 GB SD card | Image files and persistent queue. Confirm microSD form factor and firmware filesystem support; do not erase existing data. |
| Power bank and wall charger | Bench power after checking 5 V output ratings and connector types. Bank capacity and low-load shutdown behavior remain unknown. |
| Development computer | Firmware tools and initial upload service. An always-on reachable service is needed for unattended posting. |
| Wires, soldering tools, compatible breakout boards | Short point-to-point prototype wiring; assemble the three translator adapters. |
| STM32 Nucleo and DE10-Lite | Kept available, not required or purchased for this configuration. |

## Why the interfaces fit

The Nordic DK uses 1.8 V GPIO; camera/display-side signals use a 3.3 V domain in this plan. The display's built-in translation supports its advertised 3.3/5 V host interface, **not a direct 1.8 V Nordic connection**. All three external translators have VCCA at the DK's 1.8 V reference and VCCB at the peripheral 3.3 V rail. TXU0304 is a fixed-direction SPI translator; TXU0104 supplies extra output controls. [TI TXU0304 documentation](https://www.ti.com/lit/ds/symlink/txu0304.pdf), [TI TXU0104 documentation](https://www.ti.com/product/TXU0104), [Nordic voltage reference](https://devzone.nordicsemi.com/f/nordic-q-a/100241/nr7002dk-i2c-logic-level/428917).

| Translator | Nordic → peripheral | Peripheral → Nordic |
| --- | --- | --- |
| U1: TXU0304 | Camera SCLK, MOSI, CS | Camera MISO |
| U2: TXU0304 | Display/SD shared SCLK, MOSI; SD_CS | Display/SD shared MISO |
| U3: TXU0104 | LCD_CS, LCD_DC, LCD_RST, LCD_BL | None |

The display and SD socket share their SPI data/clock wires, with separate selects and serialized transactions. The camera uses a different SPI bus. The inspected [MSP3525/MSP3526 schematic](https://www.lcdwiki.com/res/MSP3525_MSP3526/3.5inch_SPI_Module_MSP3525_MSP3526_Schematic.pdf) shows the SD socket, 3.3 V regulator, input logic buffer and transistor backlight control. Use the **14-pin 2.54 mm header**, with the mapping in the [display review](display-options.md#display-header-mapping). Leave pins 10–13 unconnected on this no-touch version. Begin at low SPI speed, then test faster transfers and display/SD bus sharing; ST7796 panel initialization and orientation must be set for this module.

Each translator needs a 100 nF capacitor at each supply pin: **six capacitors total**. Put a 10 kΩ pull-down on their common OE control so translation stays disabled during reset; firmware enables it only after the rails and chip-select states are valid. Pull active-low camera/SD/LCD selects high on the peripheral side where required. Follow each IC's pinout: the return channel on TXU0304 runs in the opposite direction. The 3 ICs plus 3 adapters are intentionally individual parts, requiring soldering.

For bench power, run the DK from its computer USB connection. Feed the separate USB-C breakout from the bank/charger. Its **5 V VBUS powers both the display's VCC (pin 1) and the buck input**. The buck's 3.3 V output powers the camera and translator B sides. The display regulates its own internal rail; do not join its regulator output to the buck output. The [display manual](https://www.lcdwiki.com/res/MSP3525_MSP3526/3.5inch_SPI_Module_MSP3525_MSP3526_User_Manual_EN.pdf) recommends 5 V input to avoid regulator dropout and dimming. Connect grounds together, but **do not connect this 3.3 V output to the DK's 1.8 V rail or join independent USB 5 V sources**. The peripheral supply should provide a stable 5 V with at least 1 A available as a bench sizing target; actual peaks still need measurement. Never assume the DK header can power the camera/backlight/SD load. [Selected buck wiring and first-power checks](power-options.md#connections-and-first-power-up).

## Proposed DK pin allocation

This checks that the purchase plan has enough usable signals; it is **not flashed or hardware-tested wiring**. Match the actual DK revision and SDK before connecting power. Arduino-style header names identify physical signals, not Arduino firmware requirements.

| Function | nRF5340 GPIO | Header label / configuration |
| --- | --- | --- |
| Camera SCLK / MOSI / MISO / CS | P0.04 / P0.05 / P0.06 / P0.07 | A0 / A1 / A2 / A3; configure SPIM2 |
| Display + SD SCLK / MOSI / MISO | P1.15 / P1.13 / P1.14 | D13 / D11 / D12; SPIM3 |
| SD_CS | P1.12 | D10 |
| LCD_CS | P1.11 | D9 |
| LCD_DC | P1.02 | D14; disable default I²C1 |
| LCD_RST / LCD_BL | P0.25 / P0.26 | A4 / A5 |
| All translator OE pins | P1.03 | D15; disable default I²C1, 10 kΩ to GND |

Keep **P1.10/D8 reserved for the radio switch**. Also preserve QSPI Wi-Fi, SPI4 onboard flash, the console, radio-coexistence signals and the two onboard buttons. The allocation was checked against Nordic's board definitions at revision `56d89cda90af56e869e25a6df86df42acb99a886`: [header/peripheral mapping](https://github.com/nrfconnect/sdk-zephyr/blob/56d89cda90af56e869e25a6df86df42acb99a886/boards/nordic/nrf7002dk/nrf5340_cpuapp_common.dtsi), [SPI pin mapping](https://github.com/nrfconnect/sdk-zephyr/blob/56d89cda90af56e869e25a6df86df42acb99a886/boards/nordic/nrf7002dk/nrf5340_cpuapp_common_pinctrl.dtsi), [Wi-Fi control pins](https://github.com/nrfconnect/sdk-zephyr/blob/56d89cda90af56e869e25a6df86df42acb99a886/boards/nordic/nrf7002dk/nrf70_common.dtsi). No device-tree overlay or firmware is included yet.

## Buy later, after the experiment

- Final battery, charger/power-path circuit, independently switched rails, enclosure and custom PCB. This bench supply does not establish the final sleep current; an ordinary bank may disconnect at low load.
- A touch-capable display variant and touch translation, if touch adds value beyond the two-button UI.
- Another image processor only if the Nordic misses the local filter/preview targets. Do not buy both the Pi BOM and this kit as a precaution.

The smart camera and LCD remain modules in the first custom-PCB design. The translator ICs, connectors and power circuitry can move onto that PCB; eliminating the camera's controller module requires a separate imaging-interface design. Follow the [architecture and acceptance measurements](low-power-architecture.md) before selecting the final processor. Camera image quality, full filter performance, wake latency, unattended personal-account posting and battery life have not been validated by this purchasing review.
