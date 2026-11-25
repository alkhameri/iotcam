# ESP32-S3 wiring and Instagram setup

Updated November 24, 2026. The owner is using ESP32 instead of nRF7002 DK and has agreed to switch Instagram to Creator for official publishing. This supersedes the Nordic-first and personal-account-only decisions. The [PC uploader](bench-software.md) is implemented and tested with fake services; matching USB bench firmware now implements capture/filter review/confirm and preview; hardware validation remains; nothing has been flashed or published.

## Hardware identification

| Item | Evidence | Remaining check |
| --- | --- | --- |
| ESP32-S3 N16R8 | Owner marking; esptool 5.6.0 identified S3 revision v0.2, embedded 8 MB PSRAM and 16 MB quad flash on COM11 | Exact carrier/regulator and peripheral current; PSRAM allocation needs a firmware test |
| GME12864-11-12-13 V3.22 | Owner marking; manufacturer specifies SSD1306, 128 x 64 monochrome, four-pin I2C, 3.3-5 V module supply | Match GND/VCC/SCL/SDA silkscreen and scan address |
| Arducam Mega 5 MP | Owner reports purchased and on hand | Exact revision/autofocus SKU and successful capture; do not buy again |

The USB bridge is CH343. `esptool --port COM11 --no-stub flash-id` entered the ROM loader and reset the board afterwards; it did not write or erase flash. COM numbers can change. The owner reports camera and display wired November 24; the owner has one button, with its wiring not yet confirmed. Electrical operation has not been tested.

## Wiring

Unplug USB while wiring. These are **GPIO numbers / board labels**, not physical header positions. Use short wires and common ground. This is an S3 allocation, not the older ESP32 GPIO18/19/23 example.

### Arducam Mega: six wires, SPI

| Mega label | ESP32-S3 label | Role |
| --- | --- | --- |
| VCC | 3V3 | Regulated 3.3 V; see power check below |
| GND | GND / G | Common ground |
| CS | GPIO10 / 10 | Camera select |
| MOSI | GPIO11 / 11 | ESP32 to camera |
| SCK / SCLK | GPIO12 / 12 | Clock |
| MISO | GPIO13 / 13 | Camera to ESP32 |

The Mega needs no separate camera I2C wires. Use Arducam's **Mega** library, not `esp32-camera`, which serves a different raw-sensor interface. Firmware uses `SPI.begin(12, 13, 11, 10)` and camera CS 10; ensure library initialization preserves these pins. The bench build uses vendor SPI mode 0 at 8 MHz; reduce it if wiring tests show errors. [Wiring guide](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-Quick-Start-Guide/), [camera specifications](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-5MP/), [timing note](https://cdn.arducam.com/downloads/datasheet/Arducam_MEGA_SPI_Camera_Application_Note.pdf).

### GME12864-11-12-13 V3.22: four wires, I2C

| Display label | ESP32-S3 label |
| --- | --- |
| GND | GND / G |
| VCC / VDD | 3V3 |
| SCL / SCK | GPIO9 / 9 |
| SDA | GPIO8 / 8 |

