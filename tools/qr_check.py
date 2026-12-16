#!/usr/bin/env python3
"""Decodes the QR codes drawn for Tags with an independent decoder (OpenCV).

The host tests check the structure of the code; this script checks that a real reader gets the
text back, at the pixel size of the Tag. Not part of the CI (needs OpenCV):
    pip install opencv-python-headless numpy
    python3 tools/qr_check.py
"""
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    import cv2
    import numpy as np
except ImportError:
    sys.exit("OpenCV is missing: pip install opencv-python-headless numpy")

ROOT = Path(__file__).resolve().parent.parent
TAGS = [(296, 128), (152, 152), (212, 104), (400, 300)]  # width, height of typical Tags
TEXTS = [
    "HELLO",
    "https://github.com/LordOcto/TagTinker-For-T-Embed-Extended",
    "https://example.org/a_b-c.d?x=1&y=%20#Top",
    "WIFI:T:WPA;S:MyNetwork;P:secret-pass;;",
    "x" * 100,
]

def main():
    tmp = Path(tempfile.mkdtemp())
    exe = tmp / "qr_dump"
    cc = tmp / "qrcodegen.o"
    subprocess.check_call(["gcc", "-std=gnu11", "-O1", "-c", str(ROOT / "lib/qrcodegen/src/qrcodegen.c"), "-o", str(cc)])
    subprocess.check_call(["g++", "-std=gnu++17", "-O1", f"-I{ROOT}/src", f"-I{ROOT}/lib/qrcodegen/src",
                           str(ROOT / "tools/qr_check/qr_dump.cpp"), str(ROOT / "src/qr_code.cpp"), str(cc),
                           "-o", str(exe)])
    classic = cv2.QRCodeDetector()
    # OpenCV's classic detector is erratic on perfectly clean synthetic images (a code that it misses
    # with an 8 px border is found with another border), so several attempts are made and the
    # newer Aruco-based detector is used when this OpenCV has it.
    aruco = cv2.QRCodeDetectorAruco() if hasattr(cv2, "QRCodeDetectorAruco") else None
    bad = 0
    for w, h in TAGS:
        for text in TEXTS:
            res = subprocess.run([str(exe), text, str(w), str(h)], capture_output=True, text=True)
            if res.returncode == 4:
                print(f"{w}x{h}  {len(text):3d} chars  too long for this Tag (expected for small Tags)")
                continue
            lines = res.stdout.split("\n")[2:2 + h]
            img = np.array([[0 if c == "1" else 255 for c in line] for line in lines], dtype=np.uint8)
            decoded = ""
            for border in (8, 40):
                framed = cv2.copyMakeBorder(img, border, border, border, border, cv2.BORDER_CONSTANT, value=255)
                for detector in (aruco, classic):
                    if detector is None or decoded == text:
                        continue
                    decoded = detector.detectAndDecode(framed)[0]
            ok = decoded == text
            bad += 0 if ok else 1
            print(f"{w}x{h}  {len(text):3d} chars  {res.stderr.strip():38s} {'OK' if ok else 'FAIL: ' + repr(decoded)}")
    sys.exit(1 if bad else 0)

main()
