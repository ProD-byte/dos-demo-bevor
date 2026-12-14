/* Bevor ich nichts mehr fühle – 3D-Engine: Matrizen, Kamera, Licht, Polygone mit Z-Puffer. */
#include <string.h>
#include "r3d.h"

M34 OM;
static M34 OMS[16];
static int oms_n;
Licht LI[MAX_LICHT];
int n_licht;
int L_tint;
float L_amb = .25f, L_mond = .2f, L_fill = 0, L_nebel = .004f, L_nebelLvl = 0, L_kontrast = 1;
V3 L_monddir = {0, 1, 0}, L_fillpos;
int sp_lichter;
V3 SP_p, SP_d;
float SP_k;
V3 CAM_p, CAM_r, CAM_u, CAM_f;
float CAM_fx, CAM_fy, CAM_cx, CAM_cy;
int zbuf[W * VH];
int VX0c = 0, VY0c = VY0, VX1c = W, VY1c = VY1;

/* ---------- Matrizen ---------- */
M34 m_ident(void) { M34 r = {{1, 0, 0, 0, 1, 0, 0, 0, 1}, {0, 0, 0}}; return r; }
M34 m_mul(M34 a, M34 b)
{
    M34 r; int i, j;
    for (i = 0; i < 3; i++) for (j = 0; j < 3; j++)
        r.m[i * 3 + j] = a.m[i * 3] * b.m[j] + a.m[i * 3 + 1] * b.m[3 + j] + a.m[i * 3 + 2] * b.m[6 + j];
    r.t = m_apply(&a, b.t);
    return r;
}
M34 m_rotY(float a) { float c = cosf(a), s = sinf(a); M34 r = {{c, 0, s, 0, 1, 0, -s, 0, c}, {0, 0, 0}}; return r; }
M34 m_rotX(float a) { float c = cosf(a), s = sinf(a); M34 r = {{1, 0, 0, 0, c, -s, 0, s, c}, {0, 0, 0}}; return r; }
M34 m_rotZ(float a) { float c = cosf(a), s = sinf(a); M34 r = {{c, -s, 0, s, c, 0, 0, 0, 1}, {0, 0, 0}}; return r; }
M34 m_trans(float x, float y, float z) { M34 r = m_ident(); r.t = v3(x, y, z); return r; }
V3 m_apply(const M34 *m, V3 p)
{
    return v3(m->m[0] * p.x + m->m[1] * p.y + m->m[2] * p.z + m->t.x,
              m->m[3] * p.x + m->m[4] * p.y + m->m[5] * p.z + m->t.y,
              m->m[6] * p.x + m->m[7] * p.y + m->m[8] * p.z + m->t.z);
}
V3 m_dir(const M34 *m, V3 p)
{
    return v3(m->m[0] * p.x + m->m[1] * p.y + m->m[2] * p.z, m->m[3] * p.x + m->m[4] * p.y + m->m[5] * p.z,
              m->m[6] * p.x + m->m[7] * p.y + m->m[8] * p.z);
}
void om_push(void) { if (oms_n < 16) OMS[oms_n++] = OM; }
void om_pop(void) { if (oms_n > 0) OM = OMS[--oms_n]; }
void om_mul(M34 b) { OM = m_mul(OM, b); }

/* ---------- Zufall ---------- */
float hashf(int n)
{
    unsigned int x = (unsigned int)n * 2654435761u;
    x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; x *= 3266489917u; x ^= x >> 16;
    return (x & 0xFFFFFF) / 16777216.0f;
}
float noise1(float x)
{
    int i = (int)floorf(x); float u = x - i;
    u = u * u * (3 - 2 * u);
    return lerpf(hashf(i), hashf(i + 1), u);
}

/* ---------- Licht ---------- */
void licht_reset(void) { n_licht = 0; sp_lichter = 0; }
void licht_add(V3 p, float r, float k)
{
    if (n_licht < MAX_LICHT && k > 0.01f) { LI[n_licht].p = p; LI[n_licht].r = r; LI[n_licht].k = k; n_licht++; }
}

