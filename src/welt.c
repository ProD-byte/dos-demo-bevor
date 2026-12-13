/* Bevor ich nichts mehr fühle – die Welt: Küstenstraße bei Nacht, Stadt, Hafen, Brücke, Meer, Himmel, Regen, Verkehr. */
#include <string.h>
#include "welt.h"
#include "gen_font.h"

Welt WS;
const unsigned char *FONT16 = font16;

/* Rampen-Kurzformen */
#define M(r, l) MAT(r, l)

const char *zone_von(int n)
{
    if (n >= 29 && n <= 40) return "bruecke";
    if ((n >= 14 && n <= 21) || (n >= 74 && n <= 79)) return "hafen";
    if ((n >= 62 && n <= 70) || (n >= 81 && n <= 90)) return "neon";
    return "stadt";
}
static int zone(int n)
{
    const char *z = zone_von(n);
    return z[0] == 'b' ? 1 : z[0] == 'h' ? 2 : z[0] == 'n' ? 3 : 0;
}
float kurve_eval(const float (*k)[2], int n, float t)
{
    int i;
    if (t <= k[0][0]) return k[0][1];
    for (i = 1; i < n; i++) if (t < k[i][0]) return lerpf(k[i - 1][1], k[i][1], (t - k[i - 1][0]) / (k[i][0] - k[i - 1][0]));
    return k[n - 1][1];
}

/* ---------- Schrift auf einer Fläche (affin) ---------- */
void text3d(V3 a, V3 b, V3 c, const char *s, int col, int glow)
{
    V3 wa = m_apply(&OM, a), wb = m_apply(&OM, b), wc = m_apply(&OM, c);
    float ax, ay, az, bx, by, bz, cx, cy, cz, det, ux, uy, vx, vy;
    int n = (int)strlen(s), x0, x1, y0, y1, x, y, iz;
    float iza, izu, izv;
    if (!n) return;
    if (!proj(wa, &ax, &ay, &az) || !proj(wb, &bx, &by, &bz) || !proj(wc, &cx, &cy, &cz)) return;
    ux = bx - ax; uy = by - ay; vx = cx - ax; vy = cy - ay;
    det = ux * vy - uy * vx;
    if (fabsf(det) < 4) return;
    {   /* Rückseite? */
        V3 nrm = vcross(vsub(wb, wa), vsub(wc, wa));
        if (vdot(nrm, vsub(wa, CAM_p)) > 0) return;
    }
    x0 = (int)fminf(fminf(ax, bx), fminf(cx, bx + vx)); x1 = (int)fmaxf(fmaxf(ax, bx), fmaxf(cx, bx + vx)) + 1;
    y0 = (int)fminf(fminf(ay, by), fminf(cy, by + vy)); y1 = (int)fmaxf(fmaxf(ay, by), fmaxf(cy, by + vy)) + 1;
    if (x0 < VX0c) x0 = VX0c;
    if (x1 > VX1c) x1 = VX1c;
    if (y0 < VY0c) y0 = VY0c;
    if (y1 > VY1c) y1 = VY1c;
    if ((x1 - x0) * (y1 - y0) > 60000) return;
    { float ia = 131072.0f * 256.0f / az, ib = 131072.0f * 256.0f / bz, ic = 131072.0f * 256.0f / cz; iza = ia * 1.003f; izu = ib - ia; izv = ic - ia; }
    iz = 0;
    for (y = y0; y < y1; y++) for (x = x0; x < x1; x++) {
        float px = x + .5f - ax, py = y + .5f - ay;
        float u = (px * vy - py * vx) / det, v = (ux * py - uy * px) / det;
        int ch, gx, gy;
        if (u < 0 || u >= 1 || v < 0 || v >= 1) continue;
        if ((float)zbuf[(y - VY0) * W + x] > iza + u * izu + v * izv) continue;
        gx = (int)(u * n * 8); ch = (unsigned char)s[gx >> 3]; gx &= 7;
        gy = 15 - (int)(v * 16);
        if (gy < 0) gy = 0;
        if (font16[ch * 16 + gy] & (0x80 >> gx)) fb[y * W + x] = (unsigned char)MAT2PIX(col);
        else if (glow) fb[y * W + x] = addp(fb[y * W + x], glow);
    }
}

