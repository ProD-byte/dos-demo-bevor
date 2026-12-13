"""Baut den Ordner dist/DAVEBOX fuer den Download in der Dave Box:
vorne.png (Front-Cover 900x1200), hinten.png (Rueckseite), bild1..4.png (Szenen 640x400),
info.json und ANLEITUNG.TXT. Die Szenen rendert werkzeug/pcshot.exe (vorher bauen).
Aufruf: python werkzeug/davebox_paket.py"""
import json
import random
import subprocess
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

R = Path(__file__).resolve().parent.parent
AUS = R / "dist" / "DAVEBOX"
TMP = R / "shots" / "paket"
FONT16 = (R / "daten" / "FONT.BIN").read_bytes()          # VGA-Schrift 8x16 (CP437)
TTF = Path("C:/Windows/Fonts")

IV = 12.2   # Intro vor dem Lied: pcshot rechnet in Demo-Zeit
SZENEN = [(20, "Allein im Regen"), (150, "Die Nacht am Hafen"), (246, "Blitz über dem Hafen"), (282, "Der Morgen")]

BESCHREIBUNG = [
    "Ein Mann steigt nachts in seinen alten Wagen, schiebt eine Kassette ins Radio und fährt los – durch Regen, "
    "Neonlicht und Blitze, an Hafen, Brücke und Hochhäusern vorbei. „Bevor ich nichts mehr fühle“ ist eine echte "
    "DOS-Demo zum gleichnamigen Lied von ProDMusicKI, 5 Minuten 14 Sekunden über Abschied und das letzte Gefühl.",
    "Die Demo baut das Musikvideo Bild für Bild nach – in Echtzeit-3D, mit denselben Schnitten, Kamerafahrten, Farben und Texten: "
    "Gesten im Takt, der Blick in den Seitenspiegel, die Erinnerung an die Nacht vor der Hafenbar, das Feuer, "
    "der Halt am Geländer, die Erscheinung auf dem Beifahrersitz und am Ende der Sonnenaufgang über dem Meer.",
    "Technik wie in den 90ern: eine eigene kleine 3D-Engine mit Z-Puffer, Licht, Nebel und Regen in VGA-Modus 13h "
    "(256 Farben), Ton als 8-Bit-Sample über den Sound Blaster (DMA, Auto-Init). Das Bild folgt der Abspielposition – "
    "so bleibt alles im Takt.",
]
STICHPUNKTE = [
    "Länge 5:26 – Intro und das ganze Lied",
    "Echtzeit-3D, VGA 320×200, 256 Farben",
    "Sound Blaster, 8 Bit, 22 kHz",
    "Regen, Blitze, Neon, Spiegel, Rückblenden",
    "Liedtext im Takt, Wort für Wort",
]


# ---------------------------------------------------------------- Hilfen
def ttf(name, groesse):
    return ImageFont.truetype(str(TTF / name), groesse)


def szene(t, bg=False):
    TMP.mkdir(parents=True, exist_ok=True)
    f = TMP / f"{'bg' if bg else 's'}{t}.bmp"
    if not f.exists():
        args = [str(R / "werkzeug" / "pcshot.exe")] + (["-bg"] if bg else []) + [str(f), "%.3f" % (t + IV)]
        subprocess.run(args, check=True, timeout=30)
    return Image.open(f).convert("RGB")


def vga_text(text, sx, sy):
    """Text in der VGA-Schrift als Maske (L), Pixel sx*sy gross."""
    b = text.encode("cp437")
    m = Image.new("L", (len(b) * 8 * sx, 16 * sy), 0)
    d = ImageDraw.Draw(m)
    for i, ch in enumerate(b):
        for r in range(16):
            bits = FONT16[ch * 16 + r]
            for c in range(8):
                if bits & (0x80 >> c):
                    x, y = (i * 8 + c) * sx, r * sy
                    d.rectangle([x, y, x + sx - 1, y + sy - 1], fill=255)
    return m


def verlauf(groesse, farben):
    """senkrechter Verlauf durch die Farben."""
    w, h = groesse
    g = Image.new("RGB", (1, h))
    n = len(farben) - 1
    for y in range(h):
        p = y / max(1, h - 1) * n
        i = min(int(p), n - 1)
        f = p - i
        a, b = farben[i], farben[i + 1]
        g.putpixel((0, y), tuple(round(a[k] + (b[k] - a[k]) * f) for k in range(3)))
    return g.resize((w, h))


