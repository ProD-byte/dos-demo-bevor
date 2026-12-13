# Vergleich DOS-Fassung <-> Original: rendert Liedzeiten T mit pcshot und stellt sie neben die Standbilder des Originals.
# python werkzeug/vergleich.py ausgabe.jpg T1 T2 ...   (T = Liedzeit; Originalbilder alle 2 s in ausgabe/dos_referenz)
import subprocess, sys, os
from pathlib import Path
from PIL import Image, ImageDraw

HIER = Path(__file__).resolve().parent
REF = Path('D:/Projekte/musikvideo/bevor-ich-nichts-mehr-fuehle/ausgabe/dos_referenz')
TMP = Path('D:/Projekte/_temp/bevor/v'); TMP.mkdir(parents=True, exist_ok=True)
IV = 12.2

def dos(T):
    f = TMP / ('d_%.2f.bmp' % T)
    subprocess.run([str(HIER / 'pcshot.exe'), str(f), '%.3f' % (T + IV)], check=True)
    im = Image.open(f).convert('RGB')
    return im.resize((640, 400), Image.NEAREST)  # 4:3-Pixel: 320x200 -> 640x480 wäre korrekt; hier 640x400 und unten gestreckt

def main():
    out = sys.argv[1]; Ts = [float(x) for x in sys.argv[2:]]
    spalten = 2
    B = Image.new('RGB', (2 * 640 + 10, len(Ts) * 490), (25, 25, 25))
    d = ImageDraw.Draw(B)
    for i, T in enumerate(Ts):
        y = i * 490
        im = dos(T).resize((640, 480), Image.NEAREST)
        B.paste(im, (0, y))
        r = REF / ('still_%.2f.jpg' % (round(T / 2) * 2))
        if r.exists():
            R = Image.open(r).convert('RGB').resize((640, 360))
            B.paste(R, (650, y + 60))
        d.text((5, y + 2), 'T=%.2f' % T, fill=(255, 255, 0))
    B.save(out, quality=85)
    print(out)

main()
