/* Bevor ich nichts mehr fühle – Auto, Sänger, Frau, Feuertonne. */
#include <string.h>
#include "figuren.h"
#include "welt.h"

#define M(r, l) MAT(r, l)
#define LACK (M(R_AUTO, 8) | F_GLANZ)

static void stab(V3 a, V3 b, float r, int mat) { r_cyl(a, b, r, 5, mat); }

/* ---------------- Auto ---------------- */
static void rad(float x, float z)
{
    float s = z > 0 ? 1 : -1;
    r_cyl(v3(x, .32f, z - s * .11f), v3(x, .32f, z + s * .11f), .32f, 8, M(R_GRAU, 1));
    om_push();
    r_cyl(v3(x, .32f, z + s * .115f), v3(x, .32f, z + s * .12f), .19f, 6, M(R_WEISS, 7) | F_GLANZ);
    om_pop();
}

void auto_zeichnen(float licht, float tuer, int innen, float radio_t, int bremse)
{
    int s;
    /* Unterbau: Seitenteile statt Vollkasten, damit man hineinsehen kann */
    r_box(1.75f, .62f, 0, 1.1f, .62f, 1.72f, LACK);                 /* Vorbau (Motorhaube) */
    r_box(-1.95f, .63f, 0, .7f, .62f, 1.72f, LACK);                 /* Heck */
    r_box(-.1f, .33f, 0, 3.0f, .06f, 1.72f, LACK);                  /* Boden (Fußraum tief, wie im Original y ≈ .32) */
    r_box(-.1f, .33f, 0, 2.9f, .07f, 1.6f, M(R_GRAU, 1));             /* Bodenteppich */
    /* Seite links (Fahrerseite): Stück vor der Tür, Stück hinter der Tür, dazwischen die Tür */
    r_quad(v3(1.2f, .92f, -.86f), v3(1.2f, .3f, -.86f), v3(1.08f, .3f, -.86f), v3(1.08f, .92f, -.86f), LACK | F_ZWEI);
    r_quad(v3(-.33f, .92f, -.86f), v3(-.33f, .3f, -.86f), v3(-1.6f, .3f, -.86f), v3(-1.6f, .92f, -.86f), LACK | F_ZWEI);
    r_boxo(.65f, .62f, -.87f, 3.2f, .03f, .02f, M(R_WEISS, 7));
    r_boxo(-1.48f, .62f, -.87f, 2.3f, .03f, .02f, M(R_WEISS, 7));
    /* Fahrertür: Drehpunkt vorn (x 1.08), schwenkt nach außen (−z) wie im Original */
    om_push();
    OM = m_mul(OM, m_mul(m_trans(1.08f, 0, -.86f), m_rotY(-tuer)));
    r_quad(v3(0, .92f, 0), v3(0, .3f, 0), v3(-1.41f, .3f, 0), v3(-1.41f, .92f, 0), LACK | F_ZWEI);          /* Außenblech */
    r_box(-.7f, .62f, .03f, 1.36f, .56f, .03f, M(R_GRAU, 3));                                                /* Verkleidung innen */
    r_box(-.7f, .9f, .06f, 1.3f, .05f, .08f, M(R_GRAU, 2));                                                  /* Brüstung */
    r_boxo(-.7f, .62f, -.01f, 1.41f, .03f, .02f, M(R_WEISS, 7));                                             /* Zierleiste */
    r_box(-1.2f, .82f, -.02f, .1f, .025f, .02f, M(R_WEISS, 9) | F_GLANZ);                                    /* Griff */
    stab(v3(0, .93f, 0), v3(-.63f, 1.44f, .08f), .03f, LACK);                                                /* Fensterrahmen */
    stab(v3(-.63f, 1.44f, .08f), v3(-1.38f, 1.44f, .08f), .03f, LACK);
    stab(v3(-1.38f, 1.44f, .08f), v3(-1.41f, .93f, 0), .03f, LACK);
    om_pop();
    r_quad(v3(1.2f, .92f, .86f), v3(1.2f, .3f, .86f), v3(-1.6f, .3f, .86f), v3(-1.6f, .92f, .86f), LACK | F_ZWEI);
    /* Zierleiste und Chromstoßstangen */
    r_boxo(0, .62f, .87f, 4.5f, .03f, .02f, M(R_WEISS, 7));
    r_box(2.33f, .42f, 0, .12f, .16f, 1.76f, M(R_WEISS, 6) | F_GLANZ);
    r_box(-2.33f, .42f, 0, .12f, .16f, 1.76f, M(R_WEISS, 6) | F_GLANZ);
    /* Kühlergrill, Scheinwerfer, Rücklichter */
    r_quad(v3(2.31f, .56f, -.38f), v3(2.31f, .56f, .38f), v3(2.31f, .8f, .38f), v3(2.31f, .8f, -.38f), M(R_GRAU, 2) | F_ZWEI);
    for (s = -1; s <= 1; s += 2) {
        float z0 = s * .45f, z1 = s * .78f;
        r_quad(v3(2.315f, .6f, z0), v3(2.315f, .6f, z1), v3(2.315f, .78f, z1), v3(2.315f, .78f, z0), (licht > .3f ? M(R_WEISS, 15) | F_EMIS : M(R_WEISS, 6)) | F_ZWEI);
        r_quad(v3(-2.315f, .62f, z0), v3(-2.315f, .62f, z1), v3(-2.315f, .8f, z1), v3(-2.315f, .8f, z0), (licht > .3f ? M(R_ROT, bremse ? 15 : 12) | F_EMIS : M(R_ROT, 5)) | F_ZWEI);
        r_quad(v3(2.315f, .5f, s * .66f), v3(2.315f, .5f, s * .8f), v3(2.315f, .56f, s * .8f), v3(2.315f, .56f, s * .66f), M(R_GELB, 9) | F_EMIS | F_ZWEI);
        rad(1.42f, s * .8f); rad(-1.45f, s * .8f);
    }
    /* Kennzeichen */
    r_quad(v3(2.34f, .44f, -.26f), v3(2.34f, .44f, .26f), v3(2.34f, .56f, .26f), v3(2.34f, .56f, -.26f), M(R_WEISS, 11) | F_ZWEI);
    text3d(v3(2.345f, .455f, .24f), v3(2.345f, .455f, -.24f), v3(2.345f, .55f, .24f), "HB-MV 92", M(R_GRAU, 1), 0);
    r_quad(v3(-2.34f, .7f, .26f), v3(-2.34f, .7f, -.26f), v3(-2.34f, .82f, -.26f), v3(-2.34f, .82f, .26f), M(R_WEISS, 11) | F_ZWEI);
    text3d(v3(-2.345f, .715f, -.24f), v3(-2.345f, .715f, .24f), v3(-2.345f, .81f, -.24f), "HB-MV 92", M(R_GRAU, 1), 0);
    /* Kabine: Dach, Säulen */
    r_box(-.28f, 1.45f, 0, 1.66f, .05f, 1.5f, LACK);
    for (s = -1; s <= 1; s += 2) {
        stab(v3(.55f, 1.44f, s * .74f), v3(1.2f, .93f, s * .82f), .04f, LACK);
        stab(v3(-.25f, 1.44f, s * .76f), v3(-.25f, .93f, s * .84f), .035f, LACK);
        stab(v3(-1.1f, 1.44f, s * .74f), v3(-1.62f, .93f, s * .8f), .06f, LACK);
        stab(v3(.55f, 1.45f, s * .74f), v3(-1.1f, 1.45f, s * .74f), .03f, M(R_WEISS, 7));
    }
    stab(v3(.55f, 1.45f, -.74f), v3(.55f, 1.45f, .74f), .03f, LACK);
    stab(v3(1.2f, .93f, -.82f), v3(1.2f, .93f, .82f), .025f, LACK);
    /* Außenspiegel */
    r_box(.94f, 1.02f, -1.0f, .08f, .14f, .2f, LACK);
    r_quad(v3(.895f, .96f, -.92f), v3(.895f, .96f, -1.08f), v3(.895f, 1.08f, -1.08f), v3(.895f, 1.08f, -.92f), M(R_GRAU, 6) | F_GLANZ | F_ZWEI);
    r_box(1.0f, 1.03f, .97f, .1f, .12f, .16f, LACK);
    /* Innenraum */
    r_box(.845f, .86f, 0, .45f, .26f, 1.64f, M(R_GRAU, 2));        /* Armaturenbrett */
    r_box(.6f, .85f, 0, .08f, .14f, .26f, M(R_GRAU, 4));           /* Radio */
    if (innen) {
        const char *rt = radio_t < 0 ? "" : radio_t < 1 ? "23:47" : radio_t < 2 ? "TAPE" : "> PLAY A";
        r_quad(v3(.555f, .85f, .1f), v3(.555f, .85f, -.1f), v3(.555f, .91f, -.1f), v3(.555f, .91f, .1f), M(R_CYAN, 2) | F_ZWEI);
        if (rt[0]) text3d(v3(.553f, .855f, -.09f), v3(.553f, .855f, .09f), v3(.553f, .905f, -.09f), rt, M(R_CYAN, 14), 0);
        r_quad(v3(.555f, .80f, .1f), v3(.555f, .80f, -.1f), v3(.555f, .83f, -.1f), v3(.555f, .83f, .1f), M(R_GRAU, 1) | F_ZWEI);
    }
    for (s = -1; s <= 1; s += 2) {
        float zs = s < 0 ? -.36f : .42f;
        r_box(-.32f, .55f, zs, .55f, .14f, .5f, M(R_GRAU, 3));       /* Sitzfläche */
        r_box(-.62f, .95f, zs, .14f, .7f, .5f, M(R_GRAU, 3));        /* Lehne */
        r_box(-.64f, 1.38f, zs, .1f, .18f, .26f, M(R_GRAU, 3));      /* Kopfstütze */
    }
    r_box(-1.05f, .65f, 0, .5f, .5f, 1.5f, M(R_GRAU, 3));            /* Rückbank */
    /* Lenkrad */
    {
        V3 c = LENK_C, ax = vnorm(v3(-.8f, .6f, 0)), u = v3(0, 0, 1), v = vcross(ax, u), pp, p0;
        int i;
        p0 = vadd(c, vmul(u, .19f));
        for (i = 1; i <= 10; i++) {
            float a = i * 6.2831853f / 10;
            pp = vadd(c, vadd(vmul(u, cosf(a) * .19f), vmul(v, sinf(a) * .19f)));
            stab(p0, pp, .018f, M(R_GRAU, 2));
            p0 = pp;
        }
        stab(c, v3(.6f, .8f, -.36f), .03f, M(R_GRAU, 2));
        stab(vsub(c, vmul(u, .18f)), vadd(c, vmul(u, .18f)), .012f, M(R_GRAU, 2));
    }
    /* Innenspiegel und Wunderbaum */
    r_box(.5f, 1.36f, 0, .04f, .06f, .24f, M(R_GRAU, 2));
    r_line(v3(.5f, 1.33f, .1f), v3(.5f, 1.2f, .12f), M(R_WEISS, 8));
    r_tri(v3(.5f, 1.2f, .09f), v3(.5f, 1.2f, .15f), v3(.5f, 1.1f, .12f), M(R_GRUEN, 9) | F_ZWEI | F_EMIS);
    (void)tuer;
}

