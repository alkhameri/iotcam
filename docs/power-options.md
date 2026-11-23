# AliExpress regulator for the Nordic prototype

**November 23 update:** active hardware is now [ESP32-S3 + Mega + GME12864 OLED, with Creator publishing](esp32-bringup.md). Nordic selections and purchasing status below are historical; pending cart items are not assumed owned. See [active BOM](../bom.csv).

Checked November 16, 2026. Select **one [MP1584EN assembled buck module](https://www.aliexpress.us/item/3256811841882528.html), variant “Black 3.3V”**. This replaces the SparkFun AP63203 breakout in the bench BOM. Nordic remains the main controller; the ESP32 is still an optional backup.

The selected variant displayed **$1.09 promotional pricing, $5.22 crossed-out reference, and free shipping** on the unsigned-in US page, with a one-per-shopper promotional limit. These are not a checkout quote or a verified returning-customer price. Reserve **$6 for the item** instead of the former $8 SparkFun allowance. Remaining base parts are consequently **$39**, or **$23** if matching adapters, passives and cables are owned; display shipping and other order charges remain extra. Do not count on receiving welcome pricing on every cart item.

## Why it fits

The seller identifies MP1584EN and offers a factory-fixed 3.3 V variant. Its [variant photo](https://ae-pic-a1.aliexpress-media.com/kf/S1f1a2f5c44b9478c9efe2f79b72134ddd.jpg), visually inspected, shows assembled converter components, no adjustment potentiometer, and labeled IN+/IN−/OUT+/OUT− connection pads. Only wires or headers need soldering; no bare regulator IC or extra adapter PCB is required. Do not select Black 5V, 9V, 12V, or Adjustable.

The [MPS MP1584 datasheet](https://www.monolithicpower.com/en/documentview/productdocument/index/version/2/document_type/Datasheet/lang/en/sku/MP1584EN-LF-Z/document_id/204/) specifies 4.5–28 V operating input, which covers a regulated 5 V USB supply. This supports the proposed 5 V-to-3.3 V use, assuming the delivered module matches the listing. It is a specification-based compatibility assessment, not a hardware test or verification of the seller's IC provenance. The advertised 3 A is not a demonstrated continuous-current rating for this small board.

## Connections and first power-up

| Module connection | Connect to |
| --- | --- |
| IN+ | USB-C breakout 5 V VBUS |
| IN− | USB-C breakout GND |
| OUT+ | Camera supply and all TI translator VCCB pins, at 3.3 V |
| OUT− | Camera/TI ground, common with DK and display ground |

The display's VCC stays on **upstream 5 V**, because its onboard regulator powers the panel and SD socket. TI VCCA stays on the DK's **1.8 V reference**. Do not connect the buck output to that reference or join independent USB 5 V sources. No Nordic signal-pin changes are needed.

Before attaching the camera or translators, power the module from 5 V and check approximately 3.3 V at OUT+/OUT− with a multimeter. Confirm regulation and temperature under load during bring-up; inspect startup transients/ripple with an oscilloscope if available. A multimeter cannot establish transient performance. The converter is assembled, but the actual received voltage and power behavior still need checking.

## Alternatives and eventual PCB

- The earlier [Mini360 candidate](https://www.aliexpress.us/item/3256812431887335.html) was $0.73 plus $5.31 shipping. It requires adjusting its output before connection; the fixed module above is the simpler purchase.
- Avoid substituting a module whose stated minimum input is above 5 V. For example, this [Mini560 listing](https://www.aliexpress.us/item/3256812275892714.html) specifies **6–30 V** in its title; its 3.3 V output option does not make it suitable for USB input.
- The [SparkFun AP63203 3.3 V breakout](https://www.sparkfun.com/sparkfun-buck-regulator-breakout-3-3v-ap63203.html) remains the documented-vendor fallback, with its former $8 item allowance, adding $2 to this BOM.

This choice is for the USB-powered prototype. MPS currently marks [MP1584](https://www.monolithicpower.com/en/mp1584.html) as not recommended for new designs, although still produced for existing customers. Choose a current-production regulator with suitable standby behavior for the custom PCB after measuring the camera load. Neither this board nor the power bank establishes final sleep current; a single Li-ion cell also needs a different input-range/power-path review.
