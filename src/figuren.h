#ifndef FIGUREN_H
#define FIGUREN_H
#include "r3d.h"

/* Auto: Ursprung am Boden in der Mitte, +x vorn, +z rechts; Fahrer bei z = -0.36 */
#define LENK_C v3(0.25f, 1.0f, -0.36f)
void auto_zeichnen(float licht, float tuer, int innen, float radio_t, int bremse);
void auto_glows(float licht, int bremse);
void fremdauto(int farbe, int gegen);      /* einfaches Auto für den Verkehr (gleiches Koordinatensystem) */
void fremdauto_glows(int gegen);

/* Figur: schaut nach +z, Ursprung = Becken */
typedef struct {
    int frau, geist;
    float lean, twist, side;       /* Oberkörper */
    float ny, hx, hz;              /* Kopf: drehen, nicken, neigen */
    V3 handL, handR;               /* Handziele (Figurraum); x>0 = links der Figur */
    V3 fussL, fussR;               /* Fußziele */
    float mund;                    /* 0..1 */
    float augen;                   /* 1 offen, 0 zu */
    float hand_offen;
} Pose;
void figur(const Pose *p);
void pose_sitzen(Pose *p);        /* Hände am Lenkrad, Füße im Fußraum */
void pose_stehen(Pose *p);
void feuer_zeichnen(float T);
void feuer_glows(float T);

#endif
