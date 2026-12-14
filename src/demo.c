/* Bevor ich nichts mehr fühle – DOS-Demo nach dem Musikvideo von ProDMusicKI.
   Regie: Schnitte, Kamera, Wetter, Licht, Geschichte – alles an der Liedzeit T (wie mv/60-regie.js des Originals). */
#include <string.h>
#include <stdlib.h>
#include "r3d.h"
#include "welt.h"
#include "figuren.h"
#include "gen_daten.h"

unsigned char fb[W * H];
unsigned char pal[768];
int demo_ohne_text = 0, demo_statisch = 0;
extern const unsigned char *FONT16;

#define PI 3.14159265f
#define FPS 30
static float DIST[FPS * 330];
static M34 CARM;               /* Auto -> Welt */
static float parkX;

/* ---------------- Kurven des Originals ---------------- */
static const float SPEEDK[][2] = {{0, 15}, {91, 15}, {101.7f, 24}, {121.5f, 24}, {126, 18}, {175, 18}, {176, 25}, {195.9f, 25}, {201, 0}, {224.6f, 0}, {230, 18}, {243, 20}, {247.7f, 27}, {268, 27}, {270, 0}};
static const float VKGEGEN[][2] = {{0, .45f}, {24, .5f}, {34, .6f}, {60, .65f}, {100, .7f}, {101.7f, .85f}, {121.5f, .85f}, {126, .6f}, {143, .55f}, {154, .5f}, {172, .6f}, {175, .85f}, {190, .8f}, {196, .3f}, {200, 0}, {224.6f, 0}, {226, .1f}, {238, .2f}, {244, .6f}, {247.7f, .85f}, {262, .7f}, {268, 0}};
/* Wetter: Zeit, von, nach, Anteil (0 klar, 1 bewölkt, 2 Niesel, 3 Regen, 4 Gewitter) */
static const float WXK[][4] = {{0, 0, 1, 0}, {30, 0, 1, 1}, {55, 1, 2, 0}, {66, 1, 2, 1}, {70, 2, 3, 0}, {74, 2, 3, 1}, {93, 3, 4, 0}, {101.5f, 3, 4, 1}, {122, 4, 3, 0}, {130, 4, 3, 1}, {174, 3, 4, 0}, {175.5f, 3, 4, 1},
    {197, 4, 3, 0}, {205, 4, 3, 1}, {210, 3, 2, 0}, {222, 3, 2, 1}, {226, 2, 3, 0}, {232, 2, 3, 1}, {242, 3, 4, 0}, {247, 3, 4, 1}, {268, 4, 0, 0}, {271, 4, 0, 1}};
static const float BLITZE[] = {101.74f, 105.8f, 111.49f, 116.22f, 119.2f, 121.0f, 175.08f, 180.29f, 183.0f, 185.51f, 190.56f, 193.5f, 196.6f, 200.2f, 209.4f, 215.3f, 220.8f, 243.4f, 244.7f, 246.0f, 247.76f, 250.1f, 252.26f, 254.94f, 257.34f, 260.6f, 265.36f};
#define N_BLITZE (int)(sizeof BLITZE / sizeof BLITZE[0])
static const float WREGEN[5] = {0, 0, .3f, .7f, 1}, WWOLK[5] = {.25f, .8f, 1, 1, 1};

static float distAt(float T)
{
    float f = T * FPS; int i;
    if (f < 0) return 0;
    i = (int)f;
    if (i >= FPS * 330 - 2) i = FPS * 330 - 2;
    return lerpf(DIST[i], DIST[i + 1], f - i);
}
static float kurve8(const unsigned char *k, float T) { int i = (int)(T * 30); if (T < 0 || i >= N_KURVE) return 0; return k[i] / 255.0f; }
static float mvLaut(float T) { return kurve8(K_LAUT, T); }
static float mvKick(float T) { return kurve8(K_KICK, T); }
static float mvEreignis(const float (*L)[2], int n, float T, float ein, float aus)
{
    int i;
    for (i = 0; i < n; i++) { float a = L[i][0], b = L[i][1]; if (T > a - ein && T < b + aus) return rampf(T, a - ein, a + ein) * (1 - rampf(T, b - aus * .3f, b + aus)); }
    return 0;
}
static float mvPsy(float T) { return T < 0 ? 0 : mvEreignis(VOLL, N_VOLL, T, .25f, .8f) * (.75f + .25f * kurve8(E_ENERGIE, T)); }
static float mvRiser(float T) { int i; for (i = 0; i < N_RISER; i++) if (T >= RISER[i][0] && T < RISER[i][1] + .05f) return powf(clampf((T - RISER[i][0]) / (RISER[i][1] - RISER[i][0]), 0, 1), 1.4f); return 0; }
static int abschnittRuhig(float T) { int i; for (i = 0; i < N_RUHIG; i++) if (T >= RUHIG[i][0] && T < RUHIG[i][1]) return 1; return 0; }
static int stotterAt(float T, float *a) { int i; for (i = 0; i < N_STUTTER; i++) if (T >= STUTTER[i][0] && T < STUTTER[i][1]) { *a = STUTTER[i][0]; return i; } return -1; }
static float kamDrop(float T) { int i; float d = -1; for (i = 0; i < N_DROPS; i++) if (DROPS[i] <= T && T - DROPS[i] < 1.5f) d = DROPS[i]; return d; }
static float kamWobble(float T) { return kurve8(E_WOBBLE, T) * mvEreignis(WOBBLE, N_WOBBLE, T, .08f, .15f); }
static int chorusAt(float T) { return (T > 101.7f && T < 121.5f) || (T > 175 && T < 196) || (T > 247.7f && T < 268); }
static int erAt(float T) { if (T >= 143.46f && T < 153.96f) return 1; if (T >= 164.52f && T < 172.6f) return 2; return 0; }
static float erA(int e) { return e == 1 ? 143.46f : 164.52f; }
static float erB(int e) { return e == 1 ? 153.96f : 172.6f; }
static const char *modusAt(float T) { if (T < 0) return "intro"; if (erAt(T)) return "haube"; if (T >= 205.5f && T < 224.56f) return "park"; if (T >= 270.16f) return "haube"; return "fahrt"; }
static int zeileAt(float T) { int i, z = -1; for (i = 0; i < N_ZEILEN; i++) if (T >= ZEILEN[i].t0 / 100.0f - .05f && T <= ZEILEN[i].t1 / 100.0f + .25f) z = i; return z; }
static int singt(float T) { return zeileAt(T) >= 0 && kurve8(K_STIMME, T) > .12f; }

static V3 carP(float x, float y, float z) { return m_apply(&CARM, v3(x, y, z)); }
static float kamLaterne(float x) { return 25 * floorf((x - 6) / 25 + .5f) + 6; }

/* ---------------- Figurenstellung je Bild ---------------- */
static Pose PS, PF;               /* Sänger, Frau */
static M34 FIG_S, FIG_F;          /* Becken -> Welt */
static int frauSicht; static float frauVis;
static V3 headS, headF, faceDirS;

static V3 kopfWelt(const M34 *F, const Pose *p)
{
    M34 T = m_mul(m_rotY(p->twist), m_mul(m_rotX(p->lean), m_rotZ(p->side)));
    V3 h = m_apply(&T, v3(0, .76f, .01f));
    return m_apply(F, h);
}

/* Gesten an den gesungenen Zeilen: Hand löst sich vom Lenkrad */
static void gesten(Pose *p, float T, int chorus, float stark)
{
    int z = zeileAt(T), g;
    float e, t0, t1;
    if (z < 0) return;
    t0 = ZEILEN[z].t0 / 100.0f; t1 = ZEILEN[z].t1 / 100.0f;
    g = (int)(hashf(z * 13 + 7) * 5);
    if (chorus && g == 0) g = 1;
    e = rampf(T, t0 + .1f, t0 + .55f) * (1 - rampf(T, t1 - .15f, t1 + .45f)) * stark;
    if (e <= 0) return;
    if (g == 1) p->handR = vlerp(p->handR, v3(-.24f + .03f * sinf(T * 3), .66f + .04f * sinf(T * 5), .33f), e);
    else if (g == 2) p->handR = vlerp(p->handR, v3(-.06f, .36f, .22f), e);
    else if (g == 3) { p->handR = vlerp(p->handR, v3(-.3f, .5f, .42f + .05f * sinf(T * 2.5f)), e); p->ny -= .15f * e; }
    else if (g == 4 && chorus) p->handL = vlerp(p->handL, v3(.26f, .68f, .3f), e);
}


