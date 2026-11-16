# Cheaper AliExpress preview display

Checked November 15, 2026, Pacific time. **Selected: iPistBit MSP3525, “3.5inch IPS No Touch”**, from [IPistBit Official Store](https://www.aliexpress.us/item/3256805809616969.html). The current [shopping list](nordic-parts-list.md) and [BOM](../bom.csv) reserve **$9 for the screen**, replacing the $20 Waveshare allowance. No purchase or hardware test has been made.

## Price and exact selection

| Listing | Selected variant | Observed USD price | Decision |
| --- | --- | ---: | --- |
| [iPistBit MSP3525](https://www.aliexpress.us/item/3256805809616969.html) | **3.5inch IPS No Touch** | **$8.85 + $9.12 shipping = $17.97**, before tax | Selected. Listing photo matches the documented 98 × 55.5 mm board, microSD socket and 14-pin header; the seller's own support site links its manual. The initial $6.55 price selected the smaller 2.8-inch screen. |
| [YX Electronic Components / SZYTF ST7796U](https://www.aliexpress.us/item/3256809396104806.html) | **No touch IPS** | **$8.64**, free shipping displayed | Possible promotion to compare at checkout, not the selected source. Search labels it a new-shopper offer; page limits this price to one unit. Its $36.28 crossed price does not establish the normal price. Board photo resembles MSP3525/26, but generic metadata says 320×240 while the title says 320×480, and exact board provenance is unconfirmed. |
| [Funkeydo ST7796 IPS](https://www.aliexpress.us/item/3256805925926605.html) | **3.5inch IPS no Touch** | **$11.59 + $6.83 shipping = $18.42** | More expensive delivered than the selected listing. |
| [Estardyn ST7796S](https://www.aliexpress.us/item/3256806796021810.html) | **3.5 Inch** | $1.09 offer / $16.53 crossed reference | Rejected: selected variant showed sold out and unable to ship to the browser's destination. Headline $2.33 bundle offer did not establish an available 3.5-inch purchase. |

These are unsigned-in US listing observations, not checkout quotes for the owner's delivery address. Promotions, shipping and stock can change. Compare the **selected variant's delivered total**, not search-card prices or platform-generated AI summaries.

The new parts allowance is **$76**, or **$60** if matching adapters, passives and USB cables are owned. Display shipping adds **$9.12** to those allowances at the observed rate, before other shipping/tax. The Waveshare fallback restores $11 to the parts allowance and requires its original wiring. This is an $11 parts-budget reduction, not a verified $11 delivered saving.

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
