# Gesamtübersicht: DOS-Bild und Original nebeneinander, alle N Sekunden.
import subprocess, sys
from pathlib import Path
from PIL import Image, ImageDraw
HIER = Path(__file__).resolve().parent
REF = Path('D:/Projekte/musikvideo/bevor-ich-nichts-mehr-fuehle/ausgabe/dos_referenz')
TMP = Path('D:/Projekte/_temp/bevor/r'); TMP.mkdir(parents=True, exist_ok=True)
out, a, b, step = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
Ts = []; t = a
while t <= b + 1e-6: Ts.append(t); t += step
PW, PH = 240, 100
import os; PW = int(os.environ.get("PW", PW)); PH = PW * 100 // 240
B = Image.new('RGB', (4 * (2 * PW + 12), ((len(Ts) + 3) // 4) * (PH + 14)), (30, 30, 30)); d = ImageDraw.Draw(B)
for i, T in enumerate(Ts):
    x = (i % 4) * (2 * PW + 12); y = (i // 4) * (PH + 14)
    f = TMP / ('%.1f.bmp' % T); subprocess.run([str(HIER / 'pcshot.exe'), str(f), '%.3f' % (T + 12.2)], check=True)
    im = Image.open(f).convert('RGB').crop((0, 44, 320, 156)).resize((PW, PH))
    B.paste(im, (x, y))
    r = REF / ('still_%.2f.jpg' % (round(T / 2) * 2))
    if r.exists(): B.paste(Image.open(r).convert('RGB').crop((0, 132, 1920, 948)).resize((PW, PH)), (x + PW + 2, y))
    d.text((x + 2, y + PH + 1), '%.0f' % T, fill=(255, 255, 0))
B.save(out, quality=82); print(out)