/* Gestenplan des Originals (46-gesten.js): {Zeile von (-1 = Zeitangabe), Versatz, Zeile bis, Versatz, Art, Option} */
enum { G_HERZ, G_LOS, G_KOPF, G_SCHLAG, G_PUMP, G_WANGE, G_ZEIG, G_ERZ, G_BEIF, G_FAUST, G_OFFEN, G_BRUST, G_LEER, G_STIRN, G_GESICHT, G_FRAGE, G_NACKEN };
typedef struct { short la; float da; short lb; float db; char art, opt; } GPlan;
static const GPlan GPLAN[] = {
    {3,.35f,-1,23.4f,G_HERZ,0}, {-1,23.45f,-1,25.6f,G_LOS,0}, {-1,30,-1,32.8f,G_KOPF,0},
    {-1,39.85f,-1,40.7f,G_SCHLAG,0}, {-1,40.8f,-1,42.3f,G_PUMP,0}, {-1,50.25f,-1,51.1f,G_SCHLAG,0}, {-1,51.2f,-1,53.2f,G_PUMP,0},
    {5,.25f,5,-.15f,G_WANGE,0}, {8,.5f,8,-.25f,G_ZEIG,0}, {9,.25f,9,-.2f,G_ERZ,0}, {10,.3f,10,-.2f,G_BEIF,0},
    {12,.3f,12,-.3f,G_HERZ,1}, {14,.45f,14,-.1f,G_BEIF,2}, {15,.3f,15,-.2f,G_FAUST,3}, {17,.3f,17,-.1f,G_HERZ,0}, {18,.25f,18,-.2f,G_OFFEN,0},
    {-1,102.45f,-1,103.3f,G_SCHLAG,0}, {-1,103.4f,-1,105.6f,G_PUMP,0}, {22,.2f,22,-.25f,G_BRUST,0}, {23,.2f,23,-.15f,G_LEER,0},
    {24,.2f,24,-.1f,G_FAUST,0}, {25,.2f,25,-.1f,G_ERZ,0}, {26,.15f,26,-.05f,G_KOPF,0}, {27,.3f,27,.2f,G_LEER,1},
    {-1,123.35f,-1,124.2f,G_SCHLAG,0}, {-1,124.3f,-1,126.6f,G_PUMP,0}, {-1,129.9f,-1,132.4f,G_KOPF,0},
    {31,.2f,31,-.1f,G_OFFEN,0}, {36,.25f,36,-.1f,G_LOS,0}, {37,.2f,37,-.2f,G_BRUST,0}, {39,.3f,39,-.2f,G_HERZ,0},
    {-1,175.3f,-1,176.75f,G_LEER,1}, {-1,176.85f,-1,177.7f,G_SCHLAG,0}, {-1,177.8f,-1,180.1f,G_PUMP,0},
    {46,.2f,46,-.2f,G_WANGE,0}, {48,.15f,48,-.05f,G_OFFEN,0}, {49,.2f,49,-.1f,G_BEIF,0}, {50,.15f,50,-.15f,G_STIRN,0}, {51,.15f,51,-.05f,G_FAUST,0},
    {-1,197.65f,-1,198.5f,G_SCHLAG,0}, {-1,198.6f,-1,200.7f,G_PUMP,4}, {-1,201.4f,-1,204.9f,G_KOPF,0},
    {58,-.2f,58,.5f,G_GESICHT,0}, {59,.2f,59,-.2f,G_FRAGE,0}, {60,.2f,60,-.2f,G_LEER,0}, {61,.3f,-1,239.4f,G_NACKEN,0},
    {-1,239.45f,-1,240.3f,G_SCHLAG,0}, {-1,240.4f,-1,242.6f,G_PUMP,0},
    {-1,248.55f,-1,249.4f,G_SCHLAG,0}, {-1,249.5f,-1,252.1f,G_PUMP,4}, {64,.15f,64,-.1f,G_LEER,2}, {65,.2f,65,-.2f,G_HERZ,5},
    {67,.15f,67,-.1f,G_KOPF,0}, {68,.4f,69,-.4f,G_BEIF,2},
};
/* Oberkörper vor/zurück und Kopfneigung (GLEHN) */
static const float GLEHN[][4] = {{23.4f,25.03f,.03f,-.2f},{18.8f,21,.07f,-.04f},{57,59.8f,.06f,-.05f},{78.6f,80.8f,.08f,.02f},{91.4f,94,.1f,0},{94.2f,96.5f,-.02f,.12f},{99.3f,101.74f,.13f,.04f},
    {121.5f,124.6f,-.03f,-.06f},{172.6f,175.08f,.13f,.04f},{196,200,-.02f,-.08f},{201.2f,205.4f,.04f,.18f},{224.6f,228.4f,.1f,.03f},{243,247.76f,.15f,.05f}};
/* Blick zur Seite (GBLICK): hy = Drehung, hx = Neigung */
static const float GBLICK[][4] = {{43.5f,45.9f,.62f,.02f},{52.1f,53.7f,-.42f,-.14f},{60.2f,62.6f,.52f,.06f},{70.6f,72.9f,.05f,-.16f},{122.2f,124.8f,0,-.18f},
    {136.3f,138.1f,.72f,.02f},{138.5f,140.6f,-.42f,-.15f},{157,159.2f,.28f,.32f},{159.5f,161.7f,.58f,.03f},{196.6f,200.3f,.45f,.05f},{225,227.6f,0,.06f}};
static float gzeit(int l, float d, int ende) { return l < 0 ? d : (ende ? ZEILEN[l].t1 : ZEILEN[l].t0) / 100.0f + d; }
static float gfenster(float T, float a, float b) { return T < a || T > b ? 0 : rampf(T, a, a + .45f) * (1 - rampf(T, b - .55f, b)); }
static void gestenplan(Pose *p, float T)
{
    int i, n = sizeof GPLAN / sizeof *GPLAN;
    float k = mvKick(T);
    for (i = 0; i < (int)(sizeof GLEHN / sizeof *GLEHN); i++) {
        float e = gfenster(T, GLEHN[i][0], GLEHN[i][1]);
        if (e > 0) { p->lean += GLEHN[i][2] * 2.5f * e; p->hx += GLEHN[i][3] * e; }
    }
    for (i = 0; i < (int)(sizeof GBLICK / sizeof *GBLICK); i++) {
        float e = gfenster(T, GBLICK[i][0], GBLICK[i][1]);
        if (e > 0) { p->ny += GBLICK[i][2] * e; p->hx += GBLICK[i][3] * e; }
    }
    for (i = 0; i < n; i++) {
        const GPlan *g = &GPLAN[i];
        float a = gzeit(g->la, g->da, 0), b = gzeit(g->lb, g->db, 1), e, u, s;
        V3 z;
        if (T < a || T > b) continue;
        e = g->art == G_SCHLAG ? 1 : gfenster(T, a, b);
        u = (T - a) / (b - a); s = T - a;
        switch (g->art) {
        case G_HERZ: z = v3(-.03f, g->opt == 1 ? .4f : .34f, .2f + (g->opt == 5 ? .08f * (1 - powf(1 - fmodf((T - BEAT0) / BEAT, 1), 4)) : .012f * sinf(s * 2 * PI / BEAT))); break;
        case G_BRUST: z = v3(-.05f, .38f, .24f); break;
        case G_LOS: z = v3(-.24f, .56f, .44f); break;
        case G_KOPF: { float q = clampf(s / 1.6f, 0, 1); z = vlerp(v3(-.2f, .72f, .3f), v3(-.15f, .86f, .06f), q); p->hx += .2f * e; break; }
        case G_STIRN: z = v3(-.1f, .82f, .2f); p->hx += .18f * e; break;
        case G_GESICHT: z = vlerp(v3(-.1f, .84f, .2f), v3(-.06f, .7f, .2f), u); p->hx += .15f * e; break;
        case G_NACKEN: z = v3(-.12f, .8f, -.08f); p->hx -= .1f * e; break;
        case G_WANGE: z = v3(-.1f, .74f, .19f); break;
        case G_SCHLAG: { float q = u < .75f ? u / .75f : 1 - (u - .75f) * 4; z = vlerp(p->handR, v3(-.19f, .78f, .42f), clampf(q, 0, 1)); break; }
        case G_PUMP: { float h = g->opt == 4 ? 1.35f : 1; z = v3(-.16f, .62f + k * .12f * h, .42f - k * .06f * h); p->lean += .06f * e; break; }
        case G_FAUST: z = v3(-.14f, g->opt == 3 ? .5f : .66f, .4f); z.y += .02f * sinf(T * 27); p->lean += .05f * e; break;
        case G_LEER: z = vlerp(v3(-.2f, .55f, .45f), g->opt == 1 ? v3(-.24f, .76f, .55f) : g->opt == 2 ? v3(-.4f, .6f, .48f) : v3(-.26f, .66f, .56f), smoothf(clampf(u * 2.2f, 0, 1))); p->lean += .08f * e; break;
        case G_OFFEN: z = v3(-.28f, .6f, .52f); break;
        case G_ERZ: z = v3(-.2f, .56f + .03f * sinf(s * 3), .46f); break;
        case G_FRAGE: z = v3(-.32f, .58f, .46f); break;
        case G_ZEIG: z = v3(-.22f, .64f, .58f); break;
        case G_BEIF: z = v3(g->opt == 2 ? -.52f : -.44f, .52f, .38f); p->ny -= .35f * e; p->twist -= .12f * e; break;
        default: continue;
        }
        p->handR = vlerp(p->handR, z, e);
    }
}

static void kopfGroove(Pose *p, float T, int chorus, float stark)
{
    float k = mvKick(T), bt = (T - BEAT0) / BEAT;
    p->hx += (.03f * sinf(bt * PI * 2) * (chorus ? 1.6f : .6f) - (chorus ? k * .05f : 0)) * stark;
    p->ny += .06f * sinf(T * .7f) * stark + .03f * sinf(T * 1.9f);
    p->hz += .04f * sinf(T * .9f + 1) * stark;
    p->lean += (chorus ? .04f * k : 0);
}

/* Intro-Konstanten (intro.json) */
#define VS_G0 .5f
#define VS_G1 3.9f
static V3 VS_VON = {-1.2f, 0, -5.6f}, VS_W = {-.48f, 0, -1.42f}, VS_E = {-.15f, 0, -1.36f};
static float vsTuer(float V)
{
    const float a = 4.6f, z = 6.45f, AUF = .8f, HALB = .22f;   /* intro.json tuerAuf/tuerZu, 65-intro.js */
    if (V < a) return 0;
    if (V < 5.45f) return AUF * smoothf((V - a) / .55f);
    if (V < z - .38f) return lerpf(AUF, HALB, smoothf((V - 5.45f) / .6f));
    if (V < z) { float u = (V - (z - .38f)) / .38f; return HALB * (1 - u * u); }
    return 0;
}

static float g_tuer, g_radio;
static int g_kas;
static V3 g_kasP;