void auto_glows(float licht, int bremse)
{
    int s;
    if (licht < .05f) return;
    for (s = -1; s <= 1; s += 2) {
        V3 h = v3(2.36f, .69f, s * .6f), r = v3(-2.36f, .71f, s * .6f);
        if (r_glow(h, .55f, 10 * licht, 1)) r_flare(h, 40, 5 * licht);
        r_glow(r, .35f, (bremse ? 9 : 6) * licht, 1);
    }
}

void fremdauto(int farbe, int gegen)
{
    static const int F[] = {R_GRAU, R_AUTO, R_ROT, R_CYAN, R_STEIN, R_GRUEN};
    int m = M(F[farbe % 6], 4 + farbe % 3) | F_GLANZ, s;
    r_box(0, .6f, 0, 4.4f, .6f, 1.7f, m);
    r_box(-.25f, 1.15f, 0, 2.0f, .5f, 1.5f, M(R_GRAU, 2) | F_GLANZ);
    for (s = -1; s <= 1; s += 2) {
        r_cyl(v3(1.35f, .3f, s * .7f), v3(1.35f, .3f, s * .86f), .3f, 6, M(R_GRAU, 1));
        r_cyl(v3(-1.35f, .3f, s * .7f), v3(-1.35f, .3f, s * .86f), .3f, 6, M(R_GRAU, 1));
        r_quad(v3(2.21f, .6f, s * .45f), v3(2.21f, .6f, s * .75f), v3(2.21f, .75f, s * .75f), v3(2.21f, .75f, s * .45f), M(R_WEISS, 15) | F_EMIS | F_ZWEI);
        r_quad(v3(-2.21f, .62f, s * .45f), v3(-2.21f, .62f, s * .75f), v3(-2.21f, .76f, s * .75f), v3(-2.21f, .76f, s * .45f), M(R_ROT, 13) | F_EMIS | F_ZWEI);
    }
    (void)gegen;
}
void fremdauto_glows(int gegen)
{
    int s;
    for (s = -1; s <= 1; s += 2) {
        if (gegen) { V3 h = v3(2.26f, .68f, s * .6f); if (r_glow(h, .6f, 10, 1)) r_flare(h, 36, 5); }
        else r_glow(v3(-2.26f, .69f, s * .6f), .45f, 8, 1);
    }
}

