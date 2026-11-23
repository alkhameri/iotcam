# Assembled translators: alternative declined

**November 23 update:** active hardware is now [ESP32-S3 + Mega + GME12864 OLED, with Creator publishing](esp32-bringup.md). Nordic selections and purchasing status below are historical; pending cart items are not assumed owned. See [active BOM](../bom.csv).

Reviewed November 15, 2026. **Not selected for purchase:** the owner declined the $21-per-board cost and chose bare TI chips on inexpensive adapters.

The current [shopping list](nordic-parts-list.md) and [BOM](../bom-nordic-reference.csv) use **two TXU0304PWR and one TXU0104PWR**, each on a **TSSOP-14, 0.65 mm-pitch adapter**. One AliExpress ten-pack covers all three. The proposed wiring uses a common OE on P1.03/D15 with a 10 kΩ pull-down; follow the current shopping list for wiring.

The previously considered [Digilent Pmod LVLSHFT 410-320](https://www.digikey.com/en/products/detail/digilent-inc/410-320/5848558) would require two assembled boards, budgeted at $42 total. That raised the bench kit to $121. Returning to the TI chips and adapters restored the then-current **$87** allowance before shipping/tax. The later [display substitution](display-options.md) reduced the then-current parts allowance to **$76**, with shipping extra. The owner subsequently purchased the Mega camera and the [fixed-buck substitution](power-options.md) lowered the allowance another $2, leaving **$39 in planned remaining parts**, excluding optional cart extras. Existing matching adapters, passives and cables can reduce the additional spend.

The original assembled-board assessment is preserved in [commit 04017fc](https://github.com/alkhameri/iotcam/commit/04017fca44d9e522d6493ca8b18ac2ea20e61aa6); its Pmod wiring is not the current TXU wiring plan.
