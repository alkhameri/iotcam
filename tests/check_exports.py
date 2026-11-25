"""Exercise the actual C++ controls/transforms/codecs on synthetic camera JPEGs."""
import argparse
import hashlib
import os
import random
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
for height, noisy in ((1944, False), (1936, False), (1944, True)):
    case = f"{height}-noise" if noisy else str(height)
    source = root / f"original-{case}.jpg"
    if noisy:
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
    for selected in range(6):
        path = root / f"export-{case}-{selected}.jpg"
        with Image.open(path) as result:
            result.load()
            assert result.size == (1080, 810)
            if selected == 3:
                red, green, blue = result.split()
                assert ImageStat.Stat(ImageChops.difference(red, green)).mean[0] < 5
                assert ImageStat.Stat(ImageChops.difference(blue, green)).mean[0] < 5
        hashes.append(hashlib.sha256(path.read_bytes()).hexdigest())
    assert len(set(hashes[:5])) == 5 and hashes[0] == hashes[5]
    print(f"Camera fixture {case} ({source.stat().st_size} bytes): distinct filters, valid JPEGs, monochrome New York, exact wrap to Original")