/* ---------------- Figuren ---------------- */
static V3 ik(V3 s, V3 t, float l1, float l2, V3 pole)
{
    V3 d = vsub(t, s), n, p;
    float L = vlen(d), a, h;
    if (L > l1 + l2 - .001f) { L = l1 + l2 - .001f; }
    if (L < .02f) L = .02f;
    n = vnorm(d);
    a = (l1 * l1 - l2 * l2 + L * L) / (2 * L);
    h = sqrtf(fmaxf(l1 * l1 - a * a, 0));
    p = vsub(pole, vmul(n, vdot(pole, n)));
    p = vnorm(p);
    return vadd(vadd(s, vmul(n, a)), vmul(p, h));
}

void pose_sitzen(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->handL = v3(.17f, .47f, .5f); p->handR = v3(-.17f, .47f, .5f);
    p->fussL = v3(.1f, -.06f, .8f); p->fussR = v3(-.12f, -.06f, .8f);
    p->augen = 1;
}
void pose_stehen(Pose *p)
{
    memset(p, 0, sizeof *p);
    p->handL = v3(.24f, -.15f, .02f); p->handR = v3(-.24f, -.15f, .02f);
    p->fussL = v3(.12f, -.92f, 0); p->fussR = v3(-.12f, -.92f, 0);
    p->augen = 1;
}

