# ESP32-S3 wiring and Instagram setup

Updated November 24, 2026. The owner is using ESP32 instead of nRF7002 DK and has agreed to switch Instagram to Creator for official publishing. This supersedes the Nordic-first and personal-account-only decisions. The [PC uploader](bench-software.md) is implemented and tested with fake services; matching USB bench firmware now implements capture/filter review/confirm and preview; firmware was flashed November 24 and peripheral initialization/PSRAM allocation pass. Capture returned a 0xFFFFFF-byte FIFO length, and later boots repeatedly reported brownout resets. The owner confirms camera VCC is now on the labeled 5V header and OLED VCC on 3V3, and reports all jumpers checked against the vendor diagram; latest reset/idle checks read camera ID/status all 00 and stop with Camera SPI/power. Voltage and wiring checks remain; no photo has been published.

## Hardware identification

| Item | Evidence | Remaining check |
| --- | --- | --- |
| ESP32-S3 N16R8 | Owner marking; esptool 5.6.0 identified S3 revision v0.2, embedded 8 MB PSRAM and 16 MB quad flash on COM11 | Exact carrier/regulator and peripheral current; 8 MB PSRAM detected and all image buffers allocated after flashing |
| GME12864-11-12-13 V3.22 | Owner marking; manufacturer specifies SSD1306, 128 x 64 monochrome, four-pin I2C, 3.3-5 V module supply | I2C acknowledgment and driver initialization pass; owner can read the error text; preview not validated |
| Arducam Mega 5 MP | Owner reports purchased and on hand | Sensor ID 0x85 detected; first capture failed; autofocus SKU and successful capture remain unverified; do not buy again |