Follow labels rather than left-to-right position. Use SSD1306 128 x 64 initialization and `Wire.begin(8, 9)`. Scan the I2C address; 0x3C is common, with 0x3D as an alternate. This four-pin module has no separate reset connection. Power at 3.3 V to keep its I2C pull-ups in the ESP32 voltage domain. [Manufacturer specifications](https://goldenmorninglcd.com/oled-display-module/0.96-inch-128x64-ssd1306-gme12864-11/).

GPIO8-13 are exposed on Espressif's [S3 DevKitC reference](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html). N16R8 identifies memory, not a carrier schematic; match the actual board labels. This allocation leaves USB GPIO19/20, UART GPIO43/44 and boot-strapping pins unused.

### Power, controls and storage

The 3.3 V camera supply follows Arducam's ESP32 wiring. Its specified consumption is up to 1 W, so check the actual board regulator's capacity and rail under camera plus Wi-Fi load. Its spare current is unverified. If inadequate, use a verified external regulated 3.3 V supply for camera VCC, join grounds and leave its output separate from the ESP32's 3V3 output. An owned fixed 3.3 V MP1584EN could serve after output measurement; ownership is not assumed. Never power the camera from GPIO. The Mega also accepts 5 V VCC, but ESP32 GPIO must not receive 5 V. No Nordic TI translators are needed here.

Use the owner's **one normally-open momentary button**, connecting **GPIO4 to GND**. GPIO5 is unused; no second button is needed.

The owner's proposed physical arrangement uses GPIO6 as a junction:

```text
GPIO4 ---- normally-open button ---- GPIO6 ---- jumper ---- actual GND
```

GPIO6 is an ordinary GPIO on the ESP32-S3 and unused by the camera/OLED allocation. Firmware explicitly reserves it as **INPUT** with no pull-up, before initializing peripherals. The separate wire to an actual GND header pin provides ground; GPIO6 alone does not. Never configure this grounded GPIO6 as an output HIGH or assign it to another peripheral. No firmware has been flashed yet. Because the existing firmware is unknown, leave the GPIO6-to-GND jumper disconnected for the first flash. After flashing this firmware, unplug USB, add the ground jumper, then reconnect power. This avoids grounding a pin that other firmware might drive HIGH. [ESP32-S3 GPIO roles and configuration](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gpio.html).

Use two button terminals that are connected only while pressed; a permanent internal connection would hold GPIO4 low. This wiring is proposed, not yet confirmed or electrically tested.

| Gesture | Behavior |
| --- | --- |
| Initial press | Capture one photo immediately after debounce |
| Short press during review | On release, cycle Original -> Rio -> Paris -> New York -> Pixel -> Original on that same photo |
| Fresh hold for 1.5 seconds during review | Confirm and upload the selected version once; do not advance the filter |
| Fresh hold while awaiting PC receipt | Retransmit the same confirmed photo/ID |

Release the initial capture press before reviewing. Holding it through capture cannot confirm upload. Short presses take effect on release so starting a long press does not change the filter. The firmware uses an internal pull-up and 35 ms debounce; no external pull-up is required for short bench wiring. On a four-leg tactile switch, the two legs on each internal side are already connected: use one terminal from each side that becomes connected only when pressed. EN/reset and BOOT are not this control. Cancel/discard and sleep remain separate design work.

The selected JPEG must be rendered before confirmation is accepted. Each filter starts from the unchanged original, rather than accumulating edits. Show the filter name and a letterboxed monochrome preview after every change. The capture is private/local while reviewing; only confirmation queues publication. This supersedes the historical automatic-on-first-shutter behavior.

The OLED can show status/menu text and a monochrome composition thumbnail, **not accurate color-filter preview**. It has no microSD socket. A durable camera-side offline queue needs a deliberate flash partition or separate SD interface; camera FIFO and PSRAM are volatile. No partition or SD card has been changed.

## Account setup: official publishing to your Creator account

### 1. Switch Instagram to Creator

In the Instagram profile menu, find **Account type and tools**, then **Switch to professional account**, then **Creator** (wording can vary). Professional accounts are public. Keep normal account security/2FA enabled; no Instagram password belongs in the device or chat. [Professional accounts](https://help.instagram.com/502981923235522), [Meta overview](https://developers.facebook.com/documentation/instagram-platform/overview).

### 2. Connect Instagram through PostPeer (current choice)

The owner chose PostPeer on November 24 because Meta developer phone verification is blocked. Use PostPeer's default hosted Instagram connection, not its optional bring-your-own-Meta-app mode. This keeps the Creator requirement but removes the need to register our own Meta app for the prototype. The earlier direct-Meta route is a future alternative, not the current setup.

1. Sign in to the [PostPeer dashboard](https://www.postpeer.dev/dashboard) and connect Instagram. Alternatively our local setup command can obtain the authorization URL from `GET /v1/connect/instagram` and open it in the browser.
2. Sign in to the intended Creator account and approve access. PostPeer handles the OAuth callback; credentials do not go into the ESP32.
3. List `GET /v1/connect/integrations`, select the `platform: instagram` integration, and save its `id` as `POSTPEER_ACCOUNT_ID` in ignored `.env`. This is a PostPeer integration ID, not the Meta numeric user ID.
4. Keep the service connected and check its quota. Free credits are limited; do not assume unlimited publishing or purchase an upgrade automatically.

Requests use `x-access-key` against `https://api.postpeer.dev`. The saved API key passed `GET /v1/health/auth` on November 24. The owner then completed Instagram authorization. A later read-only check found one Creator integration, and its ID was saved locally. Authentication/connection success alone does not establish successful publication.

Sources: [Instagram requirements and request](https://www.postpeer.dev/docs/platforms/instagram), [connection flow](https://www.postpeer.dev/docs/social-accounts/connect), [credit usage](https://www.postpeer.dev/docs/usage).

### 3. Cloudinary image hosting

The owner supplied Cloudinary credentials, saved only in ignored `.env`. A read-only authenticated `GET /ping` returned `status: ok` on November 24; no image was uploaded. The backend will make signed uploads of the chosen posting JPEG and pass the returned public HTTPS URL to PostPeer. No unsigned preset is needed. Originals stay local.

The free Image and Video APIs plan has usage limits; see [pricing](https://cloudinary.com/pricing). Cloudinary hosts images, not the uploader. Keep posting copies available while publication is pending; deleting a URL early can break posting. Cleanup and quota monitoring need implementation.

Sources: [credential setup](https://cloudinary.com/documentation/dev_kickstart_acct_setup), [signed uploads](https://cloudinary.com/documentation/upload_images), [authenticated ping](https://cloudinary.com/documentation/admin_api#ping).

### 4. Local configuration

[.env.example](../.env.example) lists placeholder fields. The supplied PostPeer and Cloudinary credentials are already in the ignored root `.env`; do not overwrite that file with the example. `POSTPEER_ACCOUNT_ID` is filled after the account connection. Service credentials stay on the PC, outside Git and firmware. Wi-Fi credentials will be needed for the later wireless transport; a USB bench path can use the already attached board without them.

## Implementation and flashing sequence

Proposed wireless path: **Mega -> ESP32-S3 -> Wi-Fi -> this PC's durable queue -> Cloudinary JPEG URL -> PostPeer -> Instagram**. A USB bench transport can validate the same queue before wireless provisioning. Cloudinary hosts images, not our worker. The PC must remain awake, online and reachable, initially on the same LAN as the camera. No Pi is required; use the selected PostPeer plan within its quota; remote use needs a reachable backend or later deployment.

After account setup and wiring are ready:

1. Build the [bench firmware](bench-software.md#firmware-and-controls) for the memory variant; after flashing, validate PSRAM, OLED text and camera identification.
2. Capture/inspect a 2592 x 1944 JPEG (or 2592 x 1936 for that Mega revision). Validate the implemented capture/review/confirm state machine, 1080 x 810 posting-copy filters and OLED preview. Preserve the original on PC receipt.
3. Validate the implemented [USB receiver and PC queue](bench-software.md); add an authenticated receiver for the later wireless transport. The USB receiver durably saves captures before acknowledging receipt. Distinguish queued, delivered, posted, failed and needs-login.
4. Verify the connected PostPeer account, upload the confirmed posting JPEG to Cloudinary, and submit `POST /v1/posts` with a stable `idempotencyKey`. Save `postId` and poll `GET /v1/posts/{postId}`. HTTP 202 can represent pending, publishing or failed; only a confirmed Instagram result means posted. Retry the same request/key after an uncertain timeout; do not create a new post ID locally.
5. Flash after the owner's account-and-wiring prerequisite is met; test capture, Wi-Fi, the agreed test publication, recovery and sleep. Review existing firmware/backup needs before replacement; any flash dump may contain secrets and must stay ignored.

Chip/flash identification and read-only service authentication are tested; capture, preview and publication are not. The [active BOM](../bom.csv) records owned hardware and unresolved storage/power needs. The historical $39 Nordic allowance is not an ESP32 completion estimate.
