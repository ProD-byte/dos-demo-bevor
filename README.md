# Bevor ich nichts mehr fühle – DOS-Demo

Demoscene-Demo in **Echtzeit-3D** zum Lied „Bevor ich nichts mehr fühle“ von ProDMusicKI, Bild für Bild nach dem
Musikvideo zum Lied: gleiche Schnittliste, Kamerafahrten, Lichtstimmungen, Gesten und Untertitel – so weit
VGA (320×200, 256 Farben) und ein Pentium es hergeben. Läuft unter echtem DOS / DOSBox, Ton als 8-Bit-PCM über den
Sound Blaster (Auto-Init-DMA); die Demozeit kommt aus der Abspielposition, Bild und Ton bleiben synchron.

## Aufbau
- `src/dosmain.c` – DOS-Plattform: VGA, Sound Blaster, Tastatur (DJGPP); `-mess` misst die Bildrate je Stelle
- `src/r3d.c` – kleine 3D-Engine: Matrizen, Kamera wie three.js (fov, roll, rotateX/Y), Clipping an der nahen Ebene,
  konvexe Polygone mit 1/z-Z-Puffer, flaches Licht (Umgebung, Mond, Fülllicht, Lampen, Scheinwerfer), Nebel, Glows, Flares
- `src/welt.c` – die Küstenstraße: Abschnitte alle 50 m (Stadt, Hafen, Brücke, Neon, Tankstelle, Kreuzungen),
  Himmel mit Wolken/Sonne, Meer, Laternen, Regen und Tropfen auf der Scheibe
- `src/figuren.c` – Wagen (innen und außen, Radio, Spiegel), Fremdautos, Sänger und Frau mit IK-Armen/-Beinen, Erscheinung, Feuertonne
- `src/demo.c` – Regie: Schnittliste, alle Einstellungen aus dem Video, Posen und Gestenplan, Wetter, Blitze, Drops/Stotterer,
  Rückblenden, Farbstimmungen (Palette aus 16 Rampen × 16 Stufen), Untertitel Wort für Wort, Titel und Abspann
- `src/gen_daten.h` – erzeugt von `werkzeug/gen_daten.py` aus dem Musikvideo (Schnitte, Liedzeilen, Ereignisse, Hüllkurven)
- `werkzeug/vergleich.py`, `werkzeug/raster.py` – DOS-Bild neben dem Original-Standbild, zum 1:1-Abgleich
- `werkzeug/davebox_paket.py` – Hülle, Rückseite, Szenenbilder, Anleitung für die Dave Box
- `daten/LIED.RAW` – Musik mit Intro, 8 Bit unsigned mono, 22222 Hz

## Ablauf
| Zeit | Teil |
|---|---|
| 0:00 | Intro: am Wasser, Schritte zum Wagen, Einsteigen, Zündung, Kassette ins Radio |
| 0:38 | Titel: Flug über die Stadt am Meer, Neongitter auf dem Wasser |
| 0:56 | Strophe 1 und 2: Fahrt durch Regen, Seitenspiegel, roter Schal, Erscheinung auf dem Beifahrersitz |
| 1:54 | Refrain 1: Kamerafahrten ums Auto, Drops, Stotterer, Wobble |
| 2:35 | Strophe 3: dunkle Scheiben, Rückblende Abend am Meer, Hafenbar, Feuer |
| 3:07 | Refrain 2, dann Halt am Geländer (Waschsalon, rotes Licht), sie steht noch einmal neben ihm |
| 4:00 | Refrain 3: Blitze über dem Hafen, sie sitzt neben ihm und zerfällt |
| 4:42 | Morgen: Sonnenaufgang über dem Meer, Abspann |

## Bauen
`./build.sh` → `dist/DEMO.EXE`, `dist/LIED.RAW`, `dist/BEVOR.ZIP` (braucht DJGPP in `D:\Projekte\_werkzeuge\djgpp`), `./build.sh -schnell` nur die EXE.
Vorschau: `werkzeug/pcshot.exe bild.bmp 32.2` (Demo-Zeit = Liedzeit + 12,2 s Intro).
DOS-Optionen: `DEMO -t 120`, `-nosound`, `-log` (DEMO.LOG), `-dauer 20`, `-mess` (MESS.LOG, Bildrate je 2 s).

Musik, Text und Gesang: ProDMusicKI · Code: Claude · 2026