The USB bridge is CH343. `esptool --port COM11 --no-stub flash-id` entered the ROM loader and reset the board afterwards; it did not write or erase flash. COM numbers can change. The owner subsequently confirmed camera, display and one-button wiring November 24 and authorized flashing. The replacement firmware boots successfully; the physical button triggers capture but the first attempt failed. See the [flash and validation record](bench-software.md#first-flash-november-24-2026).

## Wiring

Unplug USB while wiring. These are **GPIO numbers / board labels**, not physical header positions. Use short wires and common ground. This is an S3 allocation, not the older ESP32 GPIO18/19/23 example.

### Arducam Mega: six wires, SPI

Hold the camera as shown in Arducam's B0401 connector image, looking into its six-pin socket with the lens on top. The table below follows the image from left to right. These are positions in that view, not ESP32 header positions. The supplied product image does not confirm the owned camera's SKU. [Vendor connector diagram and guide](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-Quick-Start-Guide/#hardware-connection).

| Position in image | Mega label | ESP32-S3 label | Role |
| --- | --- | --- | --- |
| Leftmost | VCC | Labeled 5V / USB supply | Owner confirms connected; actual voltage unmeasured |
| Second | GND | GND / G | Common ground |
| Third | SCK / SCLK | GPIO12 / 12 | Clock |
| Fourth | MISO | GPIO13 / 13 | Camera to ESP32 |
| Fifth | MOSI | GPIO11 / 11 | ESP32 to camera |
| Rightmost | CS | GPIO10 / 10 | Camera select |

Match the camera connector view, not wire colors or the opposite end of an unplugged cable. MISO connects to the firmware's MISO GPIO13 and MOSI to MOSI GPIO11; do not cross them. The guide's ESP32 Node column lists default GPIO18/19/23/17, whereas this S3 firmware explicitly uses SCK12/MISO13/MOSI11/CS10. The guide itself says connections depend on the code settings.

The Mega needs no separate camera I2C wires. Use Arducam's **Mega** library, not `esp32-camera`, which serves a different raw-sensor interface. Firmware uses `SPI.begin(12, 13, 11, 10)` and camera CS 10; ensure library initialization preserves these pins. The vendor recommends SPI mode 0 at 8 MHz. A 1 MHz diagnostic trial was inconclusive and the current build restores 8 MHz. Latest reset/idle checks read ID/status/FIFO all 00 and stop with Camera SPI/power; verify camera power and six jumpers before judging SPI speed. [Wiring guide](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-Quick-Start-Guide/), [camera specifications](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-5MP/), [timing note](https://cdn.arducam.com/downloads/datasheet/Arducam_MEGA_SPI_Camera_Application_Note.pdf).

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

The initial 3.3 V camera supply followed Arducam's ESP32 wiring. On November 24, capture reported an invalid 0xFFFFFF-byte FIFO length and a later four-second boot log contained 137 `BROWNOUT_RST` messages. The user subsequently confirms camera VCC is on the labeled 5V pin, OLED VCC on 3V3, and jumpers checked against the vendor image. Always unplug USB before changing wiring. Actual voltage at the camera and jumper continuity have not been measured. The Mega supports 3.3 V/5 V VCC; changing its supply does not authorize 5 V on ESP32 GPIO. Regulator overload, USB voltage drop and wiring faults have not yet been distinguished by measurement. Its specified consumption is up to 1 W, so check the actual board regulator's capacity and rail under camera plus Wi-Fi load. Its spare current is unverified. If inadequate, use a verified external regulated 3.3 V supply for camera VCC, join grounds and leave its output separate from the ESP32's 3V3 output. An owned fixed 3.3 V MP1584EN could serve after output measurement; ownership is not assumed. Never power the camera from GPIO. The Mega also accepts 5 V VCC, but ESP32 GPIO must not receive 5 V. No Nordic TI translators are needed here.

Use the owner's **one normally-open momentary button**, connecting **GPIO4 to GND**. GPIO5 is unused; no second button is needed.

The owner's physical arrangement uses GPIO6 as a junction:

```text
GPIO4 ---- normally-open button ---- GPIO6 ---- jumper ---- actual GND
```

GPIO6 is an ordinary GPIO on the ESP32-S3 and unused by the camera/OLED allocation. Firmware explicitly reserves it as **INPUT** with no pull-up, before initializing peripherals. The separate wire to an actual GND header pin provides ground; GPIO6 alone does not. Never configure this grounded GPIO6 as an output HIGH or assign it to another peripheral. This firmware is now flashed. Unplug USB before changing wiring. If replacing it with other firmware, disconnect the ground jumper unless that firmware also keeps GPIO6 as an input; an output HIGH would conflict with the ground connection. [ESP32-S3 GPIO roles and configuration](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gpio.html).

Use two button terminals that are connected only while pressed; a permanent internal connection would hold GPIO4 low. The owner confirms connection and a physical press reaches capture; filter cycling and long-press confirmation still need a successful photo.

| Gesture | Behavior |
| --- | --- |
| Initial press | Capture one photo immediately after debounce |
| Short press during review | On release, cycle Original -> Rio -> Paris -> New York -> Pixel -> Original on that same photo |
| Fresh hold for 1.5 seconds during review | Confirm and upload the selected version once; do not advance the filter |
| Fresh hold while awaiting PC receipt | Retransmit the same confirmed photo/ID |

Release the initial capture press before reviewing. Holding it through capture cannot confirm upload. Short presses take effect on release so starting a long press does not change the filter. The firmware uses an internal pull-up and 35 ms debounce; no external pull-up is required for short bench wiring. On a four-leg tactile switch, the two legs on each internal side are already connected: use one terminal from each side that becomes connected only when pressed. EN/reset and BOOT are not this control. Cancel/discard and sleep remain separate design work.

The selected JPEG must be rendered before confirmation is accepted. Each filter starts from the unchanged original, rather than accumulating edits. Show the filter name and a letterboxed monochrome preview after every change. The capture is private/local while reviewing; only confirmation queues publication. This supersedes the historical automatic-on-first-shutter behavior.

The OLED can show status/menu text and a monochrome composition thumbnail, **not accurate color-filter preview**. It has no microSD socket. A durable camera-side offline queue needs a deliberate flash partition or separate SD interface; camera FIFO and PSRAM are volatile. Flashing installed the bench partition table; the FAT region is not mounted or formatted, and no SD card was changed.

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

Proposed wireless path: **Mega -> ESP32-S3 -> Wi-Fi -> this PC's durable queue -> Cloudinary JPEG URL -> PostPeer -> Instagram**. A USB bench transport can validate the same queue before wireless provisioning. Cloudinary hosts images, not our worker. The PC must remain awake and online, with USB connected for the current bench path; the future Wi-Fi path also needs network reachability. No Pi is required; use the selected PostPeer plan within its quota; remote use needs a reachable backend or later deployment.

Account setup and owner-confirmed wiring permitted flashing on November 24. Remaining validation:

1. The [bench firmware](bench-software.md#firmware-and-controls) is built and flashed. PSRAM allocation, readable OLED text and Mega identification pass. Diagnose the first capture failure before validating filters or publishing.
2. Capture/inspect a 2592 x 1944 JPEG (or 2592 x 1936 for that Mega revision). Validate the implemented capture/review/confirm state machine, 1080 x 810 posting-copy filters and OLED preview. Preserve the original on PC receipt.
3. Validate the implemented [USB receiver and PC queue](bench-software.md); add an authenticated receiver for the later wireless transport. The USB receiver durably saves captures before acknowledging receipt. Distinguish queued, delivered, posted, failed and needs-login.
4. Verify the connected PostPeer account, upload the confirmed posting JPEG to Cloudinary, and submit `POST /v1/posts` with a stable `idempotencyKey`. Save `postId` and poll `GET /v1/posts/{postId}`. HTTP 202 can represent pending, publishing or failed; only a confirmed Instagram result means posted. Retry the same request/key after an uncertain timeout; do not create a new post ID locally.
5. After capture/filter/USB publication works, implement and test Wi-Fi, recovery and sleep. The previous flash is backed up locally; any flash dump may contain secrets and must stay ignored.

Chip/flash identification, read-only service authentication, firmware writing, peripheral initialization and PSRAM buffer allocation are tested. The first button-triggered capture failed; capture, preview and publication remain unvalidated. The [active BOM](../bom.csv) records owned hardware and unresolved storage/power needs. The historical $39 Nordic allowance is not an ESP32 completion estimate.
