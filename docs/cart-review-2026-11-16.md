# AliExpress cart review — November 16, 2026

**November 23 update:** active hardware is now [ESP32-S3 + Mega + GME12864 OLED, with Creator publishing](esp32-bringup.md). Nordic selections and purchasing status below are historical; pending cart items are not assumed owned. See [active BOM](../bom.csv).

The owner supplied a cart screenshot and reported **the Arducam Mega already purchased**. The owner also confirmed **the ESP32-S3 is an optional backup; keep the Nordic build**. Cart items are pending purchases. No purchase receipt, exact Mega SKU, camera price, or direct links for the new ESP32/button/USB-C listings were supplied.

## Cart as shown

One of each listed lot/module is selected. Prices below are transcribed from the screenshot, not fresh checkout quotes.

| Item / selected variant | Item price | Shown shipping | Assessment |
| --- | ---: | ---: | --- |
| iPistBit display — **3.5inch IPS No Touch** | $8.85 | $9.12 | **Keep.** Matches the selected MSP3525-style screen and the documented 5 V / translated-signal wiring. |
| Veeket ESP32-S3 — **N8R2 Pin Soldered** | $4.61 | $5.82 | Optional backup only. Prefer **N16R8 with soldered headers** if available for a modest price increase; the selected N8R2 has less PSRAM. Exact clone board wiring/regulator is unverified. |
| USB-C breakout — **10PCS**, advertised dual 5.1 kΩ resistors | $6.89 | Free within the shown Choice group | Advertised type fits the bench input requirement; **only one board is needed**. Choose a smaller lot if its delivered cost is lower, or keep the pack for spares. Headers/wires can still require soldering. |
| Emakefun button module — **White Button / China Mainland** | $2.35 | Free within the shown Choice group | **Skip for initial Nordic bring-up.** Use the DK's buttons. This powered module is not a direct replacement for a bare switch on 1.8 V GPIO. |
| SOP14/SSOP14/TSSOP14-to-DIP adapters — **10-board lot**, 0.65/1.27 mm | $0.99 | Free within the shown Choice group | **Keep if not already owned.** Use three boards' 0.65 mm sides for the two TXU0304PWR and one TXU0104PWR. Headers and ICs are separate. |
| **Visible subtotal** | **$23.69** | **$14.94** | **$38.63 before tax/coupons**, assuming the shown group shipping holds at checkout. |

The $0.99 adapters are marked a one-time offer. A change of variant, lot size, or cart contents can change promotions and shipping. No unidentified listing URL has been inferred from the screenshot.

## Backup-board choice

Espressif's [DevKitC-1 ordering table](https://documentation.espressif.com/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) distinguishes:

| Module suffix | Flash | PSRAM |
| --- | ---: | ---: |
| N8R2 | 8 MB | 2 MB |
| N16R8 | 16 MB | 8 MB |

More PSRAM gives image decode/filter/preview experiments more working space. N8R2 is not unusable; N16R8 is a better new purchase for this backup role. Even 8 MB does not hold a full 5 MP RGB565 image plus all working buffers, so it does not guarantee full-resolution filtering performance. No N16R8 price or listing availability was established from the screenshot.

The current camera still runs on the Nordic and still needs its TI level translators. The optional ESP32 is not wired into that system. A future switch would need its own pin allocation and power review; reuse the purchased SPI Mega first rather than buying another camera. Flashing vendor examples and reading the actual module marking should establish the backup board's memory configuration.

## Button and power details

The [Emakefun button documentation](https://emakefun-docs.readthedocs.io/zh-cn/latest/sensors/base_modules/button_module/) specifies 3.3/5 V supply and an active-low output. Its [schematic](https://emakefun-docs.readthedocs.io/zh-cn/latest/sensors/base_modules/button_module/button_module_schematic.pdf), visually checked, pulls the signal up to VCC through 4.7 kΩ and includes indicator LEDs. With a 3.3 V or 5 V supply, do **not** wire that signal directly to the DK's 1.8 V GPIO. Initial UI already uses the DK buttons; a later external shutter can use a bare normally-open switch to ground and a pull-up to the MCU's own GPIO rail. Exact button circuitry should match the received revision before any powered-module reuse.

The USB-C boards are advertised with two CC pull-down resistors; verify each CC pin has its own approximately 5.1 kΩ path to GND before use. This board supplies USB VBUS, not regulated 3.3 V and not battery charging. The selected display uses 5 V VCC. The separate 3.3 V regulator still powers the camera and TI translator B sides.

## Still needed for the Nordic build

These are absent from the screenshot; confirm whether already ordered elsewhere or in existing supplies:

- **2 × TXU0304PWR and 1 × TXU0104PWR**. Empty adapter PCBs do not contain these ICs.
- **1 × [MP1584EN assembled buck, Black 3.3V](https://www.aliexpress.us/item/3256811841882528.html)**. The later November 16 [power review](power-options.md) replaces the SparkFun option and reduces this allowance from $8 to $6. Not present in the supplied screenshot.
- The specified bypass/bulk capacitors, pull resistors and 2.54 mm headers; reuse matching stock.
- Suitable USB data/power cables and short jumper wires, if not already available. The owned storage must be microSD to fit the display socket.

## Purchased camera and remaining budget

The main [BOM](../bom-nordic-reference.csv) now credits the Mega at **$0 remaining spend**, removing its previous $35 purchase allowance. The later fixed-buck substitution removes another $2, leaving **$39 remaining parts**, or **$23** if adapters, passives and cables are already covered. Actual paid camera cost is unknown, not zero. The planned camera is 5 MP autofocus B040101; the owner's “Arducam Mega” confirmation establishes purchase, not the exact model. Verify its label before firmware bring-up and do not order it again.

Those base allowances exclude shipping/tax, the optional backup ESP32, the button module, and the cart's ten-pack USB-C upgrade over the one-board $2 allowance. With the cart unchanged, adding the missing TI/regulator/passive/cable allowances ($6 + $6 + $6 + $8) to its visible $38.63 gives **$64.63 before tax, other supplier shipping and any owned-supply deductions**. This is an estimate for finishing the shown cart's shopping plan, not an order total or a validated complete-camera cost.