static void stelle(float T)
{
    const char *mode = modusAt(T);
    int er = erAt(T), chorus = chorusAt(T), sing = singt(T);
    float laut = mvLaut(T);
    M34 seat;
    pose_sitzen(&PS);
    PS.mund = sing ? clampf(kurve8(K_STIMME, T) * 1.4f, 0, 1) : 0;
    PS.augen = (sing && chorus && laut > .75f) ? 0 : 1;
    if (fmodf(T + 100, 4.3f) < .12f) PS.augen = 0;  /* blinzeln */
    frauSicht = 0; frauVis = 0;
    g_tuer = 0; g_radio = 3; g_kas = 0;
    seat = m_mul(CARM, m_mul(m_trans(-.30f, .55f, -.36f), m_rotY(PI / 2)));
    if (!strcmp(mode, "intro")) {
        float V = T + IV;
        V3 pos;
        float h, sitz;
        float HW = atan2f(VS_W.x - VS_VON.x, VS_W.z - VS_VON.z), HG = atan2f(-.18f - VS_W.x, -.99f - VS_W.z);
        g_tuer = vsTuer(V);
        g_radio = V < 9.35f ? -1 : V < 10.85f ? .5f : V < 11.4f ? 1.5f : 2.5f;
        if (V < VS_G1) {
            float u = clampf((V - VS_G0) / (VS_G1 - VS_G0), 0, 1), ph = (V - VS_G0) * 5.2f;
            pos = vlerp(VS_VON, VS_W, u); h = HW;
            pose_stehen(&PS);
            if (V > VS_G0) {
                PS.fussL = v3(.12f, -.9f + .08f * fmaxf(0, sinf(ph)), .25f * sinf(ph));
                PS.fussR = v3(-.12f, -.9f + .08f * fmaxf(0, -sinf(ph)), -.25f * sinf(ph));
                PS.handL = v3(.24f, -.15f, -.12f * sinf(ph)); PS.handR = v3(-.24f, -.15f, .12f * sinf(ph));
            }
            PS.hx = V < 2.6f ? .05f : .16f;
            FIG_S = m_mul(CARM, m_mul(m_trans(pos.x, .95f, pos.z), m_rotY(h)));
        } else if (V < 5.3f) {
            float u = smoothf((V - 5.0f) / .3f);
            h = lerpf(HW, HG, smoothf((V - VS_G1 + .05f) / .45f));
            pos = VS_W;
            if (V >= 5.0f) { pos = vlerp(VS_W, VS_E, u); h = lerpf(HG, PI / 2, u); }
            pose_stehen(&PS);
            PS.hx = .2f;
            if (V > 3.75f && V < 5.0f) { PS.handR = vlerp(PS.handR, v3(-.2f, .05f, .45f), rampf(V, 3.75f, 4.3f)); PS.lean = .3f * rampf(V, 3.75f, 4.3f) * (1 - rampf(V, 4.7f, 5.0f)); }
            FIG_S = m_mul(CARM, m_mul(m_trans(pos.x, .95f, pos.z), m_rotY(h)));
        } else {
            sitz = smoothf((V - 5.3f) / .78f);
            pos = v3(lerpf(VS_E.x, -.30f, sitz), lerpf(.95f, .55f, smoothf(sitz / .55f)), lerpf(VS_E.z, -.36f, smoothf((sitz - .12f) / .83f)));
            if (sitz < 1) {
                Pose st; pose_stehen(&st);
                PS.fussL = vlerp(st.fussL, PS.fussL, sitz); PS.fussR = vlerp(st.fussR, PS.fussR, sitz);
                PS.handL = vlerp(st.handL, PS.handL, rampf(V, 6.15f, 6.55f)); PS.handR = vlerp(st.handR, PS.handR, rampf(V, 5.75f, 6.05f));
                PS.lean = .5f * smoothf(sitz / .3f) * (1 - smoothf((sitz - .62f) / .38f));
            }
            {   /* Schlüssel, Kassette */
                float k1 = rampf(V, 7.5f, 7.85f) * (1 - rampf(V, 9.35f, 9.65f)), k2 = rampf(V, 9.45f, 9.85f) * (1 - rampf(V, 10.75f, 11.55f));
                PS.handR = vlerp(PS.handR, v3(.12f, .33f, .86f), k1);
                PS.handR = vlerp(PS.handR, v3(-.36f, .24f, .84f), k2);
                PS.lean += .45f * k1 + .6f * k2; PS.twist -= .35f * k2;
                if (V >= 6.8f && V < 7.55f) { PS.ny = -.2f; PS.hx = -.1f; }
                else if (V >= 7.55f && V < 9.45f) { PS.ny = -.22f; PS.hx = .32f; }
                else if (V >= 9.45f && V < 10.85f) { PS.ny = .42f; PS.hx = .36f; }
                else if (V >= 10.85f) { float u = rampf(V, 10.85f, 11.8f); PS.ny = lerpf(.42f, 0, u); PS.hx = lerpf(.36f, -.05f, u); }
                g_kas = V < 10.7f;
                g_kasP = vlerp(v3(.29f, .9f, .045f), v3(.6f, .84f, 0), smoothf((V - 9.85f) / .8f));
            }
            FIG_S = m_mul(CARM, m_mul(m_trans(pos.x, pos.y, pos.z), m_rotY(PI / 2)));
        }
    } else if (!strcmp(mode, "fahrt")) {
        FIG_S = seat;
        if (T > 86.1f && T < 88.9f) PS.ny = .55f * rampf(T, 86.4f, 87.2f);
        if (T > 262.6f && T < 267.8f) PS.ny = .5f * rampf(T, 262.8f, 263.6f);
        kopfGroove(&PS, T, chorus, 1);
        gestenplan(&PS, T);
        if ((T > 83.7f && T < 88.9f) || (T > 262.58f && T < 267.84f)) {
            frauSicht = 1;
            frauVis = T < 100 ? rampf(T, 83.8f, 85) * (1 - rampf(T, 87.6f, 88.8f)) : rampf(T, 262.6f, 263.6f) * (1 - rampf(T, 265.4f, 267.6f));
            pose_sitzen(&PF); PF.frau = 1; PF.geist = 1;
            PF.handL = v3(.18f, .05f, .3f); PF.handR = v3(-.18f, .05f, .3f);
            PF.ny = .5f; PF.hx = .05f;
            if (T > 264) PF.handR = vlerp(PF.handR, v3(-.3f, .45f, .4f), rampf(T, 264.5f, 265.2f));
            FIG_F = m_mul(CARM, m_mul(m_trans(-.30f, .55f, .42f), m_rotY(PI / 2)));
        }
    } else if (!strcmp(mode, "park")) {
        pose_stehen(&PS);
        PS.handL = v3(.25f, .12f, .32f); PS.handR = v3(-.25f, .12f, .32f); /* Hände am Geländer */
        PS.lean = .12f;
        kopfGroove(&PS, T, 0, .5f);
        FIG_S = m_mul(m_trans(parkX + .4f, ROAD_Y + .95f, -6.05f), m_rotY(PI));
        if (T > 213.4f && T < 221.4f) {
            frauSicht = 1; frauVis = rampf(T, 213.4f, 214.8f) * (1 - rampf(T, 219.5f, 221.3f));
            pose_stehen(&PF); PF.frau = 1; PF.geist = 1; PF.ny = -.5f; PF.hx = .05f;
            FIG_F = m_mul(m_trans(parkX - .45f, ROAD_Y + .95f, -6.05f), m_rotY(PI));
        }
        if (T > 214 && T < 221) PS.ny = -.35f * rampf(T, 214.5f, 215.5f) * (1 - rampf(T, 219.5f, 220.5f));
    } else {
        /* Haube: Rückblende oder Morgen. Sitzen auf der Motorhaube, Blick nach vorn (Meer) */
        float z = er ? -.36f : 0;
        pose_sitzen(&PS);
        PS.handL = v3(.25f, -.08f, .05f); PS.handR = v3(-.25f, -.08f, .05f);
        PS.fussL = v3(.12f, -.85f, .45f); PS.fussR = v3(-.12f, -.85f, .5f);
        PS.ny = er ? (T > 148.7f && T < 151.2f ? .15f : .42f) : 0;
        PS.lean = -.08f;
        kopfGroove(&PS, T, 0, er ? .35f : .8f);
        if (!er && sing) gesten(&PS, T, 0, .7f);
        FIG_S = m_mul(CARM, m_mul(m_trans(1.55f, 1.02f, z), m_rotY(PI / 2)));
        if (er) {
            frauSicht = 1; frauVis = 1;
            pose_sitzen(&PF); PF.frau = 1; PF.geist = 0;
            PF.handL = v3(.25f, -.08f, .05f); PF.handR = v3(-.25f, -.08f, .05f);
            PF.fussL = PS.fussL; PF.fussR = PS.fussR;
            PF.ny = er == 1 ? -.55f : -.35f; PF.hx = er == 1 ? -.05f : .05f;
            PF.mund = 0; PF.augen = 1;
            FIG_F = m_mul(CARM, m_mul(m_trans(1.55f, 1.02f, .36f), m_rotY(PI / 2)));
        }
    }
    headS = kopfWelt(&FIG_S, &PS);
    if (frauSicht) headF = kopfWelt(&FIG_F, &PF);
    {
        M34 R = m_mul(FIG_S, m_rotY(PS.ny));
        faceDirS = m_dir(&R, v3(0, 0, 1));
    }
}

/* ---------------- Kameraeinstellungen ---------------- */
typedef struct { V3 p, l; float fov, r; int g; } Shot;
static float OPTv(const Schnitt *c, int i, float def) { return (c->hat >> i) & 1 ? c->o[i] : def; }
#define O_A0 0
#define O_W 1
#define O_DIR 2
#define O_U 3
#define O_P0 4
#define O_FOV 5
#define O_R 6
#define O_ROLL 7
#define O_CRASH 8
#define O_ACC 9
#define O_WHIP 10

