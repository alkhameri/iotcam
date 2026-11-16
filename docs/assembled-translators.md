# Assembled translator choice

The owner prefers to avoid fine-pitch soldering. **The current BOM uses two Digilent Pmod LVLSHFT boards (410-320), $21 each at DigiKey, $42 total.** The [listing](https://www.digikey.com/en/products/detail/digilent-inc/410-320/5848558) showed stock; shipping, tax and possible checkout tariffs are excluded. This replaces the three bare TXU ICs and TSSOP adapter pack. The revised whole-kit allowance is **$121**, or **$107** with the specified passives/hookup supplies and USB cables already owned.

The [manufacturer's product photo](https://cdn11.bigcommerce.com/s-7gavg/images/stencil/500x659/products/469/3861/Pmod_LVLSHFT__35294.1670981368.png?c=2) shows fitted headers, sockets and switches. Its [schematic](https://digilent.com/reference/_media/reference/pmod/pmodlvlshft/pmodlvlshft_sch.pdf) uses eight SN74LVC1T45 translators per board with decoupling. The device supports both voltage domains and direction control. These are functional alternatives, not TXU chips in a different package. This wiring proposal has not been tested on hardware.

## Other options checked

| Option | Assembly / cost | Decision |
| --- | --- | --- |
| [TI TXU-EVM](https://www.digikey.com/en/products/detail/texas-instruments/TXU-EVM/15853910) | $36.67 per board, listed in stock; TXU0104, TXU0204 and TXU0304 fitted | An exact-family option if desired. One EVM covers the linked TXU0104 by itself. For the complete current signal allocation, two EVMs provide the original two TXU0304 plus one TXU0104, costing $73.34. Do not assume one EVM contains two TXU0304s. |
| [Open Impulse 74LVC8T245 module](https://www.openimpulse.com/blog/products-page/product-category/74lvc8t245-8-channel-level-translator-module/) | $4.03 listed, **sold out** | Promising cheaper design, but all eight channels share a direction. Three modules would be needed for 10 forward and two reverse signals; supply, headers and availability would need checking. |
| [Adafruit TXB0104 breakout](https://www.adafruit.com/product/1875) | $3.50; IC/capacitors fitted, loose header strip shown | Not selected as an automatic substitute: its auto-direction circuit has load/capacitance limits and limits any external pull-ups to 50 kΩ or larger. The current wiring and peripherals have not been qualified against those restrictions. |
| Bare SOP/TSSOP adapter PCBs | Cheap, **no IC fitted** | These do not solve the soldering concern; removed from the current purchase list. AliExpress searches for assembled TXU/74LVC8T245 alternatives did not establish a cheaper in-stock equivalent suitable for this plan. |

TI's [TXU-EVM guide](https://www.ti.com/lit/ug/sceu023/sceu023.pdf) confirms the fitted QFN devices, bypass capacitors and headers; the alternate TSSOP footprints are empty. The Pmod recommendation avoids buying two relatively expensive EVMs. Its switches are deliberately configured per signal; a generic board labelled “bidirectional” does not establish compatible SPI behavior.

Budget change: **$87 − $6 bare IC allowances − $2 adapter pack + $42 assembled boards = $121**. The $6 accessory allowance now covers leaded bias/bulk parts and hookup supplies; it is not another set of translator ICs. Existing power breakouts can still need through-hole header or wire soldering. This is not a completely solder-free kit.

## Proposed channel allocation

Use side A for the Nordic 1.8 V domain and side B for the 3.3 V peripherals. Each direction switch controls one channel. In this proposal, switch 3 is **B-to-A** on both boards; all other switches are **A-to-B**. Check the board's printed arrows and actual revision before applying power.

| Board / channel | Signal | nRF5340 GPIO | Direction |
| --- | --- | --- | --- |
| L1 / 1 | Camera SCLK | P0.04 | A → B |
| L1 / 2 | Camera MOSI | P0.05 | A → B |
| L1 / 3 | Camera MISO | P0.06 | B → A |
| L1 / 4 | LCD_DC | P1.02 | A → B |
| L1 / 5 | Camera CS | P0.07 | A → B |
| L1 / 6 | LCD_RST | P0.25 | A → B |
| L1 / 7 | LCD_BL | P0.26 | A → B |
| L1 / 8 | Spare, no external connection | — | A → B |
| L2 / 1 | Display/SD SCLK | P1.15 | A → B |
| L2 / 2 | Display/SD MOSI | P1.13 | A → B |
| L2 / 3 | Display/SD MISO | P1.14 | B → A |
| L2 / 4 | LCD_CS | P1.11 | A → B |
| L2 / 5 | SD_CS | P1.12 | A → B |
| L2 / 6–8 | Spares, no external connection | — | A → B |

Header mapping from the [Rev. B manual](https://digilent.com/reference/_media/reference/pmod/pmodlvlshft/pmodlvlshft_rm.pdf):

| Channel | A-side J1 pin | B-side J3 pin |
| --- | --- | --- |
| 1 | 1 | 1 |
| 2 | 2 | 3 |
| 3 | 3 | 5 |
| 4 | 4 | 7 |
| 5 | 7 | 2 |
| 6 | 8 | 4 |
| 7 | 9 | 6 |
| 8 | 10 | 8 |

On each board, J1 pins 6/12 are VCCA (1.8 V), J1 pins 5/11 are ground, and J4 pins 1/2 accept B-side power (3.3 V) and ground. J3 is the eight-signal socket, not a copy of J1. Use individual jumper wires; leave J2 unused in this plan. The two SPI buses and all camera/display control GPIOs remain as previously allocated. P1.03/D15 is now spare because there is no translator OE connection. P1.10/D8 remains reserved for the radio switch.

## Reset and power behavior

The schematic has 100 kΩ A-side pull-downs except channel 5, which is pulled up. Add a leaded **10 kΩ pull-up to 1.8 V** on each of camera_CS, LCD_CS and SD_CS at the A side. This also overrides L2 channel 4's pull-down so the display remains deselected during MCU reset. The proposed reset and backlight channels default low. Unused A inputs already have fitted bias resistors.

The previous common-OE startup procedure no longer applies. Set directions with power disconnected, establish valid rail levels and inactive selects, then start SPI at a low rate before testing the intended camera/display speeds. The [SN74LVC1T45](https://www.ti.com/lit/ds/symlink/sn74lvc1t45.pdf) supports partial power-down and isolates its ports when either supply is at ground; that does not by itself validate the whole board's rail ramping, sleep current or power-bank behavior. Keep final rail switching and sleep measurements in the acceptance plan.

These development boards need not remain in the finished camera. A later assembled custom PCB can use appropriately chosen translator ICs, including the earlier TXU family, with its own decoupling, reset-state and power-control design.