/* ---------- Himmel und Meer ---------- */
static unsigned char wolkenT[64 * 64];
void welt_init(void)
{
    int i, j;
    for (j = 0; j < 64; j++) for (i = 0; i < 64; i++) {
        float x = i / 64.0f * 6.2831853f, y = j / 64.0f * 6.2831853f, v;
        v = .5f + .25f * sinf(x * 2 + sinf(y * 3) * 1.5f) + .15f * sinf(y * 5 + x * 3 + 1) + .1f * sinf(x * 7 - y * 4);
        v += (hashf(i * 64 + j) - .5f) * .12f;
        wolkenT[j * 64 + i] = (unsigned char)clampf(v * 255, 0, 255);
    }
}

void welt_hintergrund(void)
{
    int x, y;
    float tagH = WS.grade == 3 ? 1 : WS.grade == 1 ? 1 : 0;
    for (y = VY0; y < VY1; y += 2) {
        unsigned char *p = fb + y * W;
        for (x = 0; x < W; x += 2) {
            float sx = (x + 1 - CAM_cx) / CAM_fx, sy = -(y + 1 - CAM_cy) / CAM_fy;
            V3 d = vadd(CAM_f, vadd(vmul(CAM_r, sx), vmul(CAM_u, sy)));
            float il = 1.0f / vlen(d), e = d.y * il, lvl;
            int c;
            if (e > -0.004f || CAM_p.y < 0) {
                /* Himmel */
                float az = atan2f(d.z, d.x), w;
                lvl = tagH ? 11 - e * 9 : 4.2f - e * 4;
                if (e < 0.08f) lvl += tagH ? 2 : 1.6f * (1 - e / 0.08f);
                w = wolkenT[((int)(az * 20.4f + WS.T * .3f) & 63) + (((int)((e + .02f) * 90.0f / (e + .3f)) & 63) << 6)] / 255.0f;
                if (WS.wolken > 0) lvl += (w - .45f) * 5 * WS.wolken * (tagH ? .6f : 1);
                lvl += WS.blitz * (6 + 6 * w);
                if (WS.sonne > 0) {
                    V3 sd = WS.sonnedir;
                    float cs = vdot(d, sd) * il;
                    if (cs > .9f) lvl += WS.sonne * (cs - .9f) * 60;
                    if (cs > .997f) { c = PIX(R_WEISS, 15); p[x] = p[x + 1] = p[x + W] = p[x + W + 1] = c; continue; }
                }
                c = PIX(R_HIMMEL, (int)clampf(lvl, 0, 15));
                if (lvl > 15.5f) c = PIX(R_WEISS, (int)clampf(lvl - 6, 8, 15));
            } else {
                /* Meer: Ebene y = 0 */
                float t = -CAM_p.y / d.y, wx = CAM_p.x + d.x * t, wz = CAM_p.z + d.z * t, fx, fz, wv;
                if (t > 2500) { c = PIX(R_MEER, tagH ? 9 : 2); }
                else {
                    fx = wx * .9f + sinf(wz * .5f + WS.T * 1.1f) * .9f; fz = wz * .9f + sinf(wx * .45f + WS.T * .8f) * .9f;
                    wv = fabsf(sinf(fx)) * fabsf(sinf(fz));
                    lvl = (tagH ? 7 : 2.4f) + (1 - wv) * (tagH ? 3 : 2.2f) - t * .0012f;
                    lvl += WS.blitz * 5;
                    if (WS.sonne > 0) { float g = fabsf(wz / (wx - CAM_p.x + 1e-3f)); (void)g; }
                    c = PIX(R_MEER, (int)clampf(lvl, 1, 15));
                    if ((WS.T > 25.5f && WS.T < 36) || (WS.T > 296 && WS.T < 305)) {
                        float gx = wx * .125f, gz = wz * .125f, ex = gx - floorf(gx), ez = gz - floorf(gz), bw = .04f + t * .0004f;
                        if (t < 160 && (ex < bw || ez < bw)) c = PIX(ex < bw ? R_MAG : R_LILA, (int)clampf(13 - t * .02f, 6, 13));
                    }
                }
            }
            p[x] = p[x + 1] = p[x + W] = p[x + W + 1] = (unsigned char)c;
        }
    }
}

