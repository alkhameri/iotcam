# Nordic camera prototype: current shopping list

Reviewed November 15, 2026. **Buy from this list for the current MCU experiment. No Raspberry Pi is used inside this camera.** The main [bom.csv](../bom.csv) now contains these Nordic parts; the old three Pi builds are preserved in [bom-pi-reference.csv](../bom-pi-reference.csv) and the [Linux reference parts list](parts-list.md).

**Budget: $121 before shipping/tax**, including allowances for hookup supplies, passives, and USB cables you might already own. The translator ICs now come on assembled boards to avoid fine-pitch soldering. This is a bench-development kit for 5 MP capture, preview, storage, filtering experiments, and Wi-Fi transfer. Firmware still needs implementation, and full-resolution filter performance and personal-account Instagram publication are unproven. It is not a completed portable camera or a final low-power PCB BOM.

The camera sends photos through Nordic Wi-Fi to an uploader running on a computer/server. Use the existing development computer for initial tests; it must remain awake and reachable. A home Pi could optionally host that service, but purchasing one is unnecessary. Away from home, the camera needs internet access and a reachable service; a laptop that is asleep or unreachable will not publish the queued images. The personal-account adapter remains experimental.

## Order these parts

USD budgets are rounded allowances, not checkout quotes. Some prices/availability came from indexed supplier pages; verify the exact SKU and stock at checkout. No purchase has been made. **Order two assembled Pmod LVLSHFT boards instead of the former bare TXU chips and TSSOP adapters.** See the [assembly comparison and wiring plan](assembled-translators.md). The [earlier AliExpress review](aliexpress-sourcing.md) still supplies the USB-C source; its adapter purchase is superseded. AliExpress welcome offers are not assumed across the order. Shipping, tax and any checkout tariff are additional.