def titel_setzen(bild, text, x, y, sx, sy, farben=((250, 245, 255), (240, 180, 215), (170, 130, 230))):
    m = vga_text(text, sx, sy)
    rand = m.filter(ImageFilter.MaxFilter(2 * max(2, sx // 3) + 1))
    schatten = Image.new("RGB", m.size, (0, 0, 0))
    bild.paste((10, 8, 30), (x + sx, y + sy), rand)
    bild.paste(schatten, (x, y), rand)
    bild.paste(verlauf(m.size, farben), (x, y), m)
    return m.size


def text_umbrechen(d, text, schrift, breite):
    zeilen, z = [], ""
    for wort in text.split():
        probe = (z + " " + wort).strip()
        if d.textlength(probe, font=schrift) <= breite:
            z = probe
        else:
            zeilen.append(z); z = wort
    if z:
        zeilen.append(z)
    return zeilen


def sterne(d, w, h, n, seed):
    rnd = random.Random(seed)
    for _ in range(n):
        x, y = rnd.randrange(w), rnd.randrange(h)
        v = rnd.randrange(120, 256)
        r = 1 if rnd.random() < .85 else 2
        d.ellipse([x - r, y - r, x + r, y + r], fill=(v, v, min(255, v + 20)))


def plakette(d, x, y, text, schrift, farbe):
    w = d.textlength(text, font=schrift) + 28
    d.rounded_rectangle([x, y, x + w, y + 44], 8, fill=farbe, outline=(0, 0, 0), width=3)
    d.text((x + 14, y + 22), text, font=schrift, fill=(255, 255, 255), anchor="lm")
    return w


# ---------------------------------------------------------------- vorne
def streifen(t, w):
    """Bildausschnitt ohne Balken (320x112), auf Breite w vergroessert."""
    s = szene(t, bg=True).crop((0, 44, 320, 156))
    return s.resize((w, round(112 * w / 320)), Image.NEAREST)


def regen(d, w, h, n, seed):
    rnd = random.Random(seed)
    for _ in range(n):
        x, y, l = rnd.randrange(w), rnd.randrange(h), rnd.randrange(14, 40)
        v = rnd.randrange(70, 150)
        d.line([x, y, x - l // 6, y + l], fill=(v, v, min(255, v + 60)), width=1)


def vorne():
    W, H = 900, 1200
    b = verlauf((W, H), [(6, 4, 20), (30, 12, 50), (10, 6, 26)])
    d = ImageDraw.Draw(b)
    regen(d, W, H, 420, 3)
    # zwei Szenen als breite Kinostreifen
    a = streifen(246, W - 60)
    c = streifen(20, W - 60)
    b.paste(a, (30, 370)); d.rectangle([28, 368, W - 29, 370 + a.height + 1], outline=(255, 80, 190), width=2)
    b.paste(c, (30, 370 + a.height + 30)); d.rectangle([28, 370 + a.height + 28, W - 29, 370 + a.height + 31 + c.height], outline=(80, 220, 255), width=2)
    # Titel
    farben = ((255, 240, 250), (255, 120, 200), (150, 90, 255))
    for k, (z, sx, sy, y) in enumerate((("BEVOR ICH", 9, 6, 36), ("NICHTS MEHR", 9, 6, 36 + 16 * 6 + 10), ("FÜHLE", 9, 6, 36 + 2 * (16 * 6 + 10)))):
        w = len(z) * 8 * sx
        titel_setzen(b, z, (W - w) // 2, y, sx, sy, farben)
    d.rectangle([0, 1030, W, H], fill=(6, 4, 16))
    d.line([0, 1030, W, 1030], fill=(255, 80, 190), width=4)
    d.text((W // 2, 1066), "Eine Demo für die Dave Box", font=ttf("arialbd.ttf", 40), fill=(255, 235, 245), anchor="mm")
    d.text((W // 2, 1108), "Musik: ProDMusicKI", font=ttf("arialbd.ttf", 30), fill=(120, 220, 255), anchor="mm")
    p = ttf("arialbd.ttf", 22)
    plak = (("MS-DOS", (47, 111, 181)), ("VGA", (58, 160, 85)), ("SOUND BLASTER", (226, 70, 43)))
    x = (W - sum(d.textlength(t, font=p) + 28 for t, _ in plak) - 10 * (len(plak) - 1)) / 2
    for text, farbe in plak:
        x += plakette(d, x, 1136, text, p, farbe) + 10
    ecke = Image.new("RGBA", (300, 300), (0, 0, 0, 0))
    e = ImageDraw.Draw(ecke)
    e.polygon([(0, 0), (300, 0), (300, 300)], fill=(200, 50, 150, 255))
    e.text((205, 95), "DEMO", font=ttf("arialbd.ttf", 30), fill=(255, 255, 255), anchor="mm")
    ecke = ecke.rotate(-45, center=(205, 95)).resize((150, 150), Image.LANCZOS)
    b.paste(ecke, (W - 150, 0), ecke)
    d.rectangle([0, 0, W - 1, H - 1], outline=(0, 0, 0), width=6)
    d.rectangle([8, 8, W - 9, H - 9], outline=(255, 80, 190), width=2)
    return b


# ---------------------------------------------------------------- hinten
def hinten():
    W, H = 900, 1200
    b = verlauf((W, H), [(20, 10, 40), (8, 6, 22)])
    d = ImageDraw.Draw(b)
    for yy in range(0, H, 4):
        d.line([0, yy, W, yy], fill=(0, 0, 0))
    b = Image.blend(verlauf((W, H), [(20, 10, 40), (8, 6, 22)]), b, 0.25)
    d = ImageDraw.Draw(b)
    titel_setzen(b, "BEVOR ICH NICHTS MEHR FÜHLE", 40, 34, 2, 3, ((255, 240, 250), (255, 120, 200), (150, 90, 255)))
    d.text((W - 40, 58), "ProDMusicKI", font=ttf("arialbd.ttf", 30), fill=(150, 200, 255), anchor="rm")
    d.line([40, 100, W - 40, 100], fill=(255, 80, 190), width=3)
    t = ttf("arial.ttf", 20)
    y = 116
    for absatz in BESCHREIBUNG:
        for z in text_umbrechen(d, absatz, t, W - 80):
            d.text((40, y), z, font=t, fill=(230, 232, 245))
            y += 26
        y += 8
    # vier Szenen, 2x2
    y += 4
    bw, bh, abst = 368, 129, 84
    for i, (zeit, name) in enumerate(SZENEN):
        x0 = 40 + (i % 2) * (bw + abst)
        y0 = y + (i // 2) * (bh + 40)
        s = szene(zeit).crop((0, 44, 320, 156)).resize((bw, round(bw * 112 / 320)), Image.LANCZOS)
        s = s.crop((0, 0, bw, min(bh, s.height))); bh2 = s.height
        d.rectangle([x0 - 4, y0 - 4, x0 + bw + 3, y0 + bh + 3], fill=(0, 0, 0))
        b.paste(s, (x0, y0))
        d.text((x0 + bw // 2, y0 + bh + 18), name, font=ttf("ariali.ttf", 22), fill=(250, 200, 230), anchor="mm")
    y += 2 * (bh + 40) + 2
    # Stichpunkte links, Systemanforderungen rechts
    p = ttf("arial.ttf", 20)
    y0 = y
    for s in STICHPUNKTE:
        d.text((40, y), "\u2022  " + s, font=p, fill=(230, 232, 245))
        y += 26
    kx, ky = 520, y0 - 2
    d.rounded_rectangle([kx, ky, W - 40, ky + 136], 8, fill=(20, 24, 56), outline=(255, 80, 190), width=2)
    d.text((kx + 16, ky + 12), "Systemanforderungen", font=ttf("arialbd.ttf", 21), fill=(250, 200, 230))
    for i, z in enumerate(["MS-DOS 5.0 oder neuer", "Pentium, VGA, 16 MB RAM", "Sound Blaster (BLASTER)", "läuft in DOSBox"]):
        d.text((kx + 16, ky + 40 + i * 22), z, font=ttf("arial.ttf", 20), fill=(220, 224, 240))
    # Fusszeile
    d.rectangle([0, H - 64, W, H], fill=(4, 5, 12))
    d.text((40, H - 32), "Musik: ProDMusicKI  ·  Code: Claude  ·  2026", font=ttf("arial.ttf", 20), fill=(170, 176, 210), anchor="lm")
    d.text((W - 40, H - 32), "DAVE BOX", font=ttf("arialbd.ttf", 26), fill=(255, 80, 190), anchor="rm")
    d.rectangle([0, 0, W - 1, H - 1], outline=(0, 0, 0), width=6)
    return b


# ---------------------------------------------------------------- Texte
def liedtext():
    p = R / "daten" / "liedtext.txt"
    return p.read_text(encoding="utf-8").strip() if p.exists() else ""


ASCII = str.maketrans({"ä": "ae", "ö": "oe", "ü": "ue", "Ä": "Ae", "Ö": "Oe", "Ü": "Ue", "ß": "ss", "–": "-",
                       "…": "...", "„": '"', "“": '"', "”": '"', "’": "'", "×": "x", "·": "-"})


def anleitung():
    zeilen = """BEVOR ICH NICHTS MEHR FUEHLE - eine Demo fuer die Dave Box
===========================================================
Musik, Text und Gesang: ProDMusicKI    Code: Claude    2026

Ein Mann, sein alter Wagen, eine Kassette und eine Nacht voller Regen.
Eine echte DOS-Demo in Echtzeit-3D zum ganzen Lied "Bevor ich nichts mehr
fuehle" - nach dem Musikvideo, mit denselben Schnitten, Kamerafahrten,
Farben und Texten. Bild und Ton laufen im Takt.

STARTEN
  DEMO.EXE              Demo von Anfang an (mit Intro)
  DEMO -t 120           ab Sekunde 120 starten
  DEMO -nosound         ohne Ton (Zeit vom PC-Takt)
  DEMO -dauer 30        nach 30 Sekunden beenden
  DEMO -log             schreibt DEMO.LOG (Bildrate, Zeit)
  ESC                   beenden

  LIED.RAW muss neben DEMO.EXE liegen.

SZENEN
  0:00  Intro            Am Wasser, zum Wagen, Kassette ins Radio
  0:38  Titel            Flug ueber die Stadt am Meer
  0:56  Strophe 1        Fahrt durch Regen und Neon, der Seitenspiegel
  1:35  Ihre Spur        Der rote Schal, eine Erscheinung neben ihm
  1:54  Refrain 1        Kamera fliegt ums Auto, Drops im Takt
  2:35  Strophe 3        Dunkle Scheiben, Rueckblende: Abend am Meer,
                         die Hafenbar, das Feuer
  3:07  Refrain 2        Wieder im Wagen, Blick in die Nacht
  3:38  Halt am Meer     Am Gelaender, sie steht noch einmal neben ihm
  4:00  Refrain 3        Blitze ueber dem Hafen, sie sitzt neben ihm
  4:42  Morgen           Sonnenaufgang ueber dem Meer, Abspann

TECHNIK
  Eigene 3D-Engine: Polygone mit Z-Puffer, Licht, Nebel, Spiegel, Regen.
  VGA-Modus 13h (320x200, 256 Farben), Ton als 8-Bit-Sample mit 22 kHz
  ueber den Sound Blaster (DMA, Auto-Init). Das Bild richtet sich nach der
  Abspielposition des Liedes. Geschrieben in C mit DJGPP, CWSDPMI eingebaut.
  Braucht: Pentium oder besser, VGA, Sound Blaster (BLASTER-Variable),
  ca. 16 MB Speicher.
"""
    lt = liedtext()
    if lt:
        zeilen += "\nLIEDTEXT\n\n" + "\n".join("  " + z if z.strip() else "" for z in lt.splitlines()) + "\n"
    return zeilen.translate(ASCII).encode("ascii", "replace").replace(b"\n", b"\r\n")


def info():
    return {"name": "Bevor ich nichts mehr fühle", "genre": "Demoszene", "jahr": "2026", "von": "Dave",
            "beschreibung": "\n\n".join(BESCHREIBUNG)}


def main():
    AUS.mkdir(parents=True, exist_ok=True)
    vorne().save(AUS / "vorne.png", optimize=True)
    hinten().save(AUS / "hinten.png", optimize=True)
    for i, (zeit, _) in enumerate(SZENEN, 1):
        szene(zeit).resize((640, 400), Image.NEAREST).save(AUS / f"bild{i}.png", optimize=True)
    (AUS / "info.json").write_text(json.dumps(info(), ensure_ascii=False, indent=2), encoding="utf-8")
    (AUS / "ANLEITUNG.TXT").write_bytes(anleitung())
    for f in sorted(AUS.iterdir()):
        print(f.name, f.stat().st_size)


if __name__ == "__main__":
    main()
