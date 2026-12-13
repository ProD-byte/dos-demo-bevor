# Nur DOS-Bilder, groß, zum Absuchen nach Fehlern: python werkzeug/dosblatt.py out.jpg T1 T2 ... (Liedzeit)
import subprocess, sys
from pathlib import Path
from PIL import Image, ImageDraw
HIER = Path(__file__).resolve().parent
TMP = Path('D:/Projekte/_temp/bevor/d'); TMP.mkdir(parents=True, exist_ok=True)
out, Ts = sys.argv[1], [float(a) for a in sys.argv[2:]]
PW, PH = 480, 168
B = Image.new('RGB', (3 * (PW + 6), ((len(Ts) + 2) // 3) * (PH + 16)), (30, 30, 30)); d = ImageDraw.Draw(B)
for i, T in enumerate(Ts):
    x = (i % 3) * (PW + 6); y = (i // 3) * (PH + 16)
    f = TMP / ('%.2f.bmp' % T); subprocess.run([str(HIER / 'pcshot.exe'), '-bg', str(f), '%.3f' % (T + 12.2)], check=True)
    B.paste(Image.open(f).convert('RGB').crop((0, 44, 320, 156)).resize((PW, PH), Image.NEAREST), (x, y))
    d.text((x + 2, y + PH + 2), '%.2f' % T, fill=(255, 255, 0))
B.save(out, quality=85); print(out)