static Shot shot(int k, float s, float d, const Schnitt *c)
{
    Shot S; float e, a, u;
    V3 h = headS;
    memset(&S, 0, sizeof S);
    S.fov = 46;
    switch (k) {
    case K_kran: e = smoothf(s / fmaxf(d, 1.5f)); S.p = carP(lerpf(-10, -6.2f, e), lerpf(15, 2.1f, e), lerpf(2.6f, .4f, e)); S.l = carP(lerpf(1, 6, e), lerpf(0, 1, e), 0); S.fov = lerpf(52, 44, e); break;
    case K_luft: S.p = carP(-60 - s * 1.5f, 30 - s * .8f, -70); S.l = carP(25, 0, 8); S.fov = 40; break;
    case K_drohne: a = s * .12f; S.p = carP(sinf(a) * 4, 16 + s * 2.2f, cosf(a) * 4); S.l = carP(3, 0, 0); S.fov = 46; break;
    case K_topDown: S.p = carP(.4f, lerpf(10, 13, s / fmaxf(d, 1)), .1f); S.l = carP(1, 0, 0); S.fov = 42; S.r = OPTv(c, O_R, .4f) + s * .18f; break;
    case K_orbit: { float dir = OPTv(c, O_DIR, 1); a = OPTv(c, O_A0, -2.5f) + dir * s * OPTv(c, O_W, .55f);
        S.p = carP(cosf(a) * 6.4f, 1.55f + .35f * sinf(s * .9f), sinf(a) * 2.4f); S.l = carP(.3f, 1, 0); S.fov = OPTv(c, O_FOV, 46); S.r = -dir * .05f; } break;
    case K_tief: S.p = carP(4 - s * .4f, .28f, 2.2f); S.l = carP(-1.2f, .75f, .2f); S.fov = 50; S.r = OPTv(c, O_R, .06f); break;
    case K_tiefVorn: S.p = carP(7.2f - s * .35f, .34f, -.75f); S.l = carP(0, .95f, -.35f); S.fov = 40; S.r = OPTv(c, O_R, -.04f); break;
    case K_vorbei: { float X = distAt(c->t + d * OPTv(c, O_U, .8f)); S.p = v3(X, ROAD_Y + .8f, 4.5f); S.l = carP(.6f, .85f, 0); S.fov = 46; } break;
    case K_laterne: { float X = kamLaterne(distAt(c->t + d * .6f)) + 1.2f; S.p = v3(X, ROAD_Y + 6.2f, .3f); S.l = carP(.4f, .6f, 0); S.fov = 50; } break;
    case K_seite: S.p = carP(2.5f - s * .6f, .95f, -6.2f); S.l = carP(-.2f, .95f, 0); S.fov = 34; break;
    case K_radVorn: S.p = carP(.35f + s * .1f, .38f, -1.45f); S.l = carP(1.6f, .34f, -.84f); S.fov = 50; break;
    case K_pov: S.p = carP(.18f, 1.38f, -.36f); S.l = carP(14, 1.05f, -.25f); S.fov = 50; break;
    case K_tropfen: S.p = carP(.5f, 1.33f, .14f); S.l = carP(10, 1.0f + .08f * sinf(s * .8f), .25f); S.fov = 30; break;
    case K_seitSpiegel: { float p0 = OPTv(c, O_P0, 0); e = smoothf(p0 + (1 - p0) * clampf(s / d, 0, 1));
        S.p = carP(lerpf(.36f, .52f, e), lerpf(1.1f, 1.07f, e), lerpf(-1.28f, -1.17f, e)); S.l = carP(.92f, 1.018f, -1.0f); S.fov = lerpf(32, 27, e); S.r = .035f; } break;
    case K_schalNah: e = smoothf(clampf(s / d, 0, 1)); S.p = carP(lerpf(.46f, .3f, e), lerpf(1.05f, .95f, e), lerpf(.2f, .3f, e)); S.l = carP(-.14f, lerpf(.68f, .64f, e), .47f); S.fov = lerpf(46, 34, e); break;
    case K_schalSchulter: S.p = carP(-.45f + s * .012f, 1.45f, -.1f); S.l = carP(-.2f, .7f, .48f); S.fov = 52 - s * .8f; break;
    case K_hand: S.p = carP(.52f - s * .01f, 1.21f, -.2f); S.l = carP(.27f, 1.04f, -.53f); S.fov = 30; break;
    case K_innen: S.p = carP(-1.45f, 1.38f, .5f); S.l = carP(.7f, 1.1f, -.12f); S.fov = 52; break;
    case K_front: S.p = carP(2.05f, 1.36f, -.33f); S.l = vadd(h, v3(0, .02f, 0)); S.fov = OPTv(c, O_FOV, 24) - s * .25f; S.r = OPTv(c, O_R, 0); S.g = 1; break;
    case K_frontNah: S.p = carP(2.15f, 1.3f, -.36f); S.l = h; S.fov = 18.5f - s * .2f; S.r = OPTv(c, O_R, 0); S.g = 1; break;
    case K_frontPush: e = OPTv(c, O_ACC, 0) ? powf(s / d, 2.4f) : smoothf(s / d);
        S.p = carP(lerpf(3.6f, 2.1f, e), lerpf(1.52f, 1.36f, e), -.36f); S.l = vadd(h, v3(0, lerpf(-.05f, 0, e), 0)); S.fov = lerpf(32, 17.5f, e); S.r = OPTv(c, O_R, 0); S.g = 1; break;
    case K_bogen: { V3 L; M34 inv = CARM; float dir = OPTv(c, O_DIR, 1); u = smoothf(s / d); a = dir > 0 ? lerpf(-.12f, .42f, u) : lerpf(.42f, -.12f, u);
        { V3 q = vsub(h, CARM.t); L = v3(inv.m[0] * q.x + inv.m[3] * q.y + inv.m[6] * q.z, 0, inv.m[2] * q.x + inv.m[5] * q.y + inv.m[8] * q.z); }
        S.p = carP(L.x + cosf(a) * 2.45f, 1.42f, L.z + sinf(a) * 2.45f); S.l = h; S.fov = 21; S.r = lerpf(-.06f, .06f, u); S.g = 1; } break;
    case K_frontTief: S.p = carP(1.95f, 1.13f, -.5f); S.l = vadd(h, v3(0, .03f, 0)); S.fov = 27 - s * .3f; S.r = OPTv(c, O_R, -.05f); S.g = 1; break;
    case K_dreiviertel: S.p = carP(2.0f - s * .05f, 1.42f, -1.05f - s * .03f); S.l = h; S.fov = 25; S.r = OPTv(c, O_R, 0); S.g = 1; break;
    case K_seiteNah: S.p = carP(.32f + s * .05f, 1.37f, -1.65f); S.l = h; S.fov = fmaxf(28, 32 - s * .4f); S.r = OPTv(c, O_R, 0); S.g = 1; break;
    case K_profil: S.p = carP(.05f + s * .03f, 1.33f, .55f); S.l = vadd(h, v3(0, -.01f, 0)); S.fov = 35; S.g = 1; break;
    case K_innenSpiegel: S.p = carP(.2f, 1.37f, -.02f); S.l = vadd(h, v3(0, .01f, 0)); S.fov = 56; S.r = OPTv(c, O_R, 0); S.g = 1; break;
    case K_frontZwei: S.p = carP(2.3f, 1.42f, 0); S.l = carP(-.3f, 1.28f, 0); S.fov = 38 - s * .3f; S.g = 1; break;
    case K_beifahrer: S.p = carP(2.1f, 1.3f, .5f); S.l = vsub(headF, v3(0, .1f, 0)); S.fov = 26 - s * .4f; break;
    case K_haubeTotale: S.p = carP(-4.2f + s * .12f, 2.1f, 2.4f); S.l = carP(3, 1.3f, -.4f); S.fov = 40; break;
    case K_haubeZwei: S.p = carP(1.75f, 1.55f, 2.9f - s * .05f); S.l = carP(1.5f, 1.55f, 0); S.fov = 32; break;
    case K_haubeIhr: S.p = carP(3.2f, 1.7f, -.7f); S.l = headF; S.fov = 27; break;
    case K_haubeIhm: { V3 f = faceDirS, cf = m_dir(&CARM, v3(1, 0, 0)), dd; f.y = 0; f = vnorm(f); cf.y = 0; cf = vnorm(cf);
        dd = vnorm(vadd(vmul(f, .6f), cf)); h = vadd(h, v3(0, -.03f, 0));
        S.p = vadd(vadd(h, vmul(dd, 2.3f + s * .03f)), v3(0, .12f, 0)); S.l = h; S.fov = 30; S.g = 1; } break;
    case K_haubeMeer: S.p = carP(-1.6f - s * .2f, 1.9f, -2.6f); S.l = carP(4, 1.5f, 1); S.fov = 38; break;
    case K_haubeHinten: S.p = carP(-6 - s * .3f, 2.2f, 1.5f); S.l = carP(10, 2.6f, -1); S.fov = 44; break;
    case K_feuer: S.p = carP(4.3f, 1.1f, 1.6f); S.l = carP(1.6f, 1.2f, 0); S.fov = 38; break;
    case K_feuerNah: S.p = carP(4.3f, 1.45f, -1.1f); S.l = carP(1.55f, 1.65f, .1f); S.fov = 30; break;
    case K_gelHinten: S.p = v3(parkX - 4.5f + s * .2f, ROAD_Y + 2, -2.6f); S.l = v3(parkX + .5f, ROAD_Y + 1.2f, -12); S.fov = 44; break;
    case K_gelNah: S.p = v3(h.x + .35f, h.y + .05f, h.z - 1.25f - s * .02f); S.l = h; S.fov = OPTv(c, O_ACC, 0) ? lerpf(36, 28.5f, powf(s / d, 2.4f)) : 34; S.g = 1; break;
    case K_gelZwei: S.p = v3(parkX - 2.2f, ROAD_Y + 1.5f, -4.2f); S.l = v3(parkX + .4f, ROAD_Y + 1.5f, -6.4f); S.fov = 40; break;
    case K_gelMeer: S.p = v3(parkX + 3 - s * .3f, ROAD_Y + .5f, -15); S.l = v3(parkX, ROAD_Y + 1.6f, -6.2f); S.fov = 30; break;
    case K_morgenLuft: S.p = carP(14 + s * .6f, 9 + s * .4f, -6); S.l = carP(-5, 1, 5); S.fov = 44; break;
    case K_morgenOrbit: a = OPTv(c, O_A0, 0) + s * OPTv(c, O_W, .35f); S.p = carP(1 + cosf(a) * 6, 9.5f - s * .25f, sinf(a) * 6); S.l = carP(1.4f, 1.2f, 0); S.fov = 40; break;
    case K_rotTele: S.p = carP(-.45f, 1.42f, .5f); S.l = carP(90, 1.1f + .05f * sinf(s * .7f), .9f); S.fov = 11.5f - s * .3f; break;
    case K_rotLichter: S.p = carP(-1.12f + s * .04f, 1.47f, -.02f); S.l = carP(20, 1.12f, -.25f); S.fov = 30; break;
    case K_scheibenInnen: S.p = carP(.35f, 1.3f, -.1f); S.l = carP(.75f, 1.28f, 6); S.fov = 44; break;
    case K_scheibenAussen: S.p = carP(3.4f + s * .25f, 1.2f, -5.3f); S.l = carP(-1.2f, 1.3f, 4.5f); S.fov = 40; break;
    case K_scheibenNah: S.p = carP(.05f, 1.32f, .25f); S.l = carP(.2f, 1.38f, 6); S.fov = 30 - s * 1.5f; break;
    case K_morgenHoch: S.p = carP(10 + s * 1.2f, 6 + s * 2.4f, 4 + s * .8f); S.l = carP(-30, 0, -10); S.fov = 46; break;
    /* Vorspann */
    case K_vAnkunft: S.p = carP(1.05f - s * .12f, 2.75f - s * .32f, 1.7f - s * .1f); S.l = vlerp(vadd(h, v3(0, -.35f, 0)), carP(-.3f, .9f, -1.2f), .2f); S.fov = 25 - s * .5f; break;
    case K_vSchritte: { V3 f = m_apply(&FIG_S, v3(0, -.95f, 0)), dd = m_dir(&FIG_S, v3(0, 0, 1)), q; dd.y = 0; dd = vnorm(dd); q = v3(dd.z, 0, -dd.x);
        S.p = vadd(vadd(vadd(f, vmul(q, 1.05f)), vmul(dd, .55f - s * .12f)), v3(0, .2f, 0)); S.l = vadd(vadd(f, vmul(dd, .12f)), v3(0, .14f, 0)); S.fov = 38; } break;
    case K_vGriff: S.p = carP(2.35f - s * .15f, 1.3f, -1.3f - s * .05f); S.l = carP(-.42f, 1.0f, -1.5f); S.fov = 44 - s * 2.5f; break;
    case K_vEinstieg: S.p = carP(.02f - s * .03f, 1.12f, .55f); S.l = carP(-.22f, 1.12f - s * .06f, -1.2f + s * .12f); S.fov = 54; break;
    case K_vKnall: S.p = carP(3.1f - s * .2f, .92f, -3.1f); S.l = carP(-.15f, .92f, -.9f); S.fov = 34; break;
    case K_vSpiegel: S.p = carP(-.02f + s * .03f, 1.38f, -.1f); S.l = carP(.5f, 1.36f, 0); S.fov = 24 - s * 2; break;
    case K_vZuendung: S.p = carP(.4f, .72f, .12f); S.l = carP(.56f, .9f, -.25f); S.fov = 31 - s * 2.5f; break;
    case K_vBlick: S.p = carP(-.12f + s * .04f, 1.18f, .42f); S.l = carP(.9f, 1.0f, -.45f); S.fov = 44; break;
    case K_vFront: S.p = carP(4.5f - s * .3f, .72f, -1.35f); S.l = carP(.6f, 1.05f, -.25f); S.fov = 33; break;
    case K_vKassette: S.p = carP(.26f + s * .06f, 1.0f, .34f); S.l = vlerp(carP(g_kasP.x, g_kasP.y, g_kasP.z), carP(.5f, .88f, 0), .35f); S.fov = 30; break;
    case K_vRadio: u = smoothf(s / .95f); S.p = carP(lerpf(.3f, .45f, u), lerpf(.99f, .9f, u), lerpf(.3f, .12f, u)); S.l = carP(.632f, .84f, .005f); S.fov = 27 - u * 3; break;
    case K_vAufbruch: S.p = carP(-4.2f - s * 2.6f, 1.7f + s * 4.2f, -2.4f - s * 2.2f); S.l = carP(1.2f + s * 2.5f, .5f, 0); S.fov = 44; break;
    default: S.p = carP(-8, 2.4f, -.6f); S.l = carP(6, 1, 0); break;
    }
    return S;
}

