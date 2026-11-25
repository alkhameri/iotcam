# Project workflow

## Version control

The owner wants every completed project change committed and pushed as it is added, including documentation and BOM changes. Treat this as an ongoing project preference; do not wait until the end of a larger task to publish completed increments.

- Read the working tree status before editing. Preserve unrelated work and commit only the changes belonging to the current task.
- Make a commit after each coherent, completed increment: a researched design decision, BOM update, feature, hardware revision, or fix. Do not leave completed work uncommitted at the end of a task.
- Run checks appropriate to the change and review the staged diff before committing. Documentation changes normally need link, arithmetic, and whitespace checks rather than new tests.
- Use clear commit subjects describing the actual change. Do not create empty commits, backdate commits, or split trivial edits merely to increase contribution counts.
- Push completed commits to the configured GitHub remote and tracking branch as part of the task. The owner has authorized this workflow; no repeated permission request is needed for routine commits and pushes.
- Preserve the existing branch workflow. This repository starts on `main`; if later work uses a feature branch, remember that its commits ordinarily count toward GitHub's contribution graph after reaching the default branch.
- Use the repository's configured author identity for `alkhameri`. Verify GitHub associates pushed commits with that account. Do not change global Git identity settings.
- Do not force-push or rewrite published history unless the owner explicitly requests it.
- Verify that the intended local commit is on the remote, then report a short summary and commit/repository link.

## Project records

- Keep `README.md`, `docs/low-power-architecture.md`, `docs/nordic-parts-list.md`, `docs/design.md`, `docs/parts-list.md`, `bom.csv`, `bom-nordic-reference.csv`, and `bom-pi-reference.csv` consistent as requirements and hardware choices change. `bom.csv` is the active ESP32 prototype; `bom-nordic-reference.csv` preserves the former Nordic kit and `bom-pi-reference.csv` preserves the Linux alternatives. Keep `docs/esp32-bringup.md` and `.env.example` consistent too.
- Distinguish proposed designs, vendor specifications, estimates, and measurements from tested implementation.
- Keep credentials, API tokens, Instagram sessions, Wi-Fi passwords, private photos, and generated build files out of Git. Commit documented configuration examples with placeholder values when useful.

## Existing hardware and constraints

- November 23 supersedes Nordic-first: active hardware is owned ESP32-S3 N16R8, Mega 5 MP and GME12864-11-12-13 V3.22 (SSD1306 I2C). esptool identified S3 v0.2, 16 MB flash and embedded 8 MB PSRAM on COM11 via CH343; nothing was flashed. Carrier power, PSRAM runtime and exact Mega autofocus SKU are unverified. See `docs/esp32-bringup.md` for OLED GPIO8/9 and camera GPIO10-13.
- The owner agreed November 23 to switch Instagram to Creator. November 24 switches publishing to PostPeer because direct Meta developer phone verification is blocked; retain the PC uploader and Cloudinary image hosting. PostPeer and Cloudinary credentials passed read-only authentication; the Creator integration was subsequently connected and its ID saved in .env; publication is untested. The PC USB receiver/queue/publisher is implemented; see docs/bench-software.md. The direct Meta app route is now an alternative. Store credentials in ignored `.env`, not chat, firmware source or Git. Personal-account-only is superseded.
- November 24: owner reports camera/OLED wired and owns one button; button wiring is not yet confirmed. The latest control choice supersedes the two-button design: use one normally-open button from GPIO4 to GND with an internal pull-up and 35 ms debounce; GPIO5 is unused. The owner proposes routing the button between GPIO4 and GPIO6, with a separate jumper from GPIO6 to real GND. Reserve GPIO6 as INPUT with no pull-up; never drive this grounded junction HIGH or use it for another peripheral. The button/ground wiring is not yet confirmed. For the first flash, keep the GPIO6-to-GND jumper disconnected because existing firmware is unknown; after flashing, unplug USB before adding the ground jumper. Initial press captures; short releases cycle the same photo with named monochrome preview; a fresh 1.5-second hold confirms upload once without advancing the filter. Require release after capture/processing so the initial held press cannot publish. A fresh long press while awaiting PC receipt retransmits the same immutable files/ID. Preserve the original and wrap filter selection.
- Flash after account setup and wiring are ready, as requested. OLED cannot provide color preview or the previous LCD's SD socket; camera-side durable offline storage remains unfinished. Bench firmware compiles for S3 N16R8 and implements local 1080x810 posting-copy filters/preview and USB transfer; full-resolution filtered masters, adjustable controls, wireless transport and sleep remain unfinished. Nothing has been flashed. The $39 Nordic allowance is not an ESP32 completion budget.

