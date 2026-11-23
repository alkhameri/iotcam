# Preview display sourcing and alternatives

**November 23 update:** active hardware is now [ESP32-S3 + Mega + GME12864 OLED, with Creator publishing](esp32-bringup.md). Nordic selections and purchasing status below are historical; pending cart items are not assumed owned. See [active BOM](../bom.csv).

Checked November 15, 2026, Pacific time. **Selected: iPistBit MSP3525, “3.5inch IPS No Touch”**, from [IPistBit Official Store](https://www.aliexpress.us/item/3256805809616969.html). The current [shopping list](nordic-parts-list.md) and [BOM](../bom-nordic-reference.csv) reserve **$9 for the screen**, replacing the $20 Waveshare allowance. The screen is in the November 16 cart, not confirmed purchased or hardware-tested; the owner has separately purchased the Mega camera.

## Price and exact selection

| Listing | Selected variant | Observed USD price | Decision |
| --- | --- | ---: | --- |
| [iPistBit MSP3525](https://www.aliexpress.us/item/3256805809616969.html) | **3.5inch IPS No Touch** | **$8.85 + $9.12 shipping = $17.97**, before tax | Selected. Listing photo matches the documented 98 × 55.5 mm board, microSD socket and 14-pin header; the seller's own support site links its manual. The initial $6.55 price selected the smaller 2.8-inch screen. |
| [YX Electronic Components / SZYTF ST7796U](https://www.aliexpress.us/item/3256809396104806.html) | **No touch IPS** | **$8.64**, free shipping displayed | Possible promotion to compare at checkout, not the selected source. Search labels it a new-shopper offer; page limits this price to one unit. Its $36.28 crossed price does not establish the normal price. Board photo resembles MSP3525/26, but generic metadata says 320×240 while the title says 320×480, and exact board provenance is unconfirmed. |
| [Funkeydo ST7796 IPS](https://www.aliexpress.us/item/3256805925926605.html) | **3.5inch IPS no Touch** | **$11.59 + $6.83 shipping = $18.42** | More expensive delivered than the selected listing. |
| [Estardyn ST7796S](https://www.aliexpress.us/item/3256806796021810.html) | **3.5 Inch** | $1.09 offer / $16.53 crossed reference | Rejected: selected variant showed sold out and unable to ship to the browser's destination. Headline $2.33 bundle offer did not establish an available 3.5-inch purchase. |

These are unsigned-in US listing observations, not checkout quotes for the owner's delivery address. Promotions, shipping and stock can change. Compare the **selected variant's delivered total**, not search-card prices or platform-generated AI summaries.

After the November 16 Mega purchase and [fixed-buck updates](power-options.md), the remaining parts allowance is **$39**, or **$23** if matching adapters, passives and USB cables are owned. The earlier allowance including a camera purchase was $76. Optional cart extras are excluded; see the [cart review](cart-review-2026-11-16.md). Display shipping adds **$9.12** to those allowances at the observed rate, before other shipping/tax. The Waveshare fallback restores $11 to the parts allowance and requires its original wiring. This is an $11 parts-budget reduction, not a verified $11 delivered saving.

## Amazon Hosyond candidate and Waveshare shipping update

Reviewed November 16, 2026. The owner reports **$12 shipping for Waveshare**. Against its existing $20 item allowance, that is approximately **$32 delivered before tax**. The November 15 iPistBit observation was $17.97 delivered before tax, about $14 less; actual checkout totals still govern.

The proposed [Amazon Hosyond display, ASIN B0BJDTL9J3](https://www.amazon.com/dp/B0BJDTL9J3), was opened directly. It showed **$17.99**, in stock, sold by HONGXINBAORUI and shipped by Amazon. Free shipping was conditional on Prime or an eligible Amazon-shipped order over $35; no owner-specific delivery quote was obtained. It is a 3.5-inch, 480×320 SPI display with resistive touch and a Raspberry Pi header.

**Recommendation: retain MSP3525 for the Nordic prototype.** The Amazon option is approximately the same price as the observed delivered AliExpress screen if eligible for free shipping, but has these integration differences:

- **Storage:** the board pictured in the supplier's guide has no microSD socket. Its instructions use the Pi's card. The Nordic camera would need a separate card breakout and revised wiring/BOM.
- **Preview quality:** the Amazon feature list and linked family specifications do not identify an IPS panel. Same resolution alone does not establish equivalent viewing angles or color behavior. This is an unverified panel property, not proof that every unit has a TN panel.
- **Connection and firmware:** the supplier's guide shows an MPI3501-style board with a 26-pin Pi socket; the [LCDWiki family documentation](https://www.lcdwiki.com/3.5inch_RPi_Display) specifies ILI9486, rather than the selected ST7796 module. Adaptation would require a different header map, power review and controller-specific firmware. Existing Pi/Linux drivers do not run on nRF5340. SPI makes MCU adaptation plausible; a Pi is not inherently required to drive it.

Evidence: [Hosyond support site](https://hosyond.com/) → **3.5 inch RPi Display** → [supplier tutorial](https://special-watercress-61d.notion.site/3-5inch-RPi-Display-2a9108be7df181468273ebd1d8175039). The tutorial's MPI3501 board photos were visually checked. Exact delivered revisions are still untested; do not reuse the MSP3525 wiring table for this candidate. The Amazon product remains an evaluated alternative, not a BOM substitution. This assessment did not change the $76 allowance at the time; the subsequent Mega purchase and fixed-buck updates reduce remaining purchases to **$39 before shipping/tax**.

## Preview suitability

| Property | Previous Waveshare 29318 | Selected MSP3525 |
| --- | --- | --- |
| Screen size / resolution | 3.5 inch, 320 × 480 | 3.5 inch, 320 × 480 |
| Panel / controller | IPS / ST7796 family | IPS / ST7796 family |
| MCU display connection | SPI | 4-wire SPI |
| Storage | microSD socket | microSD socket |
| Touch | Capacitive; unused by initial UI | None; initial UI uses DK buttons |
| Prototype connection | 15-pin GH1.25 harness | 14-pin 2.54 mm header |

The [manufacturer's module documentation](https://www.lcdwiki.com/3.5inch_IPS_SPI_Module_ST7796) specifies MSP3525 as the no-touch version, with a typical 300 cd/m² brightness and ST7796U controller; its user manual discusses the ST7796S family. Use the supplied module initialization sequence rather than assuming identical panel settings. The [iPistBit support page](https://ipistbit.com/manuals/) links this documentation under **3.5 inch IPS SPI**.

**Assessment:** this preserves the preview's size, pixel count and wide-angle panel type. It is a reasonable cheaper substitute for framing and checking filters. Matching headline specifications does not prove equal color accuracy, outdoor visibility, refresh rate or power consumption. Test those on receipt. Keep strip-based RGB565 drawing and measure actual SPI speed alongside SD transfers.

## Display header mapping

The [module schematic](https://www.lcdwiki.com/res/MSP3525_MSP3526/3.5inch_SPI_Module_MSP3525_MSP3526_Schematic.pdf) was downloaded and visually inspected. The [user manual](https://www.lcdwiki.com/res/MSP3525_MSP3526/3.5inch_SPI_Module_MSP3525_MSP3526_User_Manual_EN.pdf) recommends **5 V VCC**: feeding 3.3 V through the onboard regulator can dim the backlight. This changes the former Waveshare supply wiring. Nordic GPIO allocation and the three external TI translator ICs remain unchanged.

| Header pin | Module label | Connection in the existing Nordic plan |
| ---: | --- | --- |
| 1 | VCC | **5 V USB-C VBUS**, upstream of the buck |
| 2 | GND | Common ground |
| 3 | LCD_CS | U3 output, from P1.11 |
| 4 | LCD_RST | U3 output, from P0.25 |
| 5 | LCD_RS | U3 output, LCD_DC from P1.02 |
| 6 | SDI / MOSI | U2 output, from P1.13 |
| 7 | SCK | U2 output, from P1.15 |
| 8 | LED | U3 output, LCD_BL from P0.26; logic backlight control |
| 9 | SDO / MISO | U2 return input, to P1.14 |
| 10–13 | CTP_SCL / CTP_RST / CTP_SDA / CTP_INT | Leave unconnected on the no-touch version |
| 14 | SD_CS | U2 output, from P1.12 |

Keep **VCCA = 1.8 V and VCCB = 3.3 V on the TI chips**. The display's onboard buffer accepts 3.3 V control signals despite its 5 V supply; 5 V VCC is not permission to put 5 V onto Nordic pins. The buck still powers the camera and translator B sides. Do not join the display regulator output to the buck output. Retain the common OE/reset plan from the shopping list.

Use short header jumpers; the pictured included FPC cable is unnecessary. Fit ordinary 2.54 mm headers if supplied loose. Before power, match the received board's labels and revision against this mapping. Bring up the display and SD separately, then test alternating transactions with inactive chip selects. Flush storage before shutdown; backlight-off alone does not establish low standby power.