static V3 wob(float T, float a, float f)
{
    return v3(sinf(T * 1.3f * f) * a + sinf(T * 2.9f * f + 1) * a * .4f, sinf(T * 1.7f * f + 2) * a * .7f, sinf(T * 1.1f * f + 4) * a);
}

/* ---------------- Palette ---------------- */
static const float RB[16][2][3] = {
    {{.42f, .45f, .5f}, {.86f, .88f, .92f}}, {{.2f, .22f, .48f}, {.78f, .62f, 1}}, {{.86f, .6f, .47f}, {1, .9f, .82f}}, {{.6f, .58f, .55f}, {.93f, .91f, .87f}},
    {{.36f, .22f, .14f}, {.72f, .52f, .36f}}, {{1, .6f, .22f}, {1, .95f, .75f}}, {{.92f, .12f, .1f}, {1, .7f, .6f}}, {{1, .18f, .58f}, {1, .8f, .95f}},
    {{.15f, .85f, 1}, {.8f, 1, 1}}, {{.1f, .4f, .48f}, {.6f, .92f, .96f}}, {{.24f, .2f, .55f}, {.76f, .7f, 1}}, {{.56f, .46f, .38f}, {.92f, .84f, .74f}},
    {{.2f, .72f, .32f}, {.72f, 1, .72f}}, {{.76f, .76f, .8f}, {1, 1, 1}}, {{.62f, .24f, .2f}, {.96f, .6f, .5f}}, {{.6f, .3f, 1}, {.9f, .8f, 1}}};

static void palette(float T, int grade, float ps, float flash, float white, float fade, float tagMix)
{
    int r, l, k;
    float kick = T > 0 ? mvKick(T) : 0, hue = T * 6;
    for (r = 0; r < 16; r++) {
        float b[3], li[3];
        for (k = 0; k < 3; k++) { b[k] = RB[r][0][k]; li[k] = RB[r][1][k]; }
        if (r == R_HIMMEL) {
            if (grade == 1) { float a[3] = {.98f, .62f, .55f}, c[3] = {1, .9f, .8f}; for (k = 0; k < 3; k++) { b[k] = a[k]; li[k] = c[k]; } }
            else if (grade == 3) { float a[3] = {lerpf(.6f, 1, tagMix), lerpf(.4f, .66f, tagMix), lerpf(.55f, .6f, tagMix)}, c[3] = {1, .93f, .85f}; for (k = 0; k < 3; k++) { b[k] = a[k]; li[k] = c[k]; } }
        }
        if (r == R_MEER && (grade == 1 || grade == 3)) { float a[3] = {.26f, .38f, .44f}, c[3] = {1, .82f, .7f}; for (k = 0; k < 3; k++) { b[k] = a[k]; li[k] = c[k]; } }
        for (l = 0; l < 16; l++) {
            float c[3], lum;
            for (k = 0; k < 3; k++) c[k] = l <= 11 ? b[k] * powf(l / 11.0f, .95f) : lerpf(b[k], li[k], (l - 11) / 4.0f);
            lum = .3f * c[0] + .59f * c[1] + .11f * c[2];
            if (grade == 0) {
                c[0] *= .88f; c[1] *= .94f; c[2] *= 1.1f;
                if (ps > .01f) {   /* Refrain: Magenta oben, Cyan unten – hier als pulsierende Tönung */
                    float hm = .5f + .5f * sinf(hue * .02f), a = ps * (.35f + .2f * kick);
                    float tint[3] = {lerpf(1.25f, .75f, hm), lerpf(.6f, 1.05f, hm), 1.25f};
                    for (k = 0; k < 3; k++) c[k] = lerpf(c[k], c[k] * tint[k] + lum * .1f, a);
                }
            } else if (grade == 1) { float s[3] = {1.12f, .96f, .74f}; for (k = 0; k < 3; k++) c[k] = lerpf(c[k], lum * s[k], .38f) * 1.06f; }
            else if (grade == 2) { float s[3] = {1.15f, .95f, .78f}; for (k = 0; k < 3; k++) c[k] = lerpf(c[k], c[k] * s[k], .6f); }
            else if (grade == 3) { float s[3] = {1.1f, .95f, .92f}; for (k = 0; k < 3; k++) c[k] *= s[k]; if (ps > .01f) { c[0] = lerpf(c[0], c[0] * 1.2f, ps * .5f); c[2] = lerpf(c[2], c[2] * 1.15f, ps * .4f); } }
            for (k = 0; k < 3; k++) {
                float v = c[k];
                v = v + (.88f - v) * flash * .3f;
                v = v + (1 - v) * white;
                v *= 1 - fade;
                pal[(r * 16 + l) * 3 + k] = (r == 0 && l == 0) ? 0 : (unsigned char)clampf(v * 63 + .5f, 0, 63);
            }
        }
    }
}

/* ---------------- Text ---------------- */
static void zeichen(int x, int y, unsigned char ch, int col, int sx, int sy)
{
    int i, j, a, b;
    const unsigned char *g = FONT16 + ch * 16;
    for (j = 0; j < 16; j++) for (i = 0; i < 8; i++) if (g[j] & (0x80 >> i))
        for (b = 0; b < sy; b++) for (a = 0; a < sx; a++) {
            int px = x + i * sx + a, py = y + j * sy + b;
            if (px >= 0 && px < W && py >= 0 && py < H) fb[py * W + px] = (unsigned char)col;
        }
}
static int textbreite(const char *s, int sp) { return (int)strlen(s) * (8 + sp) - sp; }


static void untertitel(float T)
{
    int i, z = -1, n, w0, x, tot = 0, zeilen2 = 0, br, y;
    float a, t0, t1;
    for (i = 0; i < N_ZEILEN; i++) if (T >= ZEILEN[i].t0 / 100.0f - .3f && T <= ZEILEN[i].t1 / 100.0f + .7f) z = i;
    if (z < 0) return;
    t0 = ZEILEN[z].t0 / 100.0f; t1 = ZEILEN[z].t1 / 100.0f;
    a = fminf(1, fminf((T - (t0 - .3f)) / .3f, (t1 + .7f - T) / .4f));
    if (a <= 0) return;
    n = ZEILEN[z].n; w0 = ZEILEN[z].w0;
    for (i = 0; i < n; i++) tot += (int)strlen(WOERTER[w0 + i].w) * 8 + (i ? 8 : 0);
    if (tot > 312) zeilen2 = 1;
    {
        int start = 0, ende = n, row;
        int split = n;
        if (zeilen2) { int acc = 0; for (i = 0; i < n; i++) { acc += (int)strlen(WOERTER[w0 + i].w) * 8 + 8; if (acc > tot / 2) { split = i + 1; break; } } }
        for (row = 0; row < (zeilen2 ? 2 : 1); row++) {
            int a0 = row ? split : start, a1 = row || !zeilen2 ? ende : split;
            br = 0;
            for (i = a0; i < a1; i++) br += (int)strlen(WOERTER[w0 + i].w) * 8 + (i > a0 ? 8 : 0);
            x = 160 - br / 2;
            y = zeilen2 ? 163 + row * 16 : 170;
            for (i = a0; i < a1; i++) {
                const Wort *w = &WOERTER[w0 + i];
                float s = w->s / 100.0f, e = w->e / 100.0f;
                int on = T >= s, cur = on && T < e + .05f, lv = (int)((cur ? 15 : on ? 12 : 5) * a), col = PIX(R_WEISS, lv);
                const char *c;
                if (cur) col = PIX(R_WEISS, (int)(15 * a));
                for (c = w->w; *c; c++, x += 8) { zeichen(x + 1, y + 1, (unsigned char)*c, PIX(R_GRAU, 0), 1, 1); zeichen(x, y, (unsigned char)*c, col, 1, 1); }
                x += 8;
            }
        }
    }
    (void)tot;
}