/* ---------- Bausteine der Welt ---------- */
#define LAMP_H 7.5f
static void laterne(float lx, float s)
{
    float zm = s * 5.4f, zl = s * 2.4f;
    r_boxo(lx, ROAD_Y + 3.9f, zm, .18f, 7.8f, .18f, M(R_GRAU, 4));
    r_boxo(lx, ROAD_Y + 7.75f, (zm + zl) / 2, .12f, .12f, fabsf(zm - zl) + .2f, M(R_GRAU, 4));
    r_boxo(lx, ROAD_Y + 7.6f, zl, .5f, .14f, .32f, M(R_GRAU, 5));
    r_box(lx, ROAD_Y + 7.5f, zl, .42f, .04f, .26f, M(R_GELB, 15) | F_EMIS);
}
static void fensterreihe(float x0, float x1, float y0, float y1, float zf, int seed, int dir, int dicht)
{
    /* erleuchtete Fenster auf einer Fassade bei z = zf (dir: -1 zeigt zur Straße) */
    float x, y;
    int i = 0;
    for (y = y0 + 1.2f; y < y1 - 1.0f; y += 3.0f) for (x = x0 + 1.0f; x < x1 - .8f; x += 2.0f, i++) {
        float h = hashf(seed * 977 + i);
        int col;
        if (h > dicht / 100.0f) continue;
        h = hashf(seed * 131 + i * 7);
        col = h < .6f ? M(R_GELB, 9 + (int)(h * 8)) : h < .85f ? M(R_CYAN, 9) : M(R_MAG, 10);
        r_quad(v3(x, y, zf + dir * .02f), v3(x + 1.1f, y, zf + dir * .02f), v3(x + 1.1f, y + 1.4f, zf + dir * .02f), v3(x, y + 1.4f, zf + dir * .02f), col | F_EMIS | F_ZWEI);
    }
}

static const char *NEON_W[] = {"BAR", "HOTEL", "KINO", "24h", "PIZZA", "TANZ", "MOTEL", "CLUB", "DISCO", "CAFE"};
static const int NEON_R[] = {R_MAG, R_CYAN, R_GELB, R_GRUEN, R_ROT, R_LILA};

/* sichtbar? (grob: Quader vor der Kamera und im Blickfeld) */
static int sichtbar(float x0, float y0, float z0, float x1, float y1, float z1)
{
    int i, vorn = 0, l = 0, r = 0, o = 0, u = 0;
    for (i = 0; i < 8; i++) {
        V3 p = v3(i & 1 ? x1 : x0, i & 2 ? y1 : y0, i & 4 ? z1 : z0), d = vsub(p, CAM_p);
        float z = vdot(d, CAM_f), x = vdot(d, CAM_r) * CAM_fx, y = vdot(d, CAM_u) * CAM_fy;
        if (z > 0.05f) vorn = 1;
        if (z <= 0.05f) { z = 0.05f; }
        if (x < -160 * z) l++;
        if (x > 160 * z) r++;
        if (y > 60 * z) o++;
        if (y < -60 * z) u++;
    }
    if (!vorn) return 0;
    if (l == 8 || r == 8 || o == 8 || u == 8) return 0;
    return 1;
}

static float abstand_x(float x0, float x1)
{
    float c = CAM_p.x;
    return c < x0 ? x0 - c : c > x1 ? c - x1 : 0;
}