/* ---------- Kamera ---------- */
void cam_set(V3 p, V3 l, float fov, float roll, float rx, float ry)
{
    V3 f = vnorm(vsub(l, p)), r, u, t;
    float c, s, tn;
    r = vcross(f, v3(0, 1, 0));
    if (vlen(r) < 1e-4f) r = v3(0, 0, 1);
    r = vnorm(r); u = vcross(r, f);
    if (rx != 0) { c = cosf(rx); s = sinf(rx); t = vadd(vmul(f, c), vmul(u, s)); u = vsub(vmul(u, c), vmul(f, s)); f = t; }
    if (ry != 0) { c = cosf(ry); s = sinf(ry); t = vsub(vmul(f, c), vmul(r, s)); r = vadd(vmul(r, c), vmul(f, s)); f = t; }
    if (roll != 0) { c = cosf(roll); s = sinf(roll); t = vadd(vmul(r, c), vmul(u, s)); u = vsub(vmul(u, c), vmul(r, s)); r = t; }
    CAM_p = p; CAM_f = f; CAM_r = r; CAM_u = u;
    tn = tanf(fov * 0.5f * 3.14159265f / 180.0f);
    CAM_fx = 90.0f / tn; CAM_fy = CAM_fx / 1.2f;
    CAM_cx = 160; CAM_cy = VY0 + VH / 2;
}
void cam_mirror_view(int x0, int y0, int x1, int y1)
{
    VX0c = x0 < 0 ? 0 : x0; VY0c = y0 < VY0 ? VY0 : y0; VX1c = x1 > W ? W : x1; VY1c = y1 > VY1 ? VY1 : y1;
}
void cam_full_view(void) { VX0c = 0; VY0c = VY0; VX1c = W; VY1c = VY1; }
int proj(V3 w, float *sx, float *sy, float *z)
{
    V3 d = vsub(w, CAM_p);
    float zz = vdot(d, CAM_f);
    if (zz < 0.03f) return 0;
    *sx = CAM_cx + vdot(d, CAM_r) * CAM_fx / zz;
    *sy = CAM_cy - vdot(d, CAM_u) * CAM_fy / zz;
    *z = zz;
    return 1;
}

void r_clear_z(void) { memset(zbuf, 0, sizeof zbuf); }

/* ---------- Schattierung ---------- */
static int shade(int mat, V3 c, V3 n)
{
    int r = mat & 15, lv = (mat >> 4) & 15, i;
    if (L_tint) { if (r == R_HAUT) lv = lv > 0 ? lv - 1 : 0; else if (r == R_HOOD) { r = R_GRAU; lv = lv > 1 ? lv - 1 : 0; } }   /* Waschsalon: Haut warm, Hoodie grau (wie im aktuellen Video) */
    float L, d, lvl;
    V3 dc = vsub(c, CAM_p);
    float dist = vlen(dc);
    if (mat & F_EMIS) lvl = lv;
    else {
        L = L_amb;
        d = vdot(n, L_monddir); if (d > 0) L += L_mond * d;
        if (L_fill > 0) {
            V3 tf = vsub(L_fillpos, c);
            float df = vlen(tf);
            if (df < 7) { d = vdot(n, tf) / (df + 1e-6f); if (d > 0) L += L_fill * d * (1 - df / 7) * ((mat & F_GLANZ) ? 1.3f : 1); }
        }
        for (i = 0; i < n_licht; i++) {
            V3 tl = vsub(LI[i].p, c);
            float q = vdot(tl, tl), rr = LI[i].r;
            if (q < rr * rr) {
                float dl = sqrtf(q), a = 1 - dl / rr;
                d = vdot(n, tl) / (dl + 1e-6f);
                L += LI[i].k * a * a * (d > 0 ? .3f + .7f * d : .3f + .3f * d);
            }
        }
        if (sp_lichter) {
            V3 ts = vsub(c, SP_p);
            float ds = vlen(ts), cs;
            if (ds > .5f && ds < 45) {
                cs = vdot(ts, SP_d) / ds;
                if (cs > .8f) { d = -vdot(n, ts) / ds; L += SP_k * (cs - .8f) * 5 * (1 - ds / 45) * (d > 0 ? .4f + .6f * d : .2f); }
            }
        }
        lvl = lv * L * L_kontrast;
    }
    if (L_nebel > 0) { float f = dist * L_nebel; if (f > 1) f = 1; lvl += (L_nebelLvl - lvl) * f; }
    i = (int)(lvl + .5f);
    if (i < 0) i = 0;
    if (i > 15) i = 15;
    return (r << 4) | i;
}
void r_shadelevel(int mat, float L, int *out) { (void)L; *out = mat; }