void figur(const Pose *P)
{
    int haut = M(R_HAUT, 10), stoff = P->frau ? M(R_STEIN, 13) : M(R_HOOD, 9), hose = P->frau ? M(R_BART, 2) : M(R_AUTO, 4);
    int haar = P->frau ? M(R_BART, 6) : M(R_BART, 3), g = P->geist ? F_GEIST : 0, s;
    M34 T;
    V3 schulter[2], huefte[2];
    if (P->geist) {   /* Erscheinung: blass, halb durchsichtig */
        int k = P->geist;   /* 1..15: Helligkeit */
        haut = M(R_WEISS, k * 11 / 15) | F_EMIS; stoff = M(R_STEIN, k * 12 / 15) | F_EMIS; hose = M(R_HAUT, k * 8 / 15) | F_EMIS; haar = M(R_BART, k * 7 / 15) | F_EMIS;   /* blass, weiß-rosa wie im aktuellen Video */
    }
    haut |= g | F_GLANZ; stoff |= g; hose |= g; haar |= g;
    /* Beine (im Beckenraum) */
    huefte[0] = v3(.1f, 0, 0); huefte[1] = v3(-.1f, 0, 0);
    for (s = 0; s < 2; s++) {
        V3 f = s ? P->fussR : P->fussL, k = ik(huefte[s], f, .45f, .45f, v3(0, .2f, 1));
        r_cyl(huefte[s], k, .085f, 5, hose); r_cyl(k, f, .07f, 5, hose);
        r_box(f.x, f.y - .03f, f.z + .06f, .1f, .07f, .24f, M(R_GRAU, 1) | g);
    }
    /* Oberkörper */
    om_push();
    T = m_mul(m_rotY(P->twist), m_mul(m_rotX(P->lean), m_rotZ(P->side)));
    om_mul(T);
    r_box(0, .02f, 0, .36f, .2f, .24f, hose);
    if (P->frau) { r_box(0, .3f, 0, .32f, .38f, .2f, stoff); r_box(0, .46f, 0, .36f, .12f, .21f, stoff); }
    else {
        r_box(0, .28f, 0, .44f, .42f, .27f, stoff);
        r_box(0, .48f, 0, .46f, .12f, .28f, stoff);
        /* Kapuze als dicker Kragen */
        r_box(0, .57f, -.08f, .3f, .1f, .1f, stoff);
        r_box(.11f, .57f, .01f, .08f, .1f, .2f, stoff); r_box(-.11f, .57f, .01f, .08f, .1f, .2f, stoff);
        r_box(0, .56f, .1f, .22f, .08f, .06f, stoff);
        stab(v3(.05f, .5f, .14f), v3(.06f, .3f, .145f), .008f, M(R_WEISS, 9));
        stab(v3(-.05f, .5f, .14f), v3(-.06f, .3f, .145f), .008f, M(R_WEISS, 9));
    }
    schulter[0] = v3(.21f, .48f, 0); schulter[1] = v3(-.21f, .48f, 0);
    /* Kopf */
    om_push();
    OM = m_mul(OM, m_trans(0, .6f, 0));
    om_mul(m_mul(m_rotY(P->ny), m_mul(m_rotX(P->hx), m_rotZ(P->hz))));
    r_cyl(v3(0, -.04f, 0), v3(0, .06f, 0), .05f, 5, haut);
    {
        V3 c = v3(0, .16f, .01f);
        float rx = P->frau ? .11f : .12f, ry = P->frau ? .14f : .15f, rz = P->frau ? .12f : .13f;
        r_ell(c, rx, ry, rz, 8, 6, haut, 0, 1, 0, 1);
        /* Ohren, Nase */
        r_box(rx, .15f, 0, .03f, .06f, .04f, haut); r_box(-rx, .15f, 0, .03f, .06f, .04f, haut);
        r_box(0, .15f, rz + .015f, .035f, .055f, .04f, haut);
        /* Augen und Brauen */
        if (P->augen > .3f) {
            r_box(.045f, .19f, rz - .01f, .03f, .022f, .02f, M(R_WEISS, 12) | g);
            r_box(-.045f, .19f, rz - .01f, .03f, .022f, .02f, M(R_WEISS, 12) | g);
            r_box(.045f, .19f, rz + .002f, .014f, .018f, .006f, M(R_GRAU, 0) | g);
            r_box(-.045f, .19f, rz + .002f, .014f, .018f, .006f, M(R_GRAU, 0) | g);
        } else {
            r_box(.045f, .185f, rz, .03f, .006f, .01f, M(R_BART, 1) | g);
            r_box(-.045f, .185f, rz, .03f, .006f, .01f, M(R_BART, 1) | g);
        }
        r_box(.047f, .22f, rz - .01f, .045f, .012f, .02f, haar); r_box(-.047f, .22f, rz - .01f, .045f, .012f, .02f, haar);
        if (P->frau) {
            r_ell(v3(0, .17f, -.005f), .128f, .158f, .135f, 8, 5, haar, 0, .6f, .12f, .88f);
            r_ell(v3(0, .17f, 0), .122f, .155f, .13f, 8, 2, haar, 0, .22f, 0, 1);
            r_box(0, -.02f, -.07f, .27f, .34f, .1f, haar);
            r_box(0, .1f, rz - .005f, .046f, .016f + P->mund * .028f, .012f, M(R_ROT, 9) | g);
        } else {
            /* Haarkranz, Bart, Schnurrbart, Mund */
            r_ell(v3(0, .16f, .005f), .122f, .151f, .131f, 8, 2, M(R_HAUT, 8) | g, .5f, .62f, .3f, .7f);
            r_ell(v3(0, .155f, .012f), .126f, .155f, .137f, 8, 4, M(R_BART, 6) | g | F_GLANZ, .62f, 1, -.17f, .17f);
            r_box(0, .135f, rz + .01f, .08f, .018f, .02f, M(R_BART, 5) | g);
            r_box(0, .1f, rz + .016f, .052f, .016f + P->mund * .034f, .012f, M(R_ZIEGEL, 6) | g);              /* Lippen */
            if (P->mund > .08f) r_box(0, .1f, rz + .023f, .036f, P->mund * .03f, .008f, M(R_GRAU, 0) | g);   /* offener Mund */
        }
    }
    om_pop();
    /* Arme */
    for (s = 0; s < 2; s++) {
        V3 h = s ? P->handR : P->handL, e;
        V3 hl = h;
        /* Handziel liegt im Beckenraum: in den Oberkörperraum umrechnen (Inverse der Rotation T) */
        hl = v3(T.m[0] * h.x + T.m[3] * h.y + T.m[6] * h.z, T.m[1] * h.x + T.m[4] * h.y + T.m[7] * h.z, T.m[2] * h.x + T.m[5] * h.y + T.m[8] * h.z);
        e = ik(schulter[s], hl, .3f, .29f, v3(s ? -.6f : .6f, -1, -.3f));
        r_cyl(schulter[s], e, P->frau ? .05f : .07f, 5, stoff);
        r_cyl(e, hl, P->frau ? .045f : .06f, 5, stoff);
        r_box(hl.x, hl.y, hl.z, .07f, .1f, .08f, haut);
    }
    om_pop();
}