/* Ein Abschnitt (50 m) */
static void abschnitt(int n)
{
    float x0 = n * SEG, x1 = x0 + SEG, ax, fern = abstand_x(x0, x1) + fabsf(CAM_p.z) * .3f;
    int z = zone(n), krz = (n % 4 == 2) && z != 1 && n != 10 && n != 45, i, nah = fern < 140;
    om_push();
    OM = m_mul(OM, m_trans(x0, 0, 0));
    /* Straße */
    if (sichtbar(x0, ROAD_Y - .5f, -5, x1, ROAD_Y, 5)) {
        r_quad(v3(0, ROAD_Y, -4.8f), v3(SEG, ROAD_Y, -4.8f), v3(SEG, ROAD_Y, 4.8f), v3(0, ROAD_Y, 4.8f), M(R_GRAU, 3) | F_ZWEI);
        if (nah) {
            for (i = 0; i < 5; i++) { float a = i * 10 + 1; r_quad(v3(a, ROAD_Y + .01f, -.08f), v3(a + 4, ROAD_Y + .01f, -.08f), v3(a + 4, ROAD_Y + .01f, .08f), v3(a, ROAD_Y + .01f, .08f), M(R_WEISS, 8) | F_ZWEI); }
            r_quad(v3(0, ROAD_Y + .01f, 4.45f), v3(SEG, ROAD_Y + .01f, 4.45f), v3(SEG, ROAD_Y + .01f, 4.6f), v3(0, ROAD_Y + .01f, 4.6f), M(R_WEISS, 6) | F_ZWEI);
            r_quad(v3(0, ROAD_Y + .01f, -4.6f), v3(SEG, ROAD_Y + .01f, -4.6f), v3(SEG, ROAD_Y + .01f, -4.45f), v3(0, ROAD_Y + .01f, -4.45f), M(R_WEISS, 6) | F_ZWEI);
        }
    }
    if (z == 1) {
        /* Brücke: Betonbrüstungen beidseits, Pfeiler, Pylone */
        r_boxo(SEG / 2, ROAD_Y + .5f, -5.4f, SEG, 1.0f, .5f, M(R_GRAU, 6));
        r_boxo(SEG / 2, ROAD_Y + .5f, 5.4f, SEG, 1.0f, .5f, M(R_GRAU, 6));
        r_box(SEG / 2, ROAD_Y - .8f, 0, SEG, 1.4f, 11.5f, M(R_GRAU, 4));
        if (sichtbar(x0, 0, -6, x1, ROAD_Y, 6)) for (i = 0; i < 2; i++) {
            float px = 12.5f + i * 25;
            r_box(px, ROAD_Y / 2 - 3, -4.2f, 1.6f, ROAD_Y + 6, 1.6f, M(R_GRAU, 4));
            r_box(px, ROAD_Y / 2 - 3, 4.2f, 1.6f, ROAD_Y + 6, 1.6f, M(R_GRAU, 4));
        }
        if (n == 31 || n == 37) {
            float pz;
            for (pz = -8.3f; pz < 9; pz += 16.6f) {
                r_boxo(25, ROAD_Y + 13, pz, 1.3f, 40, 1.5f, M(R_GRAU, 7));
                for (i = 0; i < 8; i++) {
                    int sx;
                    for (sx = -1; sx <= 1; sx += 2) r_line(v3(25 + sx * .4f, ROAD_Y + 18 + i * 1.8f, pz), v3(25 + sx * (9 + i * 5.6f), ROAD_Y + 1.15f, pz * .83f), M(R_WEISS, 9));
                }
            }
            r_boxo(25, ROAD_Y + 23, 0, 1.1f, 1.2f, 16.6f, M(R_GRAU, 6));
        }
    } else {
        /* Promenade, Geländer, Kaimauer */
        if (sichtbar(x0, 0, -7.2f, x1, ROAD_Y + 1.2f, -4.8f)) {
            r_boxo(SEG / 2, ROAD_Y + .075f, -5.75f, SEG, .15f, 1.9f, M(R_STEIN, 4));
            r_quad(v3(0, ROAD_Y + .15f, -6.75f), v3(SEG, ROAD_Y + .15f, -6.75f), v3(SEG, -.2f, -6.75f), v3(0, -.2f, -6.75f), M(R_GRAU, 3) | F_ZWEI);
            r_boxo(SEG / 2, ROAD_Y + 1.1f, -6.6f, SEG, .06f, .06f, M(R_WEISS, 8) | F_GLANZ);
            r_boxo(SEG / 2, ROAD_Y + .65f, -6.6f, SEG, .04f, .04f, M(R_WEISS, 6));
            if (nah) for (i = 0; i < 10; i++) r_boxo(i * 5 + 2.5f, ROAD_Y + .62f, -6.6f, .06f, .95f, .06f, M(R_WEISS, 7));
        }
        if (z == 2) {
            /* Hafen: Pier mit Containern und Kran draußen */
            r_box(SEG / 2, ROAD_Y - 1.3f, -30, SEG, .6f, 44, M(R_GRAU, 3));
            if (sichtbar(x0, 0, -55, x1, 40, -8)) {
                for (i = 0; i < 10; i++) {
                    float cx = 2 + hashf(n * 31 + i) * (SEG - 8), cz = -14 - hashf(n * 17 + i) * 26;
                    int h = 1 + (int)(hashf(n * 7 + i) * 3), k, rr = (int)(hashf(n * 3 + i) * 4);
                    static const int CR[] = {R_ROT, R_CYAN, R_GELB, R_ZIEGEL};
                    for (k = 0; k < h; k++) r_box(cx, ROAD_Y - 1 + 1.3f + k * 2.6f, cz, 6.1f, 2.6f, 2.44f, M(CR[rr], 5));
                }
                if (n % 2 == 0) {
                    r_boxo(20, ROAD_Y + 12, -20, 1.2f, 26, 1.2f, M(R_ROT, 6));
                    r_boxo(20, ROAD_Y + 12, -30, 1.2f, 26, 1.2f, M(R_ROT, 6));
                    r_boxo(20, ROAD_Y + 25, -22, 2, 2, 40, M(R_ROT, 7));
                }
            }
        }
    }
    /* Laternen (Promenade), Brücke zusätzlich gegenüber */
    if (sichtbar(x0, ROAD_Y, -6, x1, ROAD_Y + 8, 6)) {
        laterne(6, -1); laterne(31, -1);
        if (z == 1) { laterne(18.5f, 1); laterne(43.5f, 1); }
    }
    if (z != 1) {
        /* Stadtseite: Gehweg, Bäume, Häuser */
        if (sichtbar(x0, ROAD_Y - 1, 4.8f, x1, ROAD_Y + .2f, 13.5f))
            r_quad(v3(0, ROAD_Y + .15f, 4.95f), v3(0, ROAD_Y + .15f, 40), v3(SEG, ROAD_Y + .15f, 40), v3(SEG, ROAD_Y + .15f, 4.95f), M(R_STEIN, 3) | F_ZWEI);
        r_boxo(SEG / 2, ROAD_Y + .07f, 4.95f, SEG, .15f, .3f, M(R_GRAU, 7));
        if (krz) {
            ax = SEG / 2;
            r_quad(v3(ax - 6, ROAD_Y + .16f, 4.95f), v3(ax - 6, ROAD_Y + .16f, 40), v3(ax + 6, ROAD_Y + .16f, 40), v3(ax + 6, ROAD_Y + .16f, 4.95f), M(R_GRAU, 3) | F_ZWEI);
            /* Ampeln */
            r_boxo(ax - 7, ROAD_Y + 2.6f, 5.6f, .16f, 5.2f, .16f, M(R_GRAU, 4));
            r_box(ax - 7, ROAD_Y + 5.1f, 5.6f, .36f, 1.05f, .3f, M(R_GRAU, 2));
            r_boxo(ax + 7, ROAD_Y + 2.6f, -5.2f, .16f, 5.2f, .16f, M(R_GRAU, 4));
            r_box(ax + 7, ROAD_Y + 5.1f, -5.2f, .36f, 1.05f, .3f, M(R_GRAU, 2));
        }
        if (fern < 330) for (i = 0; i < 6; i++) {
            /* zwei Häuserreihen */
            float bx = i * 8.5f, bw = 7.5f + hashf(n * 50 + i) * 1.5f, bh = 8 + hashf(n * 13 + i) * (z == 2 ? 6 : 18), bz = 13.5f, bd = 12;
            int r = hashf(n * 5 + i) < .5f ? R_STEIN : hashf(n * 9 + i) < .5f ? R_ZIEGEL : R_GRAU, lv = 3 + (int)(hashf(n * 11 + i) * 3);
            if (krz && bx + bw > SEG / 2 - 6 && bx < SEG / 2 + 6) continue;
            if (n == 10 || n == 45) { if (i == 2) { /* Tankstelle */
                    r_box(25, ROAD_Y + 5.3f, 12.5f, 20, .7f, 11, M(R_GRAU, 2));
                    r_boxo(25, ROAD_Y + 5.4f, 7, 20.1f, .32f, .1f, M(R_ROT, 13) | F_EMIS);
                    r_box(25, ROAD_Y + 4.93f, 12.5f, 19.4f, .04f, 10.4f, M(R_WEISS, 14) | F_EMIS);
                    r_boxo(19, ROAD_Y + 2.5f, 9.5f, .4f, 5, .4f, M(R_GRAU, 7)); r_boxo(31, ROAD_Y + 2.5f, 9.5f, .4f, 5, .4f, M(R_GRAU, 7));
                } if (i >= 1 && i <= 3) continue; }
            if (sichtbar(x0 + bx, ROAD_Y, bz, x0 + bx + bw, ROAD_Y + bh, bz + bd)) {
                r_boxo(bx + bw / 2, ROAD_Y + bh / 2, bz + bd / 2, bw, bh, bd, M(r, lv));
                if (fern < 220) fensterreihe(bx, bx + bw, ROAD_Y + 3.2f, ROAD_Y + bh, bz, n * 10 + i, -1, z == 3 ? 55 : 42);
                /* Erdgeschoss: Laden oder dunkel */
                if (hashf(n * 77 + i) < .55f) {
                    int lr = hashf(n * 3 + i * 5) < .6f ? R_GELB : R_WEISS;
                    r_quad(v3(bx + .6f, ROAD_Y + .5f, bz - .02f), v3(bx + bw - .6f, ROAD_Y + .5f, bz - .02f), v3(bx + bw - .6f, ROAD_Y + 2.8f, bz - .02f), v3(bx + .6f, ROAD_Y + 2.8f, bz - .02f), M(lr, 11) | F_EMIS | F_ZWEI);
                }
                if (hashf(n * 101 + i) < (z == 3 ? .85f : .5f) && fern < 160) {
                    /* Leuchtreklame */
                    int nr = NEON_R[(int)(hashf(n * 7 + i * 3) * 6)];
                    const char *w = NEON_W[(int)(hashf(n * 19 + i) * 10)];
                    float ly = ROAD_Y + 3.4f, lw = strlen(w) * .55f;
                    r_quad(v3(bx + 1, ly, bz - .1f), v3(bx + 1 + lw, ly, bz - .1f), v3(bx + 1 + lw, ly + .9f, bz - .1f), v3(bx + 1, ly + .9f, bz - .1f), M(R_GRAU, 1) | F_ZWEI);
                    text3d(v3(bx + 1 + lw, ly + .1f, bz - .15f), v3(bx + 1, ly + .1f, bz - .15f), v3(bx + 1 + lw, ly + .8f, bz - .15f), w, M(nr, 15), 0);
                }
            }
            /* hintere Reihe, höher */
            {
                float hh = 14 + hashf(n * 23 + i) * 30, hz = 30;
                if (sichtbar(x0 + bx, ROAD_Y, hz, x0 + bx + bw, ROAD_Y + hh, hz + 10)) {
                    r_boxo(bx + bw / 2, ROAD_Y + hh / 2, hz + 5, bw, hh, 10, M(R_GRAU, 3));
                    if (fern < 260) fensterreihe(bx, bx + bw, ROAD_Y + 5, ROAD_Y + hh, hz, n * 10 + i + 5000, -1, 30);
                }
            }
        }
        /* Bäume am Gehweg */
        if (fern < 160) for (i = 0; i < 3; i++) {
            float tx = 8 + i * 16 + hashf(n * 3 + i) * 4;
            if (krz && fabsf(tx - SEG / 2) < 8) continue;
            if (!sichtbar(x0 + tx - 2, ROAD_Y, 5, x0 + tx + 2, ROAD_Y + 6, 9)) continue;
            r_boxo(tx, ROAD_Y + 1.3f, 7, .25f, 2.6f, .25f, M(R_BART, 3));
            r_ell(v3(tx, ROAD_Y + 3.6f, 7), 1.6f, 1.5f, 1.6f, 6, 4, M(R_GRUEN, 4), 0, 1, 0, 1);
        }
    }
    om_pop();
}