| Item and purchase link | Qty to order | Budget | Selection / evidence |
| --- | ---: | ---: | --- |
| [Arducam New Mega 5 MP autofocus camera, B040101](https://www.arducam.com/arducam-new-5mp-mega-spi-autofocus-camera-module-for-any-mcu.html) | 1 | $35 | Indexed price $34.99. Select the **5 MP autofocus SPI** version. Includes lens/controller/buffering; no separate lens or Pi CSI cable. Not the 3 MP, NoIR, or bare MIPI camera. |
| [Waveshare 3.5inch Capacitive Touch LCD, SKU 29318](https://www.waveshare.com/product/3.5inch-capacitive-touch-lcd.htm) | 1 | $20 | 320 × 480 IPS/ST7796S, SPI display, built-in microSD socket. Vendor category price range $18.97–19.99. Choose the module with **GH1.25 15-pin cable**. Not the RPi LCD F/G, HDMI, DPI, or ESP32 board. |
| [Digilent Pmod LVLSHFT, 410-320](https://www.digikey.com/en/products/detail/digilent-inc/410-320/5848558) | **2 assembled boards** | **$42** | DigiKey lists $21 each and in stock. Each has eight individually directed channels; the ICs, bypass capacitors and headers are fitted. Supports 1.8 V / 3.3 V translation. Use the proposed channel map below; do not buy the former three bare TXU ICs or adapter pack. |
| Through-hole bias passives and hookup supplies | 1 set, if needed | $6 | Allowance: three leaded 10 kΩ CS pull-ups to **1.8 V**, two leaded 10 µF bulk capacitors rated ≥6.3 V, and needed 2.54 mm jumper/breadboard supplies. Reuse stock. Translator bypass capacitors and headers are already fitted; these parts can use a breadboard. |
| [SparkFun Buck Regulator Breakout, 3.3 V AP63203, COM-18356](https://www.sparkfun.com/sparkfun-buck-regulator-breakout-3-3v-ap63203.html) | 1 | $8 | Vendor category lists $7.50 and in stock; individual page fetch did not expose price. 5 V input to a separate regulated 3.3 V peripheral rail. Select **3.3 V**, not the 5 V AP63357. Board includes its converter power components. |
| [AliExpress USB-C breakout with two 5.1 kΩ CC pull-downs](https://www.aliexpress.us/item/3256806808082811.html) | 1 board | $2 | Select **blue 1pcs**; the page initially selected six boards. One-board page showed $1.09 new-shopper offer, $1.59 crossed reference, free shipping. Photo shows two resistors marked 512 and VBUS/GND pads. Check each CC pin has its own ≈5.1 kΩ path to GND on receipt. Use VBUS/GND to feed the buck; not a PD trigger or charger. [Adafruit 4090 fallback](https://www.adafruit.com/product/4090) adds $1 to the allowance. |
| USB cable allowance | 1 set, if needed | $8 | Data cable fitting the owned DK's USB connector, plus a cable from the bank/charger to the USB-C breakout. Confirm the DK revision/connector and bank's output connector before selecting cables. Reuse owned cables; the display cable is already included above. |
| **Total reserved** | | **$121** | Shipping, tax, tariffs, hosting and optional future hardware excluded. |

If the passives/hookup supplies and USB cables are already covered, subtract $14: **$107**. This removes fine-pitch translator assembly; the buck and USB-C breakouts can still need ordinary through-hole header or wire soldering. Do not buy spares merely to meet the budget. Price evidence: [Waveshare display category](https://www.waveshare.com/product/displays/lcd-oled/lcd-oled-2.htm?dir=asc&order=price), [SparkFun power category](https://www.sparkfun.com/components/power/power-accessories.html).

The display has touch hardware, but **the initial UI uses the DK's two buttons**. Touch needs additional bidirectional I²C translation and integration, excluded here. No separate SD breakout, external Wi-Fi/BLE board, programmer, lens, HDMI cable, Pi CSI ribbon, or replacement SD card is needed for this bench kit. The owned SD card must physically be microSD to use the display socket; if it is full-size SD, resolve that before ordering a replacement.

## Reuse what is already owned

| Owned item | Role / remaining check |
| --- | --- |
| nRF7002 DK | Application/BLE on nRF5340 and Wi-Fi on nRF7002; onboard programmer and two buttons. |
| OV2640 camera on a flat ribbon cable | Optional $0 development hardware, not used in the current wiring plan. Roughly 2 MP parallel output; exact connector, flex pinout and power circuitry unknown. Does not replace the 5 MP SPI camera or reduce this budget. See [OV2640 assessment](owned-ov2640.md). |
| 64 GB SD card | Image files and persistent queue. Confirm microSD form factor and firmware filesystem support; do not erase existing data. |
| Power bank and wall charger | Bench power after checking 5 V output ratings and connector types. Bank capacity and low-load shutdown behavior remain unknown. |
| Development computer | Firmware tools and initial upload service. An always-on reachable service is needed for unattended posting. |
| Wires, soldering tools, compatible breakout boards | Short point-to-point wiring and remaining power-board header joints; no bare translator IC assembly. |
| STM32 Nucleo and DE10-Lite | Kept available, not required or purchased for this configuration. |

## Why the interfaces fit

The Nordic DK uses 1.8 V GPIO; camera/display-side signals use a 3.3 V domain. The display's internal 3.3/5 V translation does not accept direct 1.8 V Nordic logic. Both Pmod boards use VCCA = 1.8 V and VCCB input = 3.3 V, with common ground. Their eight independent direction switches permit a mix of outbound signals and MISO returns. [Digilent reference manual](https://digilent.com/reference/_media/reference/pmod/pmodlvlshft/pmodlvlshft_rm.pdf), [SN74LVC1T45 datasheet](https://www.ti.com/lit/ds/symlink/sn74lvc1t45.pdf), [Nordic voltage reference](https://devzone.nordicsemi.com/f/nordic-q-a/100241/nr7002dk-i2c-logic-level/428917).

| Translator | Nordic → peripheral | Peripheral → Nordic |
| --- | --- | --- |
| L1: Pmod LVLSHFT | Camera SCLK, MOSI, CS; LCD_DC, LCD_RST, LCD_BL | Camera MISO |
| L2: Pmod LVLSHFT | Display/SD SCLK, MOSI; SD_CS, LCD_CS | Display/SD shared MISO |

The display and SD socket share their SPI data/clock wires, with separate selects and serialized transactions. The camera uses a different SPI bus. The inspected [display schematic](https://files.waveshare.com/wiki/3.5inch%20Capacitive%20Touch%20LCD/3.5inch_Capacitive_Touch_LCD_Schematic.pdf) exposes both selects on its 15-pin connector and includes the SD socket, display logic translation, regulator and backlight transistor. Leave touch connections unconnected for this first version; its reset pull-up is present on the module. Use low SPI speed for bring-up, then test faster transfers and display/SD bus sharing.

The boards include bypass capacitors and signal-bias resistors. Add three 10 kΩ pull-ups at the **Nordic-side camera_CS, LCD_CS and SD_CS signals to 1.8 V**, keeping selects inactive while MCU pins are inputs. Unlike TXU, these boards have **no common OE input**. Set direction switches before power, configure chip selects high and initial reset/backlight states before starting transactions, and test power sequencing. Follow the [exact channel/header mapping](assembled-translators.md#proposed-channel-allocation); the two sides have different header pinouts. Spare channels are left in A-to-B mode using the boards' fitted input bias.

For bench power, run the DK from its computer USB connection. Feed the separate USB-C breakout from the bank/charger, then its 5 V into the buck converter. The buck's 3.3 V output powers the camera, LCD module VCC and translator B sides. Connect grounds together, but **do not connect this 3.3 V output to the DK's 1.8 V rail or join independent USB 5 V sources**. The peripheral supply should provide a stable 5 V with at least 1 A available as a bench sizing target; actual peaks still need measurement. Never assume the DK header can power the camera/backlight/SD load. [Buck converter guide](https://learn.sparkfun.com/tutorials/buck-regulator-hookup-guide/all).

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
| Spare; no translator OE connection | P1.03 | D15; left unconnected in this revision |

Keep **P1.10/D8 reserved for the radio switch**. Also preserve QSPI Wi-Fi, SPI4 onboard flash, the console, radio-coexistence signals and the two onboard buttons. The allocation was checked against Nordic's board definitions at revision `56d89cda90af56e869e25a6df86df42acb99a886`: [header/peripheral mapping](https://github.com/nrfconnect/sdk-zephyr/blob/56d89cda90af56e869e25a6df86df42acb99a886/boards/nordic/nrf7002dk/nrf5340_cpuapp_common.dtsi), [SPI pin mapping](https://github.com/nrfconnect/sdk-zephyr/blob/56d89cda90af56e869e25a6df86df42acb99a886/boards/nordic/nrf7002dk/nrf5340_cpuapp_common_pinctrl.dtsi), [Wi-Fi control pins](https://github.com/nrfconnect/sdk-zephyr/blob/56d89cda90af56e869e25a6df86df42acb99a886/boards/nordic/nrf7002dk/nrf70_common.dtsi). No device-tree overlay or firmware is included yet.

## Buy later, after the experiment

- Final battery, charger/power-path circuit, independently switched rails, enclosure and custom PCB. This bench supply does not establish the final sleep current; an ordinary bank may disconnect at low load.
- Touch translation, if touch adds value beyond the two-button UI.
- Another image processor only if the Nordic misses the local filter/preview targets. Do not buy both the Pi BOM and this kit as a precaution.

The smart camera and LCD remain modules in the first custom-PCB design. The translator ICs, connectors and power circuitry can move onto that PCB; eliminating the camera's controller module requires a separate imaging-interface design. Follow the [architecture and acceptance measurements](low-power-architecture.md) before selecting the final processor. Camera image quality, full filter performance, wake latency, unattended personal-account posting and battery life have not been validated by this purchasing review.
