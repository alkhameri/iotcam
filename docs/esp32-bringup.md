# ESP32-S3 wiring and Instagram setup

Updated November 25, 2026. Active hardware is ESP32-S3 N16R8, Mega 5 MP and SSD1306 GME12864 OLED. Creator/PostPeer/Cloudinary setup works: three owner-confirmed photos were published via USB/PC, followed by the first standalone Wi-Fi publication on November 25. The owner confirmed the OLED success message and the device reported an empty queue; see the [publication record](portable-setup.md#first-standalone-publication-november-25). The owner now reports the camera working from another ESP32 3V3 pin, with STM32 removed; see the [power correction](portable-setup.md#current-camera-power-november-25). The owner requires no-PC operation through an iPhone hotspot; see [portable setup](portable-setup.md) for direct HTTPS firmware, local flash storage, battery requirements and GPIO5 haptics. The earlier USB-only credential/transport restriction is superseded for this own-device experiment.

## Hardware identification

| Item | Evidence | Remaining check |
| --- | --- | --- |
| ESP32-S3 N16R8 | Owner marking; esptool 5.6.0 identified S3 revision v0.2, embedded 8 MB PSRAM and 16 MB quad flash on COM11 | Exact carrier/regulator and peripheral current; 8 MB PSRAM detected and all image buffers allocated after flashing |
| GME12864-11-12-13 V3.22 | Owner marking; manufacturer specifies SSD1306, 128 x 64 monochrome, four-pin I2C, 3.3-5 V module supply | I2C acknowledgment and driver initialization pass; owner confirms text, photo preview and filter cycling work; monochrome only |
| Arducam Mega 5 MP | Owner reports purchased and on hand | ID 0x85; two 2592 x 1944 captures and first standalone publication pass on current ESP32 3V3 camera supply; autofocus SKU remains unconfirmed; do not buy again |

The USB bridge is CH343. `esptool --port COM11 --no-stub flash-id` entered the ROM loader and reset the board afterwards; it did not write or erase flash. COM numbers can change. The owner subsequently confirmed camera, display and one-button wiring November 24 and authorized flashing. The camera application is restored after the temporary SPI probe; startup, physical capture and filter previews passed November 24 with the separate STM32 camera supply; the November 25 power correction below supersedes that supply. See the [flash and validation record](bench-software.md#first-flash-november-24-2026).

The November 25 Mac connection instead enumerates the ESP32's **native USB 303A:1001** at `/dev/cu.usbmodem101`. A native-console application is now installed for logs and commands on that connector, after a full backup and application-only update. Use [the current validation record](portable-setup.md#native-usb-console-validation-november-25); the default build still targets UART0/CH343. Identify the active port by its enumerated device, not connector orientation alone.

## Wiring

Unplug both boards' USB cables while wiring. These are **GPIO numbers / board labels**, not physical header positions. Use short wires and common ground. This is an S3 allocation, not the older ESP32 GPIO18/19/23 example.

### Arducam Mega: six wires, SPI

Hold the camera as shown in Arducam's B0401 connector image, looking into its six-pin socket with the lens on top. The table below follows the image from left to right. These are positions in that view, not ESP32 header positions. The supplied product image does not confirm the owned camera's SKU. [Vendor connector diagram and guide](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-Quick-Start-Guide/#hardware-connection).

| Position in image | Mega label | Connection / board label | Role |
| --- | --- | --- | --- |
| Leftmost | VCC | ESP32 **3V3 supply pin** that the owner moved to on November 25 | Owner reports camera working; exact physical position and voltage unmeasured; **not 5VIN** |
| Second | GND | ESP32 GND / G | Common camera/ESP32 ground; STM32 removed |
| Third | SCK / SCLK | GPIO12 / 12 | Clock |
| Fourth | MISO | GPIO13 / 13 | Camera to ESP32 |
| Fifth | MOSI | GPIO11 / 11 | ESP32 to camera |
| Rightmost | CS | GPIO10 / 10 | Camera select |

Match the camera connector view, not wire colors or the opposite end of an unplugged cable. MISO connects to the firmware's MISO GPIO13 and MOSI to MOSI GPIO11; do not cross them. The guide's ESP32 Node column lists default GPIO18/19/23/17, whereas this S3 firmware explicitly uses SCK12/MISO13/MOSI11/CS10. The guide itself says connections depend on the code settings.

The owner's later board photo identifies the power header as **5VIN**, with an IN-OUT jumper footprint matching the YD family's input-isolation circuit. Do not assume it supplies USB 5 V. See [the power explanation](portable-setup.md#why-the-esp32-power-pin-did-not-run-the-camera).

The Mega needs no separate camera I2C wires. Use Arducam's **Mega** library, not `esp32-camera`, which serves a different raw-sensor interface. Firmware uses `SPI.begin(12, 13, 11, 10)` and camera CS 10; ensure library initialization preserves these pins. The vendor recommends SPI mode 0 at 8 MHz. A 1 MHz diagnostic trial was inconclusive and the current build restores 8 MHz. With camera VCC on the separate STM32 5V output, the register probe passes at both speeds and the main application captures successfully at 8 MHz. [Wiring guide](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-Quick-Start-Guide/), [camera specifications](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-5MP/), [timing note](https://cdn.arducam.com/downloads/datasheet/Arducam_MEGA_SPI_Camera_Application_Note.pdf).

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

**Current, November 25:** camera VCC is on the owner's working ESP32 3V3 supply pin, camera GND is common with ESP32 GND, and STM32 is removed. Keep SPI on the GPIOs above and OLED VCC on 3V3. Unplug power before wiring changes. 5VIN accepts external power for the board; do not use it as a USB-fed camera output in the unmodified input-isolated configuration.

The initial 3V3 connection produced failures/brownouts, and the subsequent 5VIN connection produced zero register reads. The separate STM32 USB 5V supply restored capture on November 24; it is historical diagnostic evidence, not the current wiring recommendation. The owner then moved to another 3V3 connection and reports success. The original 3V3 failure's exact cause remains unmeasured; a different header connection does not establish a separate regulator or extra current capacity.

For reference, the earlier STM32 USB enumeration exposed ST-LINK on COM10 and mass-storage label `NOD_C031C6`; a later owner photo confirmed NUCLEO-C031C6/MB1717. ST documents its USB-fed **5V output** at CN6 pin 5 or CN7 pin 18, default JP5 STLK [1-2], and 500 mA total after successful enumeration. No STM32 firmware or jumper changes were made. [ST UM2953, sections 6.5.1-6.5.2](https://www.st.com/resource/en/user_manual/um2953-stm32c0-nucleo64-board-mb1717-stmicroelectronics.pdf).

The Mega accepts 3.3 V/5 V VCC and specifies up to 1 W consumption; its SPI signals still use 3.3 V logic. Never apply 5 V to ESP32 GPIO or power the camera from a GPIO. No Nordic TI translators are needed here. The owner has no multimeter: neither supply voltage/current nor the faulty part of the original power path has been measured. The separate supply restored register communication and capture, but does not establish long-term power margin or a final portable supply design. See the [bench results](bench-software.md#separate-stm32-usb-supply).

Use the owner's **one normally-open momentary button**, connecting **GPIO4 to GND**. GPIO5 now controls the V919 motor module; no second button is needed.

The owner's physical arrangement uses GPIO6 as a junction:

```text
GPIO4 ---- normally-open button ---- GPIO6 ---- jumper ---- actual GND
```

GPIO6 is an ordinary GPIO on the ESP32-S3 and unused by the camera/OLED allocation. Firmware explicitly reserves it as **INPUT** with no pull-up, before initializing peripherals. The separate wire to an actual GND header pin provides ground; GPIO6 alone does not. Never configure this grounded GPIO6 as an output HIGH or assign it to another peripheral. This firmware is now flashed. Unplug USB before changing wiring. If replacing it with other firmware, disconnect the ground jumper unless that firmware also keeps GPIO6 as an input; an output HIGH would conflict with the ground connection. [ESP32-S3 GPIO roles and configuration](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gpio.html).

Use two button terminals that are connected only while pressed; a permanent internal connection would hold GPIO4 low. The owner confirms photo preview and filter cycling work after capture. Long-press confirmation passed for three USB/PC publications and the first standalone hotspot publication; detailed results are in the portable guide.

| Gesture | Behavior |
| --- | --- |
| Initial press | Capture one photo immediately after debounce |
| Short press during review | On release, cycle Original -> Rio -> Paris -> New York -> Pixel -> Golden -> Coast -> Rose -> Film -> Dusk -> Edges -> Original on that same photo |
| Fresh hold for 1.5 seconds during review | Confirm and upload the selected version once; do not advance the filter |
| Fresh hold while awaiting PC receipt | Retransmit the same confirmed photo/ID |

Release the initial capture press before reviewing. Holding it through capture cannot confirm upload. Short presses take effect on release so starting a long press does not change the filter. The firmware uses an internal pull-up and 35 ms debounce; no external pull-up is required for short bench wiring. On a four-leg tactile switch, the two legs on each internal side are already connected: use one terminal from each side that becomes connected only when pressed. EN/reset and BOOT are not this control. Cancel/discard and sleep remain separate design work.

The selected JPEG must be rendered before confirmation is accepted. Each filter starts from the unchanged original, rather than accumulating edits. Show the filter name and a letterboxed monochrome preview after every change. The capture is private/local while reviewing; only confirmation queues publication. This supersedes the historical automatic-on-first-shutter behavior.

The November 25 [filter expansion](filters.md) strengthens Rio and adds five color looks plus medium-scale Edges. The menu above describes that update; see [installation/physical validation](portable-setup.md#expanded-filter-set-november-25) before assuming it is installed on another device.

The OLED can show status/menu text and a monochrome composition thumbnail, **not accurate color-filter preview**. It has no microSD socket. The standalone firmware uses the existing storage partition as LittleFS for confirmed originals, posting copies and job records. It initializes only a wholly erased partition and refuses to reformat nonblank data on mount failure. The [November 25 retention update](portable-setup.md#automatic-cleanup-after-publication-november-25) removes both local JPEGs after confirmed publication, including older posted captures; pending/failed jobs remain saved. Unconfirmed reviews and captures rejected by the storage space check remain only in volatile PSRAM. No SD card was changed.

## Account setup: official publishing to your Creator account

### 1. Switch Instagram to Creator

In the Instagram profile menu, find **Account type and tools**, then **Switch to professional account**, then **Creator** (wording can vary). Professional accounts are public. Keep normal account security/2FA enabled; no Instagram password belongs in the device or chat. [Professional accounts](https://help.instagram.com/502981923235522), [Meta overview](https://developers.facebook.com/documentation/instagram-platform/overview).

### 2. Connect Instagram through PostPeer (current choice)

The owner chose PostPeer on November 24 because Meta developer phone verification is blocked. Use PostPeer's default hosted Instagram connection, not its optional bring-your-own-Meta-app mode. This keeps the Creator requirement but removes the need to register our own Meta app for the prototype. The earlier direct-Meta route is a future alternative, not the current setup.

1. Sign in to the [PostPeer dashboard](https://www.postpeer.dev/dashboard) and connect Instagram. Alternatively our local setup command can obtain the authorization URL from `GET /v1/connect/instagram` and open it in the browser.
2. Sign in to the intended Creator account and approve access. PostPeer handles the OAuth callback; the Instagram password does not go into the ESP32. Standalone firmware uses the separately provisioned PostPeer API key.
3. List `GET /v1/connect/integrations`, select the `platform: instagram` integration, and save its `id` as `POSTPEER_ACCOUNT_ID` in ignored `.env`. This is a PostPeer integration ID, not the Meta numeric user ID.
4. Keep the service connected and check its quota. Free credits are limited; do not assume unlimited publishing or purchase an upgrade automatically.

Requests use `x-access-key` against `https://api.postpeer.dev`. The saved API key passed `GET /v1/health/auth` on November 24. The owner then completed Instagram authorization. A later read-only check found one Creator integration, and its ID was saved locally. Authentication/connection success alone does not establish successful publication.

Sources: [Instagram requirements and request](https://www.postpeer.dev/docs/platforms/instagram), [connection flow](https://www.postpeer.dev/docs/social-accounts/connect), [credit usage](https://www.postpeer.dev/docs/usage).

### 3. Cloudinary image hosting

Cloudinary credentials are kept in ignored `.env` and, for standalone use, provisioned into device NVS. Authentication, three selected-JPEG uploads through USB/PC, and the first standalone selected-JPEG upload/publication passed. Both uploaders make signed uploads and pass the public HTTPS URL to PostPeer; no unsigned preset is needed. Originals are never uploaded by this path; the new retention policy removes camera-local copies after confirmed Instagram publication.

The free Image and Video APIs plan has usage limits; see [pricing](https://cloudinary.com/pricing). Cloudinary hosts images, not the uploader. Keep posting copies available while publication is pending; deleting a URL early can break posting. Cleanup and quota monitoring need implementation.

Sources: [credential setup](https://cloudinary.com/documentation/dev_kickstart_acct_setup), [signed uploads](https://cloudinary.com/documentation/upload_images), [authenticated ping](https://cloudinary.com/documentation/admin_api#ping).

### 4. Local configuration

[.env.example](../.env.example) lists placeholder fields. The supplied PostPeer and Cloudinary credentials are already in the ignored root `.env`; do not overwrite that file with the example. `POSTPEER_ACCOUNT_ID` is filled after the account connection. The standalone experiment provisions Wi-Fi and service credentials into ESP32 NVS over USB. They remain outside source/Git; unencrypted flash does not protect against physical extraction. Keep the existing .env values. See [provisioning](portable-setup.md#provision-and-operate).

## Implementation and flashing sequence

Current standalone path: **Mega -> ESP32 flash queue -> Wi-Fi/iPhone hotspot -> Cloudinary -> PostPeer -> Instagram**. No PC publisher is needed after provisioning. The USB/PC path remains a tested fallback. Cloudinary hosts posting JPEGs; PostPeer handles Instagram publication. See [portable setup](portable-setup.md) for the current implementation, validation and power limitations.

Account setup and owner-confirmed wiring permitted flashing November 24. PSRAM, OLED, 5 MP capture, filters, USB receipt and three USB/PC Instagram publications passed. The installed standalone firmware subsequently completed full 5 MP capture, Pixel review, flash save and direct hotspot publication on November 25. This uses the owner's working ESP32 3V3 camera connection, without STM32; the initial Wi-Fi brownout is historical. Brownout protection remains enabled. Electrical margin, power-loss recovery, phone downloads, motor feedback and battery/sleep behavior still need validation; see [portable results](portable-setup.md#validation-and-limits).

The original flash is backed up locally; all dumps can contain credentials and must stay ignored. The [active BOM](../bom.csv) records owned hardware and missing battery circuitry. The historical $39 Nordic allowance is not an ESP32 completion estimate.