void welt_zeichnen(void)
{
    int n0 = (int)floorf((CAM_p.x - 120) / SEG), n1 = (int)floorf((CAM_p.x + 420) / SEG), n;
    if (CAM_p.y > 30) { n0 = (int)floorf((CAM_p.x - 250) / SEG); n1 = (int)floorf((CAM_p.x + 600) / SEG); }
    om_push(); OM = m_ident();
    for (n = n0; n <= n1; n++) {
        float x0 = n * SEG;
        if (!sichtbar(x0, -1, -60, x0 + SEG, 60, 60)) continue;
        abschnitt(n);
    }
    om_pop();
}

/* Laternen in die Lichtliste (nahe der Kamera) */
void welt_lichter_sammeln(void)
{
    int k0 = (int)floorf((CAM_p.x - 40) / 25), k1 = (int)floorf((CAM_p.x + 60) / 25), k;
    for (k = k0; k <= k1; k++) {
        float lx = k * 25 + 6;
        int n = (int)floorf(lx / SEG);
        licht_add(v3(lx, ROAD_Y + 7.3f, -2.4f), 16, .55f * WS.lampen);
        if (zone(n) == 1) licht_add(v3(lx + 12.5f, ROAD_Y + 7.3f, 2.4f), 16, .55f);
    }
}