static void karte(float T, float a0, float a1, const char *h, const char *u, const char *k)
{
    float a, sp;
    int lv, x;
    if (T < a0 || T > a1) return;
    a = fminf(1, fminf((T - a0) / 1.2f, (a1 - T) / 1.2f));
    sp = lerpf(2.3f, 3.7f, (T - a0) / (a1 - a0));
    lv = (int)(15 * a);
    if (lv <= 0) return;
    x = 160 - textbreite(h, (int)sp) / 2;
    {
        const char *c; int xx = x;
        for (c = h; *c; c++, xx += 8 + (int)sp) { zeichen(xx + 1, 85, (unsigned char)*c, PIX(R_HIMMEL, 2), 1, 1); zeichen(xx, 84, (unsigned char)*c, PIX(R_WEISS, lv), 1, 1); }
    }
    {
        const char *c; int xx = 160 - textbreite(u, 2) / 2;
        for (c = u; *c; c++, xx += 10) zeichen(xx, 106, (unsigned char)*c, PIX(R_WEISS, (int)(lv * .85f)), 1, 1);
    }
    if (k) {
        const char *c; int xx = 160 - textbreite(k, 1) / 2;
        for (c = k; *c; c++, xx += 9) zeichen(xx, 122, (unsigned char)*c, PIX(R_WEISS, (int)(lv * .6f)), 1, 1);
    }
}

/* ---------------- Bildeffekte ---------------- */
static unsigned char halt[W * H];
static int haltKey = -1;
static unsigned char vig[W * VH];

static void pixeln(int n)
{
    int x, y, i, j;
    for (y = VY0; y < VY1; y += n) for (x = 0; x < W; x += n) {
        unsigned char c = fb[y * W + x];
        for (j = 0; j < n && y + j < VY1; j++) for (i = 0; i < n && x + i < W; i++) fb[(y + j) * W + x + i] = c;
    }
}
static void glitch(int F, float st)
{
    int n = 2 + (int)(st * 7), i;
    static unsigned char row[W];
    for (i = 0; i < n; i++) {
        int y = VY0 + (int)(hashf(F * 13 + i) * (VH - 10)), h = 1 + (int)(hashf(F * 7 + i * 3) * 12 * st), dx = (int)((hashf(F * 5 + i * 11) - .5f) * 36 * st), j, x;
        for (j = 0; j < h && y + j < VY1; j++) {
            memcpy(row, fb + (y + j) * W, W);
            for (x = 0; x < W; x++) { int sx = x - dx; if (sx < 0) sx = 0; if (sx >= W) sx = W - 1; fb[(y + j) * W + x] = row[sx]; }
        }
    }
}

/* ---------------- Verkehr ---------------- */
static void verkehr(float T, float gegen, float ahead, int glows)
{
    float camx = CAM_p.x, d = kurve_eval(VKGEGEN, sizeof VKGEGEN / sizeof VKGEGEN[0], T) * gegen;
    int k, k0, k1;
    if (d > .01f) {
        k0 = (int)floorf((camx - 80 + 14 * T) / 28); k1 = (int)floorf((camx + 320 + 14 * T) / 28);
        for (k = k0; k <= k1; k++) {
            float x;
            if (hashf(k * 7 + 3) > d) continue;
            x = k * 28 + hashf(k) * 14 - 14 * T;
            om_push();
            OM = m_mul(m_trans(x, ROAD_Y, -1.9f), m_rotY(PI));
            if (glows) fremdauto_glows(1); else fremdauto(k & 7, 1);
            om_pop();
        }
    }
    if (ahead > 0) {
        for (k = 0; k < 3; k++) {
            float x = WS.dist + 22 + k * 13 + sinf(T * .3f + k) * 2;
            om_push();
            OM = m_trans(x, ROAD_Y, k == 1 ? -1.9f : 1.9f);
            if (k == 1) om_mul(m_rotY(PI));
            if (glows) fremdauto_glows(k == 1); else fremdauto(k + 2, k == 1);
            om_pop();
        }
    }
}

/* ---------------- Szene zeichnen (auch für den Spiegel) ---------------- */
static void schilder(float T);
static float g_licht, g_innenK;
static int g_bremse, g_feuer;
static M34 FEUERM;

static void szene(float T, int spiegel)
{
    welt_hintergrund();
    r_clear_z();
    welt_zeichnen();
    om_push(); OM = CARM;
    auto_zeichnen(g_licht, g_tuer, 1, g_radio, g_bremse);
    if (g_kas) { r_box(g_kasP.x, g_kasP.y, g_kasP.z, .1f, .016f, .064f, MAT(R_GRAU, 9)); }
    if (strcmp(modusAt(T), "haube") && strcmp(modusAt(T), "park")) {
        /* roter Schal auf dem Beifahrersitz (wenn sie nicht dort sitzt) */
        if (!frauSicht) {
            r_quad(v3(-.5f, .63f, .25f), v3(-.15f, .63f, .3f), v3(-.12f, .63f, .62f), v3(-.48f, .63f, .58f), MAT(R_ROT, 7) | F_ZWEI);
            r_quad(v3(-.52f, .63f, .3f), v3(-.6f, .95f, .36f), v3(-.6f, .95f, .55f), v3(-.52f, .63f, .55f), MAT(R_ROT, 6) | F_ZWEI);
        }
    }
    om_pop();
    om_push(); OM = FIG_S; figur(&PS); om_pop();
    if (frauSicht && frauVis > .05f) {
        Pose q = PF;
        om_push(); OM = FIG_F;
        if (q.geist) { q.geist = 1 + (int)(14 * frauVis); }
        figur(&q);
        om_pop();
    }
    if (g_feuer) { om_push(); OM = FEUERM; feuer_zeichnen(T); om_pop(); }
    if (WS.gegen > 0 || WS.ahead > 0) verkehr(T, WS.gegen, WS.ahead, 0);
    schilder(T);
    if (T > 138.2f && T < 142.62f) {
        Pose a, b; float x = CARM.t.x;
        pose_stehen(&a); pose_stehen(&b); b.frau = 1; a.geist = 9; b.geist = 11; b.ny = .4f;
        om_push(); OM = m_mul(m_trans(x - .4f, ROAD_Y + .95f, 6.4f), m_rotY(PI)); figur(&a); om_pop();
        om_push(); OM = m_mul(m_trans(x + .4f, ROAD_Y + .95f, 6.4f), m_rotY(PI)); figur(&b); om_pop();
    }
    /* Lichthöfe */
    welt_glows();
    om_push(); OM = CARM; auto_glows(g_licht, g_bremse);
    if (g_innenK > 0) { r_glow(v3(.75f, .95f, -.3f), .12f, 4 * g_innenK, 1); r_glow(v3(.598f, .88f, 0), .07f, 5 * g_innenK, 1); }
    om_pop();
    if (g_feuer) { om_push(); OM = FEUERM; feuer_glows(T); om_pop(); }
    if (WS.gegen > 0 || WS.ahead > 0) verkehr(T, WS.gegen, WS.ahead, 1);
    (void)spiegel;
}

/* Schilder an den Orten der Geschichte: Rückblende (HAFENBAR, HOTEL), Halt am Geländer (WASCHSALON, MOTEL) */
static void schild(float x, float y, float z, float w, float h, const char *s, int r, int hint)
{
    r_quad(v3(x + w, y, z), v3(x, y, z), v3(x, y + h, z), v3(x + w, y + h, z), MAT(hint, 1) | F_ZWEI);
    text3d(v3(x + w - .1f, y + .1f, z - .05f), v3(x + .1f, y + .1f, z - .05f), v3(x + w - .1f, y + h - .1f, z - .05f), s, MAT(r, 15), 0);
}
static void schilder(float T)
{
    om_push(); OM = m_ident();
    if (erAt(T)) {
        float x = -1500;
        schild(x - 6, ROAD_Y + 3.2f, 13.3f, 5.5f, 1.4f, "HAFENBAR", R_ROT, R_GRAU);
        schild(x + 3, ROAD_Y + 3.4f, 13.3f, 4, 1.0f, "HOTEL", R_CYAN, R_GRAU);
        r_quad(v3(x + 9, ROAD_Y + 3.3f, 13.3f), v3(x + 4, ROAD_Y + 3.3f, 13.3f), v3(x + 4, ROAD_Y + 3.5f, 13.3f), v3(x + 9, ROAD_Y + 3.5f, 13.3f), MAT(R_MAG, 14) | F_EMIS | F_ZWEI);
    }
    if (T >= 205.5f && T < 224.56f) {
        schild(parkX - 4, ROAD_Y + 3.3f, 13.3f, 6.5f, 1.0f, "WASCHSALON", R_WEISS, R_CYAN);
        schild(parkX + 6, ROAD_Y + 4.6f, 13.3f, 3.6f, 1.0f, "MOTEL", R_ROT, R_GRAU);
        r_quad(v3(parkX + 3.5f, ROAD_Y + .6f, 13.2f), v3(parkX - 5, ROAD_Y + .6f, 13.2f), v3(parkX - 5, ROAD_Y + 2.8f, 13.2f), v3(parkX + 3.5f, ROAD_Y + 2.8f, 13.2f), MAT(R_MAG, 12) | F_EMIS | F_ZWEI);
    }
    om_pop();
}

static void blitz_zeichnen(int nr, float u)
{
    /* zackiger Blitz am Himmel */
    float x = 40 + hashf(nr * 3) * 240, y = VY0;
    int i, s = 0;
    for (i = 0; i < 26 && y < VY0 + VH * .55f; i++) {
        float nx = x + (hashf(nr * 31 + i) - .5f) * 14, ny = y + 2 + hashf(nr * 17 + i) * 4;
        int k, n = 6;
        for (k = 0; k <= n; k++) {
            int px = (int)lerpf(x, nx, k / (float)n), py = (int)lerpf(y, ny, k / (float)n);
            if (px > 0 && px < W - 1 && py >= VY0 && py < VY1) {
                unsigned char *p = fb + py * W + px;
                *p = PIX(R_WEISS, 15); p[1] = addp(p[1], (int)(6 * u)); p[-1] = addp(p[-1], (int)(6 * u));
            }
        }
        x = nx; y = ny; s++;
    }
}