/* ---------------- Feuertonne (zweite Rückblende) ---------------- */
void feuer_zeichnen(float T)
{
    int i;
    r_cyl(v3(0, 0, 0), v3(0, .75f, 0), .3f, 8, M(R_GRAU, 3));
    for (i = 0; i < 9; i++) {
        float a = i * 2.4f, k = .75f + .35f * sinf(T * 11 + i * 1.7f) + .15f * sinf(T * 23 + i * 3.4f);
        float h = (.28f + (i % 3) * .1f) * k, x = cosf(a) * .1f, z = sinf(a) * .1f;
        int c = i % 3 == 0 ? M(R_GELB, 15) : i % 3 == 1 ? M(R_GELB, 12) : M(R_ROT, 13);
        r_tri(v3(x - .07f, .72f, z), v3(x + .07f, .72f, z), v3(x, .72f + h, z + .01f), c | F_EMIS | F_ZWEI);
        r_tri(v3(x, .72f, z - .07f), v3(x, .72f, z + .07f), v3(x + .01f, .72f + h, z), c | F_EMIS | F_ZWEI);
    }
}
void feuer_glows(float T)
{
    int i;
    r_glow(v3(0, 1.0f, 0), 1.2f, 7 + 2 * sinf(T * 17), 1);
    for (i = 0; i < 6; i++) {
        float u = fmodf(T * .8f + hashf(i) , 1.0f);
        r_glow(v3(sinf(i * 2.1f + T) * .2f, 1.0f + u * 2.2f, cosf(i * 1.3f) * .2f), .08f, 6 * (1 - u), 1);
    }
}