/* Lichthöfe der Laternen, Ampeln, Fenster-Schimmer, Spiegelungen auf dem Meer */
void welt_glows(void)
{
    int k0 = (int)floorf((CAM_p.x - 60) / 25), k1 = (int)floorf((CAM_p.x + 400) / 25), k;
    if (CAM_p.y > 30) { k0 = (int)floorf((CAM_p.x - 200) / 25); k1 = (int)floorf((CAM_p.x + 600) / 25); }
    om_push(); OM = m_ident();
    for (k = k0; k <= k1; k++) {
        float lx = k * 25 + 6;
        int n = (int)floorf(lx / SEG);
        if (r_glow(v3(lx, ROAD_Y + 7.45f, -2.4f), 1.2f, 7 * WS.lampen, 1)) r_flare(v3(lx, ROAD_Y + 7.45f, -2.4f), 26, 3 * WS.lampen);
        r_glow(v3(lx, ROAD_Y + 4, -2.4f), 3.6f, 1.6f * WS.lampen, 1); /* Dunstkegel */
        /* Spiegelung im Meer */
        if (WS.grade != 3) {
            int j;
            for (j = 0; j < 4; j++) r_glow(v3(lx + 1.5f, -0.6f - j * 1.1f, -14 - j * 4), .9f, 2.2f - j * .4f, 1);
        }
        if (zone(n) == 1) r_glow(v3(lx + 12.5f, ROAD_Y + 7.45f, 2.4f), 1.2f, 7, 1);
        if ((n % 4 == 2) && zone(n) != 1 && n != 10 && n != 45 && lx - n * SEG < 10) {
            float ax = n * SEG + SEG / 2;
            if (r_glow(v3(ax - 7.25f, ROAD_Y + 5.4f, 5.6f), .5f, 9, 1)) r_flare(v3(ax - 7.25f, ROAD_Y + 5.4f, 5.6f), 12, 2);
            r_glow(v3(ax + 7.25f, ROAD_Y + 5.4f, -5.2f), .5f, 9, 1);
        }
        if ((n == 31 || n == 37) && lx - n * SEG < 10) { r_glow(v3(n * SEG + 25, ROAD_Y + 33.6f, -8.3f), 1.5f, 8, 1); r_glow(v3(n * SEG + 25, ROAD_Y + 33.6f, 8.3f), 1.5f, 8, 1); }
    }
    om_pop();
}

