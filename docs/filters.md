# Camera filters

November 25, 2026: five new color looks and an edge detector extend the existing presets, and Rio is substantially stronger. These are original camera looks; they do not reproduce Instagram's proprietary filters exactly.

Each selection starts from the unchanged 5 MP original. The camera applies the filter to a separate **1080 x 810** posting JPEG and derives its monochrome OLED thumbnail from that exact JPEG. Only a fresh **1.5-second hold** confirms publication. The OLED cannot show the color differences; use the full JPEG to judge them.

Original preservation applies during review and queued publication. The owner's later November 25 [retention change](portable-setup.md#automatic-cleanup-after-publication-november-25) deletes both camera-local JPEGs after confirmed publication; it does not alter filter processing or the PC archive.

## Order and appearance

Short presses cycle through all eleven options, then return to Original. The on-screen counter uses the actual filter count. The original five indices are retained, and existing saved jobs keep their selected JPEG and filter name.

| Position | Filter | Look |
| --- | --- | --- |
| 1 | Original | Existing neutral posting copy |
| 2 | Rio | Stronger warm, vivid colors, brighter midtones and deeper contrast; increased from the previous subtle treatment |
| 3 | Paris | Existing soft, warm, muted look |
| 4 | New York | Existing contrasty monochrome |
| 5 | Pixel | Existing large pixel blocks |
| 6 | Golden | Amber highlights, warm midtones and slightly cool shadows |
| 7 | Coast | Cool blue/teal shadows, crisp color and gently warm highlights |
| 8 | Rose | Rosy midtones, pink highlights and softer shadows |
| 9 | Film | Faded blacks, muted color and olive/cream tones |
| 10 | Dusk | Deeper shadows, violet/blue tones and warm highlights |
| 11 | Edges | White contours on black, with fine texture suppressed |

The color looks use luminance tone curves and separate shadow/midtone/highlight color adjustments. Chroma is compressed at the RGB boundary to reduce independent channel clipping. They preserve the scene's composition and recognizable detail. Paris, New York and Pixel retain their earlier transforms.

## Edge scale

Edges uses **3 x 3 area reduction**, a **5 x 5 Gaussian blur** on that reduced image, and a **3 x 3 Sobel gradient**. The combined source footprint is **21 x 21 pixels at the 1080 x 810 posting size**. A soft threshold removes weak responses, and bilinear enlargement smooths the contours. This emphasizes medium and large boundaries without outlining every pixel of grain or JPEG texture. It is a luminance edge effect, not semantic object detection or an absolute object-size cutoff; low-contrast boundaries can disappear and some strong fine features can remain.

The two 360 x 270 grayscale planes use **194,400 bytes of the existing posting buffer**, before JPEG encoding starts. No extra full-frame allocation or hardware is needed; the fixed PSRAM allocation remains 7,762,304 bytes. Row callbacks feed the watchdog/yield during filtering. A failed workspace check leaves the image untouched and prevents confirmation of a stale posting copy.

## Validation and comparisons

The full offline suite passes: ten Python queue tests, native camera/publication/control checks, all eleven filter exports from both supported 5 MP dimensions and a 2.79 MB noisy JPEG, exact wrap back to Original, and unchanged original bytes. New checks cover color range and tonal detail, Rio's stronger change on representative swatches, preservation of medium/large edges, suppression of one-pixel texture/dots, image/scratch boundaries, and rejection of insufficient workspace. AddressSanitizer and UndefinedBehaviorSanitizer also pass for the filter checks. The PC USB fallback accepts and preserves every new filter name.

The native-USB firmware builds at **1,372,856 bytes** application usage and **76,684 bytes** static internal RAM. Application SHA-256: `955722b05848f9dc3e03ae795a9c6be7cbb96da23f954bc1d0074b08b4c8ed2f`. It is now installed after a fresh full backup and successful application/preserved-region verification. Startup passes with saved settings and photo storage retained. Physical review status is tracked in [portable setup](portable-setup.md#expanded-filter-set-november-25); offline comparisons do not establish device latency or owner approval of the new looks.

Generate a contact sheet using the actual C++ filter/JPEG pipeline, with no network upload:

```sh
.venv/bin/python scripts/test-firmware.py
.venv/bin/python tests/check_exports.py --sample /path/to/local-photo.jpg
```

The optional sample is cropped/resized to a synthetic 2592 x 1944 input for exercising the pipeline, not to create real 5 MP detail. Outputs stay under ignored `build/photo-tests/`, including `contact-sample-0.jpg` and individual exports. Do not commit private sample images or their outputs.

Visual review used the public scikit-image **coffee** photograph (Rachel Michetti, CC0) and **astronaut** photograph (NASA, public domain), in addition to synthetic fixtures. Coffee and portrait contact sheets showed distinct color treatments, a noticeably stronger Rio, and recognizable contours. [Sample descriptions and licensing](https://scikit-image.org/docs/stable/api/skimage.data.html). Those source images and generated comparisons remain outside Git.