/* ---------- Rasterung eines konvexen Polygons in Bildkoordinaten ---------- */
typedef struct { float x, y, iz; } SV;
static void raster(const SV *v, int n, int col, int flags)
{
    float ymin = 1e9f, ymax = -1e9f, A, B, C, den;
    int i, y, y0, y1;
    unsigned char c = (unsigned char)col;
    for (i = 0; i < n; i++) { if (v[i].y < ymin) ymin = v[i].y; if (v[i].y > ymax) ymax = v[i].y; }
    y0 = (int)ceilf(ymin - .5f); y1 = (int)ceilf(ymax - .5f);
    if (y0 < VY0c) y0 = VY0c;
    if (y1 > VY1c) y1 = VY1c;
    if (y0 >= y1) return;
    /* Ebene 1/z = A*x + B*y + C aus drei Punkten */
    den = (v[1].x - v[0].x) * (v[2].y - v[0].y) - (v[2].x - v[0].x) * (v[1].y - v[0].y);
    if (fabsf(den) < 1e-6f) { A = 0; B = 0; C = v[0].iz; }
    else {
        A = ((v[1].iz - v[0].iz) * (v[2].y - v[0].y) - (v[2].iz - v[0].iz) * (v[1].y - v[0].y)) / den;
        B = ((v[2].iz - v[0].iz) * (v[1].x - v[0].x) - (v[1].iz - v[0].iz) * (v[2].x - v[0].x)) / den;
        C = v[0].iz - A * v[0].x - B * v[0].y;
    }
    for (y = y0; y < y1; y++) {
        float yc = y + .5f, xl = 1e9f, xr = -1e9f;
        int x0, x1, x, iz, diz, *zb;
        unsigned char *p;
        for (i = 0; i < n; i++) {
            const SV *a = &v[i], *b = &v[(i + 1) % n];
            if ((a->y <= yc && b->y > yc) || (b->y <= yc && a->y > yc)) {
                float xx = a->x + (yc - a->y) * (b->x - a->x) / (b->y - a->y);
                if (xx < xl) xl = xx;
                if (xx > xr) xr = xx;
            }
        }
        if (xl > xr) continue;
        x0 = (int)ceilf(xl - .5f); x1 = (int)ceilf(xr - .5f);
        if (x0 < VX0c) x0 = VX0c;
        if (x1 > VX1c) x1 = VX1c;
        if (x0 >= x1) continue;
        iz = (int)((A * (x0 + .5f) + B * yc + C) * 256.0f);
        diz = (int)(A * 256.0f);
        zb = zbuf + (y - VY0) * W;
        p = fb + y * W;
        if (flags & F_GEIST) {
            for (x = x0; x < x1; x++, iz += diz)
                if (((x + y) & 1) && iz > zb[x]) { zb[x] = iz; p[x] = c; }
        } else if (flags & F_NOZ) {
            for (x = x0; x < x1; x++) p[x] = c;
        } else {
            for (x = x0; x < x1; x++, iz += diz)
                if (iz > zb[x]) { zb[x] = iz; p[x] = c; }
        }
    }
}

#define ZS 131072.0f   /* 1/z-Skala */
#define NEAR 0.04f