/* Regen: schräge Striche über dem Bild, dichter bei Gewitter */
void welt_regen(void)
{
    int i, n = (int)(WS.regen * (WS.innen ? 110 : 260));
    float t = WS.T;
    for (i = 0; i < n; i++) {
        float h1 = hashf(i * 3 + 1), h2 = hashf(i * 3 + 2), h3 = hashf(i * 7 + 5);
        float sp = 1.6f + h3 * 1.2f, y = fmodf(h2 * VH + t * VH * sp * 1.1f, VH + 20) - 10, x = fmodf(h1 * 360 + t * 30 * sp + (WS.speed * t * .5f), 360) - 20;
        int len = 3 + (int)(h3 * 6), k, a = h3 > .7f ? 3 : 2;
        for (k = 0; k < len; k++) {
            int xx = (int)(x - k * .35f), yy = (int)(y - k) + VY0;
            if (xx >= 0 && xx < W && yy >= VY0 && yy < VY1) fb[yy * W + xx] = addp(fb[yy * W + xx], a);
        }
    }
    if (WS.innen && WS.regen > .05f) {
        /* Tropfen auf der Scheibe */
        int m = (int)(WS.regen * 70);
        for (i = 0; i < m; i++) {
            float life = fmodf(t * .35f + hashf(i * 5), 1.0f), x = hashf(i * 11) * W, y = VY0 + hashf(i * 13) * VH + life * life * 20 * hashf(i * 17);
            int r = 1 + (int)(hashf(i * 19) * 2.5f), xx, yy;
            for (yy = -r; yy <= r; yy++) for (xx = -r; xx <= r; xx++) {
                int px = (int)x + xx, py = (int)y + yy;
                if (xx * xx + yy * yy > r * r || px < 0 || px >= W || py < VY0 || py >= VY1) continue;
                fb[py * W + px] = addp(fb[py * W + px], (yy < 0 && xx < 0) ? 4 : 1);
            }
        }
    }
}
