/* Bevor ich nichts mehr fühle – kleine 3D-Engine für VGA 320x200x256 (flach schattierte Polygone, Z-Puffer). */
#ifndef R3D_H
#define R3D_H
#include <math.h>
#include "demo.h"

/* Bildausschnitt 2.39:1 (Kinobalken wie im Original) */
#define VY0 44
#define VH 112
#define VY1 (VY0 + VH)

typedef struct { float x, y, z; } V3;
static inline V3 v3(float x, float y, float z) { V3 r = {x, y, z}; return r; }
static inline V3 vadd(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 vsub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 vmul(V3 a, float k) { return v3(a.x * k, a.y * k, a.z * k); }
static inline float vdot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 vcross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline float vlen(V3 a) { return sqrtf(vdot(a, a)); }
static inline V3 vnorm(V3 a) { float l = vlen(a); return l > 1e-9f ? vmul(a, 1.0f / l) : a; }
static inline V3 vlerp(V3 a, V3 b, float u) { return v3(a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u); }
static inline float lerpf(float a, float b, float u) { return a + (b - a) * u; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float smoothf(float u) { u = clampf(u, 0, 1); return u * u * (3 - 2 * u); }
static inline float rampf(float t, float a, float b) { return clampf((t - a) / (b - a), 0, 1); }

/* Modellmatrix: Zeilen = Achsen (Spalten-Konvention: welt = R*p + T) */
typedef struct { float m[9]; V3 t; } M34;
extern M34 OM;                 /* aktuelle Modellmatrix */
M34 m_ident(void);
M34 m_mul(M34 a, M34 b);       /* a*b */
M34 m_rotY(float a);
M34 m_rotX(float a);
M34 m_rotZ(float a);
M34 m_trans(float x, float y, float z);
V3 m_apply(const M34 *m, V3 p);
V3 m_dir(const M34 *m, V3 d);
void om_push(void);
void om_pop(void);
void om_mul(M34 b);            /* OM = OM*b */

/* Paletten-Rampen: 16 Rampen zu je 16 Stufen */
enum { R_GRAU, R_AUTO, R_HAUT, R_HOOD, R_BART, R_GELB, R_ROT, R_MAG, R_CYAN, R_MEER, R_HIMMEL, R_STEIN, R_GRUEN, R_WEISS, R_ZIEGEL, R_LILA };
/* Material: Rampe | Grundhelligkeit<<4 | Flags */
#define MAT(r, l) ((r) | ((l) << 4))
#define PIX(r, l) (((r) << 4) | (l))     /* Palettenindex */
#define MAT2PIX(m) ((((m) & 15) << 4) | (((m) >> 4) & 15))
#define F_EMIS 0x100   /* leuchtet selbst */
#define F_ZWEI 0x200   /* zweiseitig */
#define F_GEIST 0x400  /* gerastert halbdurchsichtig */
#define F_NOZ 0x800    /* ohne Z-Test, immer obenauf */
#define F_GLANZ 0x1000 /* glänzend: Fülllicht stärker */

/* Licht */
typedef struct { V3 p; float r, k; } Licht;
#define MAX_LICHT 48
extern Licht LI[MAX_LICHT];
extern int n_licht;
extern int L_tint;
extern float L_amb, L_mond, L_fill, L_nebel, L_nebelLvl, L_kontrast;
extern V3 L_monddir, L_fillpos;
extern int sp_lichter;  /* Spot (Scheinwerfer) */
extern V3 SP_p, SP_d; extern float SP_k;
void licht_reset(void);
void licht_add(V3 p, float r, float k);

/* Kamera */
extern V3 CAM_p, CAM_r, CAM_u, CAM_f;
extern float CAM_fx, CAM_fy, CAM_cx, CAM_cy;
void cam_set(V3 p, V3 l, float fovDeg, float roll, float rx, float ry);
void cam_mirror_view(int x0, int y0, int x1, int y1);  /* Zeichenbereich (Spiegel) */
void cam_full_view(void);
int  proj(V3 w, float *sx, float *sy, float *z);         /* Weltpunkt -> Bild */

/* Zeichnen */
extern int zbuf[W * VH];
extern int VX0c, VY0c, VX1c, VY1c;
void r_clear_z(void);
void r_poly(const V3 *p, int n, int mat);          /* Modellraum (OM), konvexes Polygon */
void r_quad(V3 a, V3 b, V3 c, V3 d, int mat);
void r_tri(V3 a, V3 b, V3 c, int mat);
void r_box(float cx, float cy, float cz, float sx, float sy, float sz, int mat);
void r_boxo(float cx, float cy, float cz, float sx, float sy, float sz, int mat); /* ohne Boden */
void r_cyl(V3 a, V3 b, float r, int n, int mat);    /* Zylinder a->b */
void r_ell(V3 c, float rx, float ry, float rz, int nu, int nv, int mat, float v0, float v1, float u0, float u1);
void r_line(V3 a, V3 b, int col);                     /* dünne Linie, Z-geprüft, Weltraum über OM */
float r_glow(V3 p, float radius, float k, int z);     /* Lichthof um Modellpunkt; liefert sichtbar 0/1 */
void r_flare(V3 p, float len, float k);               /* waagerechter Lichtstreifen */
void r_shadelevel(int mat, float L, int *out);

/* Pixel aufhellen innerhalb der eigenen Rampe, Überlauf -> Weiß */
static inline unsigned char addp(unsigned char p, int a)
{
    int r = p & 0xF0, l = (p & 15) + a;
    if (l <= 15) return l < 0 ? r : r | l;
    if (r == (R_WEISS << 4)) return (R_WEISS << 4) | 15;
    l = 8 + (l - 15); return (R_WEISS << 4) | (l > 15 ? 15 : l);
}
static inline unsigned char subp(unsigned char p, int a) { int l = (p & 15) - a; return (p & 0xF0) | (l < 0 ? 0 : l); }

float hashf(int n);
float noise1(float x);

#endif