/* Polygon im Modellraum zeichnen */
void r_poly(const V3 *pm, int n, int mat)
{
    V3 w[8], c[8], nrm, ctr = {0, 0, 0};
    SV s[12];
    float cz[12], cxv[12], cyv[12];
    int i, k = 0, col;
    if (n > 8) n = 8;
    for (i = 0; i < n; i++) { w[i] = m_apply(&OM, pm[i]); ctr = vadd(ctr, w[i]); }
    ctr = vmul(ctr, 1.0f / n);
    nrm = vcross(vsub(w[1], w[0]), vsub(w[2], w[0]));
    if (n == 4 && vdot(nrm, nrm) < 1e-12f) nrm = vcross(vsub(w[2], w[0]), vsub(w[3], w[0]));
    nrm = vnorm(nrm);
    if (vdot(nrm, vsub(w[0], CAM_p)) > 0) {
        if (!(mat & F_ZWEI)) return;
        nrm = vmul(nrm, -1);
    }
    /* Kameraraum */
    for (i = 0; i < n; i++) {
        V3 d = vsub(w[i], CAM_p);
        c[i] = v3(vdot(d, CAM_r), vdot(d, CAM_u), vdot(d, CAM_f));
    }
    /* an der Nahebene schneiden */
    for (i = 0; i < n; i++) {
        V3 a = c[i], b = c[(i + 1) % n];
        int ia = a.z >= NEAR, ib = b.z >= NEAR;
        if (ia) { cxv[k] = a.x; cyv[k] = a.y; cz[k] = a.z; k++; }
        if (ia != ib) {
            float u = (NEAR - a.z) / (b.z - a.z);
            cxv[k] = a.x + (b.x - a.x) * u; cyv[k] = a.y + (b.y - a.y) * u; cz[k] = NEAR; k++;
        }
    }
    if (k < 3) return;
    {   /* grob aus dem Bild? */
        int out_l = 1, out_r = 1, out_t = 1, out_b = 1;
        for (i = 0; i < k; i++) {
            float iz = 1.0f / cz[i];
            s[i].x = CAM_cx + cxv[i] * CAM_fx * iz;
            s[i].y = CAM_cy - cyv[i] * CAM_fy * iz;
            s[i].iz = iz * ZS;
            if (s[i].x >= VX0c) out_l = 0;
            if (s[i].x < VX1c) out_r = 0;
            if (s[i].y >= VY0c) out_t = 0;
            if (s[i].y < VY1c) out_b = 0;
        }
        if (out_l || out_r || out_t || out_b) return;
    }
    col = shade(mat, ctr, nrm);
    raster(s, k, col, mat);
}

void r_quad(V3 a, V3 b, V3 c, V3 d, int mat) { V3 p[4]; p[0] = a; p[1] = b; p[2] = c; p[3] = d; r_poly(p, 4, mat); }
void r_tri(V3 a, V3 b, V3 c, int mat) { V3 p[3]; p[0] = a; p[1] = b; p[2] = c; r_poly(p, 3, mat); }

/* Fläche mit Außennormale bzgl. Mittelpunkt m ausrichten */
static void face4(V3 a, V3 b, V3 c, V3 d, V3 m, int mat)
{
    V3 n = vcross(vsub(b, a), vsub(c, a)), fc = vmul(vadd(vadd(a, b), vadd(c, d)), .25f);
    if (vdot(n, vsub(fc, m)) < 0) r_quad(d, c, b, a, mat & ~F_ZWEI);
    else r_quad(a, b, c, d, mat & ~F_ZWEI);
}
static void face3(V3 a, V3 b, V3 c, V3 m, int mat)
{
    V3 n = vcross(vsub(b, a), vsub(c, a)), fc = vmul(vadd(vadd(a, b), c), 1.0f / 3);
    if (vdot(n, vsub(fc, m)) < 0) r_tri(c, b, a, mat & ~F_ZWEI);
    else r_tri(a, b, c, mat & ~F_ZWEI);
}
static void box_(float cx, float cy, float cz, float sx, float sy, float sz, int mat, int boden)
{
    float x0 = cx - sx / 2, x1 = cx + sx / 2, y0 = cy - sy / 2, y1 = cy + sy / 2, z0 = cz - sz / 2, z1 = cz + sz / 2;
    V3 m = v3(cx, cy, cz);
    V3 p000 = {x0, y0, z0}, p100 = {x1, y0, z0}, p010 = {x0, y1, z0}, p110 = {x1, y1, z0};
    V3 p001 = {x0, y0, z1}, p101 = {x1, y0, z1}, p011 = {x0, y1, z1}, p111 = {x1, y1, z1};
    face4(p010, p110, p111, p011, m, mat);              /* oben */
    if (boden) face4(p000, p100, p101, p001, m, mat);   /* unten */
    face4(p000, p100, p110, p010, m, mat);              /* -z */
    face4(p001, p101, p111, p011, m, mat);              /* +z */
    face4(p000, p001, p011, p010, m, mat);              /* -x */
    face4(p100, p101, p111, p110, m, mat);              /* +x */
}
void r_box(float cx, float cy, float cz, float sx, float sy, float sz, int mat) { box_(cx, cy, cz, sx, sy, sz, mat, 1); }
void r_boxo(float cx, float cy, float cz, float sx, float sy, float sz, int mat) { box_(cx, cy, cz, sx, sy, sz, mat, 0); }

