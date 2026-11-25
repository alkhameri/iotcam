"""Exercise the actual C++ controls/transforms/codecs on synthetic camera JPEGs."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
from PIL import Image, ImageChops, ImageStat

repo = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--binary", type=Path, default=repo / "build" / ("test_firmware.exe" if os.name == "nt" else "test_firmware"))
args = parser.parse_args()
binary = args.binary.resolve()
root = repo / "build/photo-tests"
root.mkdir(parents=True, exist_ok=True)
for height in (1944, 1936):
    source = root / f"original-{height}.jpg"
    image = Image.new("RGB", (2592, height))
    image.putdata([(x*255//2591, y*255//(height-1), ((x//120+y//120) % 2)*160+30)
                   for y in range(height) for x in range(2592)])
    image.save(source, quality=90)
    subprocess.run([str(binary), str(source), str(root / f"export-{height}")], check=True)
    hashes = []
    for selected in range(6):
        path = root / f"export-{height}-{selected}.jpg"
        with Image.open(path) as result:
            result.load()
            assert result.size == (1080, 810)
            if selected == 3:
                red, green, blue = result.split()
                assert ImageStat.Stat(ImageChops.difference(red, green)).mean[0] < 5
                assert ImageStat.Stat(ImageChops.difference(blue, green)).mean[0] < 5
        hashes.append(hashlib.sha256(path.read_bytes()).hexdigest())
    assert len(set(hashes[:5])) == 5 and hashes[0] == hashes[5]
    print(f"{height}-row camera: distinct filters, valid JPEGs, monochrome New York, exact wrap to Original")