- For the Nordic reference only: the owner dislikes fine-pitch soldering but explicitly declined the $21-each assembled translator boards. The current choice is two TXU0304PWR and one TXU0104PWR on three inexpensive TSSOP-14, 0.65 mm-pitch adapters. Reuse matching owned adapters. Do not substitute costly assembled modules without a new request. The proposed common OE remains P1.03/D15 with a 10 kΩ pull-down.

- Historical Nordic display: iPistBit MSP3525, selected as “3.5inch IPS No Touch” on AliExpress, $9 item allowance plus observed $9.12 shipping. Use its 14-pin header and 5 V VCC; retain 1.8/3.3 V signal translation. Do not reuse the former Waveshare 15-pin cable/power mapping. See `docs/display-options.md`.

- November 16: the owner reports the Arducam Mega already purchased; actual price and exact 5 MP/autofocus SKU are unconfirmed. Do not buy it again. ESP32 was then an optional backup; November 23 makes ESP32 active. Retain TI translation for Nordic only. Cart items are pending, not owned; see `docs/cart-review-2026-11-16.md`.

- Already owned: nRF7002 DK, an STM32 Nucleo (owner reports C032C6; exact marking to confirm), DE10-Lite FPGA, OV2640 camera on a flat ribbon cable, 64 GB SD card, power bank, wall charger, and prototyping tools.
- The owned OV2640 is a roughly 2 MP parallel-output sensor module, not a confirmed SPI/FIFO carrier. It does not meet the retained 4 MP minimum or replace the selected Arducam Mega in the current BOM. Its ribbon pinout, power circuitry and connector remain unidentified; see `docs/owned-ov2640.md`. Do not infer SPI or Pi CSI compatibility from the sensor name or ribbon cable.
- Quick shutter wake, capture/upload/sleep, low standby power, and eventual custom PCB integration are priorities. The current direction is an ESP32-S3 plus buffered 5 MP SPI camera experiment, subject to local-filter and preview benchmarks. The three Pi BOMs are reference alternatives.
- The historical Nordic handheld BOM includes no Pi; an existing computer or separate server hosts the experimental Instagram adapter. The $39 remaining parts allowance excludes the already purchased Mega and optional ESP32 backup; it is not a validated full-feature camera or final battery/PCB BOM. Preserve 1.8 V to 3.3 V translation and avoid GPIO P1.10/D8, reserved for the radio switch in the reviewed board definition.
- Historical Nordic prototype buck: AliExpress MP1584EN, exact variant Black 3.3V, $6 allowance; see `docs/power-options.md`. Input is USB 5 V; output supplies camera and TI VCCB only. Display VCC stays on 5 V and TI VCCA on DK 1.8 V. Verify output before connecting loads. This is not the final low-standby regulator choice.
- A full RGB frame exceeding MCU RAM does not establish that JPEG capture or streaming processing is impossible. Keep capture, filtering, preview, and upload feasibility distinct.
- The Nucleo report likely means NUCLEO-C031C6, but do not record that as confirmed. The owned bank's electrical ratings/low-load behavior and SD card form factor remain unverified.
- The DE10-Lite remains an available development option, not the selected portable architecture. Distinguish modules retained on a custom PCB from circuits fully integrated at chip level.