void demo_init(void)
{
    int i, x, y;
    DIST[0] = 0;
    for (i = 1; i < FPS * 330; i++) DIST[i] = DIST[i - 1] + kurve_eval(SPEEDK, sizeof SPEEDK / sizeof SPEEDK[0], i / (float)FPS) / FPS;
    parkX = distAt(203);
    welt_init();
    for (y = 0; y < VH; y++) for (x = 0; x < W; x++) {
        float dx = (x - 160) / 160.0f, dy = (y - VH / 2) / (VH * .5f) * .6f, d = sqrtf(dx * dx + dy * dy);
        vig[y * W + x] = (unsigned char)clampf((d - .62f) * 5.5f, 0, 3);
    }
}

void demo_render(float t)
{
    float T = t - IV;
    const char *mode = modusAt(T);
    int er = erAt(T), chorus = chorusAt(T), F = (int)floorf(T * 30), st, i, grade;
    float ps = mvPsy(T), laut = T > 0 ? mvLaut(T) : 0, kick = T > 0 ? mvKick(T) : 0;
    float flash = 0, white, fade, tagMix = 0, stA = 0, du, dk, drop, rr, energie, handk, dr, zr;
    Shot S;
    const Schnitt *c, *nx = NULL;
    float s, d;
    int ci = 0, fahrt = !strcmp(mode, "fahrt");

    /* --- Stottern: Bild halten --- */
    st = T > 0 ? stotterAt(T, &stA) : -1;
    if (st >= 0) {
        int key = st * 1000 + (int)((T - stA) * 10);
        if (key == haltKey && !demo_statisch) { memcpy(fb, halt, sizeof fb); goto texte; }
    }

    /* --- Auto platzieren --- */
    WS.T = T; WS.dist = distAt(T); WS.speed = fahrt ? kurve_eval(SPEEDK, 15, T) : 0;
    if (T < 0 || fahrt) {
        float y = fahrt ? sinf(T * 9.1f) * .006f + sinf(T * 13.7f) * .004f : 0;
        CARM = m_mul(m_trans(T < 0 ? 0 : WS.dist, ROAD_Y + y, LANE), m_rotZ(fahrt ? sinf(T * 1.7f) * .004f : 0));
    } else if (!strcmp(mode, "park")) CARM = m_trans(parkX, ROAD_Y, -3.1f);
    else CARM = m_mul(m_trans(er ? -1500 : distAt(269) + 40, ROAD_Y, -3.6f), m_rotY(er ? PI / 2 : 2.64f));

    /* --- Tageszeit, Wetter --- */
    grade = er == 1 ? 1 : er == 2 ? 2 : T >= 270.16f ? 3 : 0;
    WS.grade = grade;
    {
        int k = 0; float u, wa, wb;
        for (i = 0; i < 22; i++) if (WXK[i][0] <= T) k = i;
        u = WXK[k][3];
        if (k + 1 < 22 && WXK[k + 1][1] == WXK[k][1] && WXK[k + 1][2] == WXK[k][2]) u = lerpf(WXK[k][3], WXK[k + 1][3], smoothf((T - WXK[k][0]) / (WXK[k + 1][0] - WXK[k][0])));
        wa = WXK[k][1]; wb = WXK[k][2];
        if (er) { wa = wb = 0; u = 1; }
        if (T >= 270.16f) { wa = 1; wb = 0; u = smoothf((T - 270) / 14); }
        if (T < 0) { wa = 0; wb = 1; u = 0; }
        WS.regen = lerpf(WREGEN[(int)wa], WREGEN[(int)wb], u);
        WS.wolken = lerpf(WWOLK[(int)wa], WWOLK[(int)wb], u);
    }
    WS.blitz = 0;
    if (!er) for (i = 0; i < N_BLITZE; i++) {
        float a = T - BLITZE[i];
        if (a >= 0 && a < 1.2f) { float f = expf(-a * 5) * (a < .08f || (a > .16f && a < .24f) ? 1 : .55f); if (f > WS.blitz) { WS.blitz = f; WS.blitzNr = i; } }
    }
    flash = WS.blitz;
    tagMix = T >= 270.16f ? lerpf(.0f, 1, smoothf((T - 270) / 26)) : 0;
    WS.sonne = grade == 3 ? .6f + .4f * tagMix : 0;
    WS.sonnedir = grade == 3 ? vnorm(v3(-.72f, .05f + .05f * tagMix, -.68f)) : vnorm(v3(-.25f, .06f, -1));
    WS.lampen = grade == 3 ? lerpf(.6f, .1f, tagMix) : grade == 1 ? .5f : 1;
    WS.gegen = fahrt ? 1 : 0;
    WS.ahead = (T > 64.5f && T < 69) ? 1 : 0;

    /* --- Figuren stellen (vor der Kamera: sie braucht den Kopf) --- */
    stelle(T);
    g_feuer = er == 2;
    if (g_feuer) FEUERM = m_mul(CARM, m_trans(3.4f, 0, .4f)), FEUERM.t.y = ROAD_Y;

    /* --- Kamera --- */
    if (T < 0) {
        float V = T + IV;
        for (i = 0; i < N_VSCUTS; i++) if (VSCUTS[i].t <= V) ci = i;
        c = &VSCUTS[ci]; s = V - c->t; d = (ci + 1 < N_VSCUTS ? VSCUTS[ci + 1].t : IV) - c->t;
        S = shot(c->k, s, d, c);
        {
            int aussen = c->k == K_vAnkunft || c->k == K_vSchritte || c->k == K_vGriff || c->k == K_vKnall || c->k == K_vFront || c->k == K_vAufbruch;
            S.p = vadd(S.p, wob(V, aussen ? (c->k == K_vAufbruch ? .06f : .025f) : .004f, 1));
            cam_set(S.p, S.l, S.fov, 0, 0, 0);
            WS.innen = !aussen;
            g_innenK = !aussen ? (V < 9.2f ? .75f : 1.15f) : .2f;
        }
        fade = 1 - rampf(V, 0, 1.2f);
        g_licht = V < 9.2f ? 0 : rampf(V, 9.25f, 9.6f);
        white = 0;
    } else {
        for (i = 0; i < N_CUTS; i++) if (CUTS[i].t <= T) ci = i;
        c = &CUTS[ci]; nx = ci + 1 < N_CUTS ? &CUTS[ci + 1] : NULL;
        s = T - c->t; d = (nx ? nx->t : 314.2f) - c->t;
        S = shot(c->k, s, d, c);
        /* Stotter-Schnitte an den dichtesten Stellen */
        if (fahrt && !er && !abschnittRuhig(T) && st >= 0 && ((int)floorf((T - stA) / (BEAT / 4)) & 1)) {
            int k = c->k;
            if (k != K_rotTele && k != K_rotLichter && k != K_seitSpiegel && k != K_schalNah && k != K_schalSchulter && k != K_scheibenInnen && k != K_scheibenAussen && k != K_scheibenNah) {
                int alt = S.g ? (k == K_frontNah ? K_front : K_frontNah) : (k == K_topDown ? K_tiefVorn : K_topDown);
                Schnitt leer; memset(&leer, 0, sizeof leer); leer.t = c->t;
                S = shot(alt, s, 1, &leer);
            }
        }
        drop = er ? -1 : kamDrop(T); du = drop >= 0 ? T - drop : 9; dk = (drop > 198.4f && drop < 198.6f) ? 1.6f : 1;
        energie = (.5f + 1.2f * laut * laut) * (chorus ? 1.5f : 1) * (er ? .6f : 1);
        {
            int k = c->k;
            handk = S.g ? .008f : (k == K_tief || k == K_tiefVorn || k == K_seite || k == K_seiteNah || k == K_radVorn || k == K_orbit || k == K_kran) ? .045f :
                (k == K_vorbei || k == K_laterne || k == K_topDown) ? .015f : .028f;
        }
        S.p = vadd(S.p, wob(T, handk * energie, 1));
        dr = (S.g ? .0022f : .004f) * energie; zr = (chorus || laut > .62f) ? dr * .8f : 0;
        rr = S.r + (OPTv(c, O_ROLL, 0) != 0 ? OPTv(c, O_ROLL, 0) * expf(-s * 3.5f) * cosf(s * 8) : 0);
        if (du < 1.5f) rr += (fmodf(drop * 7, 2) < 1 ? 1 : -1) * (S.g ? .22f : .45f) * dk * expf(-du * 3.2f) * cosf(du * 7);
        {
            float kwb = fahrt ? kamWobble(T) : 0, rxa = sinf(T * 1.9f + 1) * dr + sinf(T * 9.3f) * zr * .5f + sinf(T * 15.1f + 2) * zr * .25f;
            float rya = sinf(T * 1.4f + 3) * dr + sinf(T * 8.1f + 1) * zr * .5f;
            float fov = S.fov;
            if (kwb > .05f) { rr += sinf(T * 10.5f) * kwb * (S.g ? .012f : .03f); rxa += sinf(T * 13.7f + 1) * kwb * (S.g ? .003f : .008f); }
            if (fahrt && chorus) rxa -= kick * (S.g ? .006f : .012f);
            /* Reißschwenk */
            if (nx && (nx->hat >> O_WHIP & 1) && T > nx->t - .16f) { float u = (T - (nx->t - .16f)) / .16f; rya += ((ci + 1) % 2 ? 1 : -1) * u * u * .6f; }
            if ((c->hat >> O_WHIP & 1) && s < .16f) { float u = 1 - s / .16f; rya -= (ci % 2 ? 1 : -1) * u * u * .6f; }
            fov *= (fahrt && chorus ? 1 - kick * .05f : 1) * (OPTv(c, O_CRASH, 0) != 0 ? 1 + OPTv(c, O_CRASH, 0) * expf(-s * 9) : 1) * (du < 1.5f ? 1 + .28f * dk * expf(-du * 10) : 1);
            cam_set(S.p, S.l, fov, rr, rxa, rya);
        }
        if (drop >= 0 && du < .4f) flash = fmaxf(flash, .45f * dk * (1 - du / .4f));
        white = fmaxf(0, 1 - fabsf(T - 143.46f) / .35f) + fmaxf(0, 1 - fabsf(T - 164.52f) / .35f);
        fade = fmaxf(rampf(T, 306, 309.5f), er ? fmaxf(1 - rampf(T, erA(er), erA(er) + .5f), rampf(T, erB(er) - .35f, erB(er))) * .85f : 0);
        g_licht = T >= 270.16f ? 1 - rampf(T, 273.6f, 275.2f) : er ? 0 : 1;
        {
            int k = c->k;
            WS.innen = (k == K_pov || k == K_tropfen || k == K_rotTele || k == K_rotLichter || k == K_schalNah || k == K_schalSchulter || k == K_hand || k == K_innen || k == K_innenSpiegel ||
                        k == K_scheibenInnen || k == K_scheibenNah || k == K_profil || S.g) && strcmp(mode, "haube") && strcmp(mode, "park");
        }
        g_innenK = WS.innen ? 1 : .3f;
    }
    g_bremse = (T > 196 && T < 201.5f) || (T > 268 && T < 270.2f);

    /* --- Licht --- */
    licht_reset();
    if (grade == 3) { L_amb = lerpf(.45f, .75f, tagMix); L_mond = .45f; L_monddir = vnorm(vmul(WS.sonnedir, -1)); L_monddir = vnorm(v3(WS.sonnedir.x, .6f, WS.sonnedir.z)); L_nebel = .0035f; L_nebelLvl = 9; }
    else if (grade == 1) { L_amb = .5f; L_mond = .45f; L_monddir = vnorm(v3(-.25f, .5f, -1)); L_nebel = .003f; L_nebelLvl = 10; }
    else { L_amb = .38f + WS.blitz * .45f; L_mond = .4f; L_monddir = vnorm(v3(.3f, 1, -.4f)); L_nebel = .0045f; L_nebelLvl = 1; }
    L_kontrast = 1;
    L_tint = !strcmp(mode, "park") && c->k == K_gelNah;
    {
        int nah = (T < 0 ? 1 : (S.g || c->k == K_beifahrer || c->k == K_haubeIhr || c->k == K_haubeIhm || c->k == K_hand || c->k == K_feuerNah));
        L_fill = (nah ? 1.1f : .35f) * (grade == 0 ? 1 : .5f);
        L_fillpos = vadd(CAM_p, v3(0, 1.2f, 0));
    }
    welt_lichter_sammeln();
    if (g_licht > .1f) { sp_lichter = 1; SP_p = carP(2.4f, .7f, 0); SP_d = vnorm(m_dir(&CARM, v3(1, -.06f, 0))); SP_k = .9f * g_licht; }
    if (g_innenK > 0) licht_add(carP(.5f, 1.0f, -.1f), 1.4f, .25f * g_innenK);
    if (g_feuer) licht_add(vadd(FEUERM.t, v3(0, 1.3f, 0)), 12, 1.1f + .2f * sinf(T * 17));
    if (er == 1) licht_add(carP(1, 2.5f, 0), 3, .2f);

    /* --- Zeichnen --- */
    cam_full_view();
    memset(fb, 0, sizeof fb);
    szene(T, 0);

    /* Seitenspiegel / Rückspiegel: zweite Ansicht hinein */
    if ((T >= 0 && c->k == K_seitSpiegel) || (T < 0 && c->k == K_vSpiegel)) {
        V3 q[4]; float sx, sy, sz, x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
        int ok = 1, sp = c->k == K_seitSpiegel;
        V3 save_p = CAM_p, save_f = CAM_f, save_r = CAM_r, save_u = CAM_u; float sfx = CAM_fx, sfy = CAM_fy;
        if (sp) { q[0] = carP(.895f, .96f, -.92f); q[1] = carP(.895f, .96f, -1.08f); q[2] = carP(.895f, 1.08f, -1.08f); q[3] = carP(.895f, 1.08f, -.92f); }
        else { q[0] = carP(.48f, 1.33f, .12f); q[1] = carP(.48f, 1.33f, -.12f); q[2] = carP(.48f, 1.39f, -.12f); q[3] = carP(.48f, 1.39f, .12f); }
        for (i = 0; i < 4; i++) { if (!proj(q[i], &sx, &sy, &sz)) ok = 0; x0 = fminf(x0, sx); x1 = fmaxf(x1, sx); y0 = fminf(y0, sy); y1 = fmaxf(y1, sy); }
        if (ok && x1 - x0 > 8) {
            int ix0 = (int)x0 + 1, ix1 = (int)x1 - 1, iy0 = (int)y0 + 1, iy1 = (int)y1 - 1, x, y;
            if (sp) cam_set(carP(.9f, 1.02f, -1.0f), carP(-30, .4f, -4), 30, 0, 0, 0);
            else cam_set(carP(.48f, 1.36f, 0), vadd(headS, v3(0, .03f, 0)), 26, 0, 0, 0);
            CAM_fx = CAM_fx * (ix1 - ix0) / 320.0f * 1.6f; CAM_fy = CAM_fx / 1.2f;
            CAM_cx = (ix0 + ix1) / 2.0f; CAM_cy = (iy0 + iy1) / 2.0f;
            cam_mirror_view(ix0, iy0, ix1, iy1);
            {   /* Himmel nur im Ausschnitt: einfach überschreiben */
                for (y = VY0c; y < VY1c; y++) for (x = VX0c; x < VX1c; x++) fb[y * W + x] = PIX(R_HIMMEL, 2);
                for (y = VY0c; y < VY1c; y++) memset(zbuf + (y - VY0) * W + VX0c, 0, (VX1c - VX0c) * sizeof(int));
                welt_zeichnen();
                if (!sp) { om_push(); OM = FIG_S; figur(&PS); om_pop(); }
                if (sp && WS.gegen > 0) verkehr(T, WS.gegen, 0, 0);
                welt_glows();
                if (sp && WS.gegen > 0) verkehr(T, WS.gegen, 0, 1);
            }
            for (y = VY0c; y < VY1c; y++) for (x = 0; x < (VX1c - VX0c) / 2; x++) {   /* spiegeln */
                unsigned char *p = fb + y * W, tt = p[VX0c + x]; p[VX0c + x] = p[VX1c - 1 - x]; p[VX1c - 1 - x] = tt;
            }
            cam_full_view();
            CAM_p = save_p; CAM_f = save_f; CAM_r = save_r; CAM_u = save_u; CAM_fx = sfx; CAM_fy = sfy; CAM_cx = 160; CAM_cy = VY0 + VH / 2;
        }
    }

    if (WS.blitz > .5f && T - BLITZE[WS.blitzNr] < .25f && grade == 0) blitz_zeichnen(WS.blitzNr, WS.blitz);
    welt_regen();

    /* --- Nachbearbeitung --- */
    {
        float chip = mvEreignis(CHIP, N_CHIP, T, .03f, .05f), px = chip > 0 ? lerpf(1, 9 + 5 * kurve8(E_CHIP, T), chip) : 0, sk;
        for (i = 0; i < N_DROPS; i++) if (T >= DROPS[i] && T < DROPS[i] + .4f) px = fmaxf(px, lerpf(22, 2, (T - DROPS[i]) / .4f));
        if (px / 5 >= 2) pixeln((int)(px / 5));
        if (st >= 0) glitch(F, .5f + .5f * hashf(F));
        else if (ps > .05f && kick > .85f && hashf(F * 71) < .35f) glitch(F, .6f * ps);
        sk = fmaxf(ps, chip);
        if (sk > .3f) { int y, x, a = sk > .7f ? 2 : 1; for (y = VY0 + 1; y < VY1; y += 2) for (x = 0; x < W; x++) fb[y * W + x] = subp(fb[y * W + x], a); }
        {   /* Vignette, Körnung */
            int x, y, gr = grade == 1;
            for (y = 0; y < VH; y++) {
                unsigned char *p = fb + (y + VY0) * W, *v = vig + y * W;
                for (x = 0; x < W; x++) {
                    int a = v[x];
                    if (gr && hashf(F * 7919 + y * W + x) < .2f) a -= 1;
                    if (a) p[x] = a > 0 ? subp(p[x], a) : addp(p[x], -a);
                }
            }
        }
    }
    if (st >= 0) { haltKey = st * 1000 + (int)((T - stA) * 10); memcpy(halt, fb, sizeof fb); }

texte:
    memset(fb, 0, VY0 * W);
    memset(fb + VY1 * W, 0, (H - VY1) * W);
    if (!demo_ohne_text) {
        untertitel(T);
        karte(T, 26, 34.2f, "BEVOR ICH NICHTS MEHR F\232HLE", "PRODMUSICKI", NULL);
        karte(T, 308.5f, 326.0f, "BEVOR ICH NICHTS MEHR F\232HLE", "MUSIK & GESANG \372 PRODMUSICKI", "DOS-Fassung f\201r die Dave Box");
    }
    /* Palette */
    {
        int er2 = erAt(T), gr2 = er2 == 1 ? 1 : er2 == 2 ? 2 : T >= 270.16f ? 3 : 0;
        float fl = flash, wh = 0, fd = 0;
        if (T < 0) fd = 1 - rampf(T + IV, 0, 1.2f);
        else {
            wh = fmaxf(0, 1 - fabsf(T - 143.46f) / .35f) + fmaxf(0, 1 - fabsf(T - 164.52f) / .35f);
            fd = fmaxf(rampf(T, 306, 309.5f), er2 ? fmaxf(1 - rampf(T, erA(er2), erA(er2) + .5f), rampf(T, erB(er2) - .35f, erB(er2))) * .85f : 0);
        }
        if (T > 308.5f) fd = 0;  /* Abspann auf Schwarz */
        if (T > 309.5f) { memset(fb + VY0 * W, 0, VH * W); untertitel(T);
            karte(T, 308.5f, 326.0f, "BEVOR ICH NICHTS MEHR F\232HLE", "MUSIK & GESANG \372 PRODMUSICKI", "DOS-Fassung f\201r die Dave Box"); }
        palette(T, gr2, mvPsy(T), fminf(fl, 1), fminf(wh, 1), clampf(fd, 0, 1), tagMix);
        (void)white; (void)fade;
    }
}
