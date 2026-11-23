# ESP32-S3 wiring and Instagram setup

Updated November 23, 2026. The owner is using ESP32 instead of nRF7002 DK and has agreed to switch Instagram to Creator for official publishing. This supersedes the Nordic-first and personal-account-only decisions. Firmware and the uploader still need implementation; nothing has been flashed or published.

## Hardware identification

| Item | Evidence | Remaining check |
| --- | --- | --- |
| ESP32-S3 N16R8 | Owner marking; esptool 5.6.0 identified S3 revision v0.2, embedded 8 MB PSRAM and 16 MB quad flash on COM11 | Exact carrier/regulator and peripheral current; PSRAM allocation needs a firmware test |
| GME12864-11-12-13 V3.22 | Owner marking; manufacturer specifies SSD1306, 128 x 64 monochrome, four-pin I2C, 3.3-5 V module supply | Match GND/VCC/SCL/SDA silkscreen and scan address |
| Arducam Mega 5 MP | Owner reports purchased and on hand | Exact revision/autofocus SKU and successful capture; do not buy again |

The USB bridge is CH343. `esptool --port COM11 --no-stub flash-id` entered the ROM loader and reset the board afterwards; it did not write or erase flash. COM numbers can change. The camera and display are not connected yet.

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

The Mega needs no separate camera I2C wires. Use Arducam's **Mega** library, not `esp32-camera`, which serves a different raw-sensor interface. Configure `SPI.begin(12, 13, 11, 10)` and camera CS 10 in the eventual firmware; ensure library initialization preserves these pins. Use SPI mode 0, starting conservatively before validating the vendor's 8 MHz rate. [Wiring guide](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-Quick-Start-Guide/), [camera specifications](https://docs.arducam.com/Arduino-SPI-camera/MEGA-SPI/MEGA-5MP/), [timing note](https://cdn.arducam.com/downloads/datasheet/Arducam_MEGA_SPI_Camera_Application_Note.pdf).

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

An optional shutter button can connect GPIO4 to GND, with pull-up, debounce and wake configuration in firmware. Initial bench capture can use a serial command. EN/reset is not a shutter.

The OLED can show status/menu text and a monochrome composition thumbnail, **not accurate color-filter preview**. It has no microSD socket. A durable camera-side offline queue needs a deliberate flash partition or separate SD interface; camera FIFO and PSRAM are volatile. No partition or SD card has been changed.

## Account setup: official publishing to your Creator account

### 1. Switch Instagram to Creator

In the Instagram profile menu, find **Account type and tools**, then **Switch to professional account**, then **Creator** (wording can vary). Professional accounts are public. Keep normal account security/2FA enabled; no Instagram password belongs in the device or chat. [Professional accounts](https://help.instagram.com/502981923235522), [Meta overview](https://developers.facebook.com/documentation/instagram-platform/overview).

### 2. Create the Meta developer app

Register at [Meta for Developers](https://developers.facebook.com/apps/). Use the documented **Instagram API with Instagram Login** route for this own-account prototype:

1. Create an app named `iotcam`. Meta's documented flow uses **Other**, then app type **Business**; app type is separate from the Instagram account being Creator.
2. Add the **Instagram** product; open **API setup with Instagram login**.
3. Add your Creator account for testing, complete login and accept any Instagram tester invitation shown.
4. Grant `instagram_business_basic` and `instagram_business_content_publish`.
5. Select **Generate token** for that account and save the Instagram User access token locally.

No linked Facebook Page is needed for this route. Own-account testing uses Standard Access with the appropriate app role; unrelated users require a separate Advanced Access/App Review deployment. [App creation](https://developers.facebook.com/documentation/instagram-platform/create-an-instagram-app), [Instagram Login](https://developers.facebook.com/documentation/instagram-platform/instagram-api-with-instagram-login), [access levels](https://developers.facebook.com/documentation/instagram-platform/overview).

Meta also now recommends **Unified Login** for new integrations. That separate setup uses a business portfolio, different permissions and `graph.facebook.com`. This guide deliberately uses the still-documented dashboard-token Instagram Login route with `graph.instagram.com`. If the dashboard only offers Unified Login, record the visible option so we can adapt; do not mix the two routes' tokens, scopes or IDs.

Dashboard tokens are documented as valid for 60 days; ordinary OAuth short-lived tokens last one hour. The backend will verify expiry and implement refresh before expiration. Refresh needs a valid long-lived token at least 24 hours old. The account ID can be obtained from `/me?fields=user_id,username`. [Token generation](https://developers.facebook.com/documentation/instagram-platform/instagram-api-with-instagram-login/get-started), [refresh rules](https://developers.facebook.com/documentation/instagram-platform/instagram-api-with-instagram-login/business-login).

### 3. Create a free Cloudinary account

Meta must fetch photo posts from a public image URL; a LAN address or file on this PC is insufficient. Cloudinary is the proposed image host, not a scheduling service; another public HTTPS image host could replace it.

1. Choose **Image and Video APIs — Free** at [Cloudinary](https://cloudinary.com/pricing), not the separate Assets/DAM trial. The checked plan is $0, no card required, with 25 monthly usage credits; it is not unlimited.
2. Open Console settings -> **API Keys** for the **cloud name**, **API key** and **API secret**.
3. Keep credentials on the computer. The backend will make signed uploads and pass the returned HTTPS JPEG URL to Meta; no unsigned upload preset is needed.

[Credential setup](https://cloudinary.com/documentation/dev_kickstart_acct_setup), [upload documentation](https://cloudinary.com/documentation/upload_images), [Meta public-media requirement](https://developers.facebook.com/documentation/instagram-platform/content-publishing).

Expose only posting copies, retaining originals locally. Keep the hosted copy available until Meta has fetched/published it; clean up afterwards to control storage usage.

### 4. Save credentials locally

Copy [.env.example](../.env.example) to `.env` in the repository root, then edit locally. Git ignores `.env`. Do not paste passwords/tokens/API secrets into chat or tracked files; report only which fields are ready.

Fill `INSTAGRAM_ACCESS_TOKEN`, `CLOUDINARY_CLOUD_NAME`, `CLOUDINARY_API_KEY`, `CLOUDINARY_API_SECRET`. `INSTAGRAM_USER_ID` can be discovered from the token. Wi-Fi provisioning will also need `WIFI_SSID` and `WIFI_PASSWORD`. An Instagram App Secret is unnecessary for initial dashboard-token testing; add it only if a later OAuth implementation needs it.

This template does not run software yet. Meta/Cloudinary credentials belong in the backend; the device needs Wi-Fi configuration and a separate limited upload credential.

## Implementation and flashing sequence

Proposed path: **Mega -> ESP32-S3 -> Wi-Fi -> this PC's durable queue -> Cloudinary JPEG URL -> Meta -> Instagram**. Cloudinary hosts images, not our worker. The PC must remain awake, online and reachable, initially on the same LAN as the camera. No Pi or paid scheduler is required; remote use needs a reachable backend or later deployment.

After account setup and wiring are ready:

1. Implement/build firmware for the memory variant; validate PSRAM, OLED text and camera identification.
2. Capture/inspect a 2592 x 1944 JPEG locally. Preserve it and create a separate supported posting copy (for example JPEG/sRGB 1080 x 1080). Local filters remain separate unfinished work.
3. Implement an authenticated receiver that durably saves captures before acknowledging receipt. Distinguish queued, delivered, posted, failed and needs-login.
4. Check account identity/permissions, upload a chosen posting copy, create/check a Meta media container and call `media_publish`. Save the returned media ID; reconcile uncertain timeouts before retrying to avoid duplicates.
5. Flash after the owner's account-and-wiring prerequisite is met; test capture, Wi-Fi, the agreed test publication, recovery and sleep. Review existing firmware/backup needs before replacement; any flash dump may contain secrets and must stay ignored.

Only chip/flash identification is tested. The [active BOM](../bom.csv) records owned hardware and unresolved storage/power needs. The historical $39 Nordic allowance is not an ESP32 completion estimate.