void r_cyl(V3 a, V3 b, float r, int n, int mat)
{
    V3 ax = vsub(b, a), u, v, m = vmul(vadd(a, b), .5f);
    V3 pa[12], pb[12];
    int i;
    if (n > 12) n = 12;
    ax = vnorm(ax);
    u = fabsf(ax.y) < .9f ? vnorm(vcross(ax, v3(0, 1, 0))) : vnorm(vcross(ax, v3(1, 0, 0)));
    v = vcross(ax, u);
    for (i = 0; i < n; i++) {
        float t = i * 6.2831853f / n;
        V3 o = vadd(vmul(u, cosf(t) * r), vmul(v, sinf(t) * r));
        pa[i] = vadd(a, o); pb[i] = vadd(b, o);
    }
    for (i = 0; i < n; i++) face4(pa[i], pa[(i + 1) % n], pb[(i + 1) % n], pb[i], m, mat);
    {   /* Deckel */
        V3 q[12];
        for (i = 0; i < n; i++) q[i] = pb[i];
        if (vdot(vcross(vsub(q[1], q[0]), vsub(q[2], q[0])), vsub(b, a)) < 0) for (i = 0; i < n; i++) q[i] = pb[n - 1 - i];
        r_poly(q, n > 8 ? 8 : n, mat & ~F_ZWEI);
        for (i = 0; i < n; i++) q[i] = pa[n - 1 - i];
        if (vdot(vcross(vsub(q[1], q[0]), vsub(q[2], q[0])), vsub(a, b)) < 0) for (i = 0; i < n; i++) q[i] = pa[i];
        r_poly(q, n > 8 ? 8 : n, mat & ~F_ZWEI);
    }
}

/* Ellipsoid-Ausschnitt: v (Breite) von v0..v1 (0 = Nordpol oben, 1 = Südpol), u (Umfang) u0..u1 (0..1, 0 = +z vorn) */
void r_ell(V3 c, float rx, float ry, float rz, int nu, int nv, int mat, float v0, float v1, float u0, float u1)
{
    int i, j;
    static V3 P[13][13];
    if (nu > 12) nu = 12;
    if (nv > 12) nv = 12;
    for (j = 0; j <= nv; j++) {
        float th = (v0 + (v1 - v0) * j / nv) * 3.14159265f, sy = cosf(th), sr = sinf(th);
        for (i = 0; i <= nu; i++) {
            float ph = (u0 + (u1 - u0) * i / nu) * 6.2831853f;
            P[j][i] = v3(c.x + sinf(ph) * sr * rx, c.y + sy * ry, c.z + cosf(ph) * sr * rz);
        }
    }
    for (j = 0; j < nv; j++) for (i = 0; i < nu; i++) {
        V3 a = P[j][i], b = P[j][i + 1], d = P[j + 1][i + 1], e = P[j + 1][i];
        if (vlen(vsub(a, b)) < 1e-5f) face3(a, d, e, c, mat);
        else if (vlen(vsub(d, e)) < 1e-5f) face3(a, b, d, c, mat);
        else face4(a, b, d, e, c, mat);
    }
}

