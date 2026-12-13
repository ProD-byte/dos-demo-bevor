#ifndef WELT_H
#define WELT_H
#include "r3d.h"

#define ROAD_Y 2.2f
#define SEG 50.0f
#define LANE 1.9f

/* Zustand, den die Regie je Bild setzt */
typedef struct {
    float T;           /* Liedzeit */
    float regen;       /* 0..1 */
    float wolken;      /* 0..1 */
    float blitz;       /* 0..1 Helligkeit des Blitzes */
    int blitzNr;
    float tag;         /* 0 Nacht, .3 Morgen, .735 Abend */
    int grade;         /* 0 Nacht, 1 Erinnerung (Abend), 2 Feuer, 3 Morgen */
    float gegen;       /* Gegenverkehr 0/1 */
    float ahead;       /* Rücklichter vorn */
    float dist;        /* gefahrene Strecke (x des Autos) */
    float speed;
    float sonne;       /* Sonne über dem Meer (Morgen/Abend) */
    int innen;         /* Kamera im Auto (Tropfen auf der Scheibe) */
    float licht;       /* Scheinwerfer an */
    V3 sonnedir;       /* Richtung zur Sonne */
    float lampen;      /* Straßenlaternen 0..1 */
} Welt;
extern Welt WS;

void welt_init(void);
void welt_hintergrund(void);          /* Himmel und Meer (vor den Polygonen) */
void welt_zeichnen(void);             /* Straße, Stadt, Laternen, Verkehr */
void welt_lichter_sammeln(void);      /* Laternen in die Lichtliste */
void welt_glows(void);                /* Lichthöfe nach den Polygonen */
void welt_regen(void);                /* Regen über dem Bild */
void text3d(V3 a, V3 b, V3 c, const char *s, int col, int glow); /* Schrift auf Fläche a(links unten) b(rechts unten) c(links oben), Modellraum */
const char *zone_von(int n);
float kurve_eval(const float (*k)[2], int n, float t);

#endif
