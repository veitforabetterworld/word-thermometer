"""Bild fuer die README: Front von vorn mit leuchtenden Woertern (part = "bild" im Gehaeuse-Scad).

OpenSCAD rendert die Front (Woerter in den Firmware-Farben), danach bekommen die leuchtenden Buchstaben
einen Schein, der Hintergrund wird transparent und das Bild zugeschnitten.

    python gehaeuse/readme_bild.py gehaeuse/<gehaeuse>.scad bilder/<name>.png
Benoetigt OpenSCAD (Umgebungsvariable OPENSCAD oder im PATH) und Pillow.
"""
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageChops, ImageFilter

scad, out = sys.argv[1], sys.argv[2]
roh = os.path.join(tempfile.mkdtemp(), "roh.png")
subprocess.run([os.environ.get("OPENSCAD", "openscad"), "--backend=manifold", "-D", 'part="bild"',
                "--camera=0,0,500,0,0,0", "--projection=o", "--viewall", "--autocenter",
                "--imgsize=2000,2000", "--colorscheme=Tomorrow", "-o", roh, scad], check=True)

img = Image.open(roh).convert("RGB")
bg = img.getpixel((0, 0))
# Leuchtende Buchstaben = deutlich farbige Pixel (Front und unbeleuchtete Buchstaben sind grau)
hsv = img.convert("HSV")
lit = hsv.getchannel("S").point(lambda s: 255 if s > 90 else 0).filter(ImageFilter.MaxFilter(3))
farbe = Image.composite(img, Image.new("RGB", img.size), lit)
# Buchstaben aufhellen (Kern fast weiss wie eine echte LED hinter Diffusor), dann Schein darum
kern = Image.blend(farbe, Image.new("RGB", img.size, (255, 255, 255)), 0.35)
img = Image.composite(kern, img, lit)
schein = farbe.filter(ImageFilter.GaussianBlur(14))
img = ImageChops.add(img, schein.point(lambda v: int(v * 0.9)))

# Hintergrund transparent, auf den Rahmen zuschneiden
diff = ImageChops.difference(Image.open(roh).convert("RGB"), Image.new("RGB", img.size, bg)).convert("L")
maske = diff.point(lambda v: 255 if v > 12 else 0).filter(ImageFilter.MinFilter(5))   # ohne hellen Kantensaum
x0, y0, x1, y1 = maske.getbbox()
rgba = img.convert("RGBA")
rgba.putalpha(maske)
rand = 20
rgba.crop((x0 - rand, y0 - rand, x1 + rand, y1 + rand)).resize((900, round(900 * (y1 - y0 + 2 * rand) / (x1 - x0 + 2 * rand))),
                                                               Image.LANCZOS).save(out, optimize=True)
print(out)