/* ---------- Linien und Lichthöfe ---------- */
void r_line(V3 a, V3 b, int col)
{
    V3 wa = m_apply(&OM, a), wb = m_apply(&OM, b);
    V3 da = vsub(wa, CAM_p), db = vsub(wb, CAM_p);
    float za = vdot(da, CAM_f), zb2 = vdot(db, CAM_f), xa, ya, xb, yb, ia, ib;
    int i, n;
    if (za < NEAR && zb2 < NEAR) return;
    if (za < NEAR) { float u = (NEAR - za) / (zb2 - za); da = vlerp(da, db, u); za = NEAR; }
    if (zb2 < NEAR) { float u = (NEAR - zb2) / (za - zb2); db = vlerp(db, da, u); zb2 = NEAR; }
    ia = 1 / za; ib = 1 / zb2;
    xa = CAM_cx + vdot(da, CAM_r) * CAM_fx * ia; ya = CAM_cy - vdot(da, CAM_u) * CAM_fy * ia;
    xb = CAM_cx + vdot(db, CAM_r) * CAM_fx * ib; yb = CAM_cy - vdot(db, CAM_u) * CAM_fy * ib;
    n = (int)(fabsf(xb - xa) > fabsf(yb - ya) ? fabsf(xb - xa) : fabsf(yb - ya)) + 1;
    if (n > 800) n = 800;
    for (i = 0; i <= n; i++) {
        float u = (float)i / n;
        int x = (int)(xa + (xb - xa) * u), y = (int)(ya + (yb - ya) * u), iz;
        if (x < VX0c || x >= VX1c || y < VY0c || y >= VY1c) continue;
        iz = (int)((ia + (ib - ia) * u) * ZS * 256.0f);
        if (iz > zbuf[(y - VY0) * W + x]) { fb[y * W + x] = (unsigned char)MAT2PIX(col); }
    }
}

float r_glow(V3 pm, float radius, float k, int ztest)
{
    V3 w = m_apply(&OM, pm);
    float sx, sy, z, rp;
    int x0, x1, y0, y1, x, y, iz;
    if (!proj(w, &sx, &sy, &z)) return 0;
    if (z < .6f) return 0;
    if (sx < VX0c - 80 || sx > VX1c + 80 || sy < VY0c - 60 || sy > VY1c + 60) return 0;
    iz = (int)(ZS / z * 256.0f * 0.999f);
    if (ztest && (int)sx >= VX0c && (int)sx < VX1c && (int)sy >= VY0c && (int)sy < VY1c && zbuf[((int)sy - VY0) * W + (int)sx] > iz) return 0;
    rp = radius * CAM_fx / z;
    if (rp < 1.2f) rp = 1.2f;
    if (rp > 70) rp = 70;
    x0 = (int)(sx - rp); x1 = (int)(sx + rp) + 1; y0 = (int)(sy - rp / 1.2f); y1 = (int)(sy + rp / 1.2f) + 1;
    if (x0 < VX0c) x0 = VX0c;
    if (x1 > VX1c) x1 = VX1c;
    if (y0 < VY0c) y0 = VY0c;
    if (y1 > VY1c) y1 = VY1c;
    for (y = y0; y < y1; y++) {
        float dy = (y + .5f - sy) * 1.2f;
        unsigned char *p = fb + y * W;
        for (x = x0; x < x1; x++) {
            float dx = x + .5f - sx, q = (dx * dx + dy * dy) / (rp * rp);
            if (q < 1) { float a = 1 - q; int ad = (int)(k * a * a * a + .5f); if (ad > 0) p[x] = addp(p[x], ad); }
        }
    }
    return 1;
}

void r_flare(V3 pm, float len, float k)
{
    V3 w = m_apply(&OM, pm);
    float sx, sy, z;
    int x, y, iz, l;
    if (!proj(w, &sx, &sy, &z)) return;
    y = (int)sy;
    if (y < VY0c || y >= VY1c || sx < -len || sx > W + len) return;
    iz = (int)(ZS / z * 256.0f * 0.999f);
    if ((int)sx >= 0 && (int)sx < W && zbuf[(y - VY0) * W + (int)sx] > iz) return;
    l = (int)len;
    for (x = (int)sx - l; x <= (int)sx + l; x++) {
        float a;
        int ad;
        if (x < VX0c || x >= VX1c) continue;
        a = 1 - fabsf(x - sx) / len;
        ad = (int)(k * a * a + .5f);
        if (ad > 0) fb[y * W + x] = addp(fb[y * W + x], ad);
        if (ad > 2 && y + 1 < VY1c) fb[(y + 1) * W + x] = addp(fb[(y + 1) * W + x], ad / 3);
    }
}
