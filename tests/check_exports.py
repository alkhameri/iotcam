"""Exercise the actual C++ controls/transforms/codecs on synthetic camera JPEGs."""
import argparse
import hashlib
import os
import random
from pathlib import Path
import subprocess
from PIL import Image, ImageChops, ImageDraw, ImageFont, ImageOps, ImageStat

repo = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--binary", type=Path, default=repo / "build" / ("test_firmware.exe" if os.name == "nt" else "test_firmware"))
parser.add_argument("--sample", type=Path, action="append", default=[], help="Also render a local sample photo; generated files stay under build/")
args = parser.parse_args()
binary = args.binary.resolve()
root = repo / "build/photo-tests"
root.mkdir(parents=True, exist_ok=True)
names = subprocess.check_output([str(binary), "--list-filters"], text=True).splitlines()
assert names == ["Original", "Rio", "Paris", "New York", "Pixel", "Golden", "Coast", "Rose", "Film", "Dusk", "Edges"]
cases = [("1944", 1944, False, None), ("1936", 1936, False, None), ("1944-noise", 1944, True, None)]
cases += [(f"sample-{index}", 1944, False, sample) for index, sample in enumerate(args.sample)]
for case, height, noisy, sample in cases:
    source = root / f"original-{case}.jpg"
    if sample:
        with Image.open(sample) as incoming:
            # A visual comparison fixture, not a claim of native 5 MP detail.
            image = ImageOps.fit(ImageOps.exif_transpose(incoming).convert("RGB"), (2592, height), method=Image.Resampling.LANCZOS)
            image.save(source, quality=90)
    elif noisy:
        # Reproduce detailed camera images larger than the former 2.5 MiB limit.
        image = Image.frombytes("RGB", (2592, height), random.Random(42).randbytes(2592*height*3))
        image.save(source, quality=70)
        assert 2560*1024 < source.stat().st_size < 3584*1024
    else:
        image = Image.new("RGB", (2592, height))
        image.putdata([(x*255//2591, y*255//(height-1), ((x//120+y//120) % 2)*160+30)
                       for y in range(height) for x in range(2592)])
        image.save(source, quality=90)
    subprocess.run([str(binary), str(source), str(root / f"export-{case}")], check=True)
    hashes = []
    for selected in range(len(names)+1):
        path = root / f"export-{case}-{selected}.jpg"
        with Image.open(path) as result:
            result.load()
            assert result.size == (1080, 810)
            if selected in (names.index("New York"), names.index("Edges")):
                red, green, blue = result.split()
                assert ImageStat.Stat(ImageChops.difference(red, green)).mean[0] < 5
                assert ImageStat.Stat(ImageChops.difference(blue, green)).mean[0] < 5
        hashes.append(hashlib.sha256(path.read_bytes()).hexdigest())
    assert len(set(hashes[:-1])) == len(names) and hashes[0] == hashes[-1]
    # Show actual C++/JPEG output, not a Python approximation of the presets.
    sheet = Image.new("RGB", (360*4, (270+32)*3), "#16181b")
    draw = ImageDraw.Draw(sheet)
    font = ImageFont.load_default(size=20)
    for selected, name in enumerate(names):
        x, y = (selected % 4)*360, (selected // 4)*302
        with Image.open(root / f"export-{case}-{selected}.jpg") as result:
            sheet.paste(result.resize((360, 270), Image.Resampling.LANCZOS), (x, y+32))
        draw.text((x+10, y+5), name, font=font, fill="white")
    sheet.save(root / f"contact-{case}.jpg", quality=92)
    print(f"Camera fixture {case} ({source.stat().st_size} bytes): {len(names)} distinct filters, valid JPEGs, monochrome New York/Edges, exact wrap to Original")
