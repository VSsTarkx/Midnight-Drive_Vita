#include <string.h>
#include "cars.h"

const CarModel car_models[NMODELS] = {
 /* nom, type, kW, kg, grip, frein, vmax, appui, vit, trans, élec, prix, couleur,
    long, 1/2 larg, nez, ceinture, toit, cabine..., aileron, roue, bandes, style */
 { "Lutin 1.2", "Citadine", 62, 920, 0.97f, 0.95f, 168, 0.000004f, 5, DRIVE_FWD, 0, 0, 3,
   3.5f, 0.82f, 0.74f, 0.92f, 1.52f, -0.47f, -0.42f, 0.04f, 0.24f, 0.0f, 0.31f, 0, 1 },
 { "Mistral RS", "Compacte sportive", 150, 1180, 1.06f, 1.00f, 232, 0.000012f, 6, DRIVE_FWD, 0, 18000, 0,
   4.0f, 0.88f, 0.70f, 0.90f, 1.40f, -0.45f, -0.36f, 0.04f, 0.23f, 0.12f, 0.32f, 0, 0 },
 { "Renard 4x4", "Rallye", 205, 1310, 1.09f, 1.03f, 236, 0.000018f, 6, DRIVE_AWD, 0, 32000, 8,
   4.2f, 0.90f, 0.72f, 0.94f, 1.45f, -0.33f, -0.24f, 0.06f, 0.22f, 0.42f, 0.34f, 1, 2 },
 { "Kaze GT", "Coupé", 255, 1370, 1.14f, 1.05f, 268, 0.000020f, 6, DRIVE_RWD, 0, 48000, 2,
   4.4f, 0.92f, 0.62f, 0.84f, 1.26f, -0.36f, -0.20f, 0.00f, 0.18f, 0.20f, 0.33f, 0, 0 },
 { "Brutus V8", "Muscle car", 345, 1690, 1.04f, 0.98f, 278, 0.000010f, 5, DRIVE_RWD, 0, 55000, 6,
   4.9f, 0.97f, 0.78f, 0.92f, 1.32f, -0.30f, -0.19f, -0.03f, 0.10f, 0.12f, 0.36f, 1, 0 },
 { "Volta E", "Berline électrique", 305, 1620, 1.17f, 1.08f, 252, 0.000020f, 1, DRIVE_AWD, 1, 72000, 5,
   4.7f, 0.95f, 0.60f, 0.88f, 1.36f, -0.43f, -0.22f, 0.03f, 0.27f, 0.0f, 0.34f, 0, 0 },
 { "Falcone 430", "Supercar", 445, 1330, 1.27f, 1.15f, 322, 0.000038f, 6, DRIVE_RWD, 0, 150000, 1,
   4.5f, 0.99f, 0.48f, 0.76f, 1.13f, -0.24f, -0.08f, 0.08f, 0.30f, 0.22f, 0.34f, 0, 3 },
 { "Éclair LM", "Prototype d'endurance", 520, 940, 1.46f, 1.30f, 338, 0.000085f, 6, DRIVE_RWD, 0, 320000, 7,
   4.7f, 1.00f, 0.38f, 0.60f, 1.02f, -0.18f, -0.04f, 0.10f, 0.28f, 0.55f, 0.34f, 1, 4 },
 /* 8 : petite citadine ronde, grands phares, hayon haut */
 { "Cigale", "Citadine", 70, 860, 1.00f, 0.97f, 175, 0.000004f, 5, DRIVE_FWD, 0, 9000, 3,
   3.4f, 0.80f, 0.74f, 0.94f, 1.52f, -0.48f, -0.44f, 0.08f, 0.26f, 0.0f, 0.29f, 0, 5 },
 /* 9 : petit roadster découvert, capot long et bas */
 { "Mimosa", "Roadster", 140, 1060, 1.06f, 1.00f, 222, 0.000008f, 6, DRIVE_RWD, 0, 26000, 0,
   3.95f, 0.86f, 0.66f, 0.84f, 1.05f, -0.40f, -0.30f, -0.06f, 0.04f, 0.0f, 0.31f, 0, 6 },
 /* 10 et 11 : circulation seulement */
 { "Camionnette", "Utilitaire", 90, 2100, 0.90f, 0.85f, 130, 0.000004f, 5, DRIVE_RWD, 0, 0, 7,
   5.6f, 0.95f, 1.00f, 1.00f, 2.35f, -0.50f, -0.50f, 0.10f, 0.28f, 0.0f, 0.36f, 0, 7 },
 { "Camion", "Poids lourd", 300, 14000, 0.80f, 0.70f, 100, 0.000002f, 6, DRIVE_RWD, 0, 0, 7,
   12.5f, 1.28f, 1.00f, 1.00f, 4.0f, -0.50f, -0.50f, 0.10f, 0.28f, 0.0f, 0.52f, 0, 8, 0.37f },
};

const uint32_t paints[NPAINTS] = {
    RGB(200, 35, 40), RGB(235, 90, 20), RGB(30, 70, 190), RGB(240, 195, 30), RGB(20, 130, 70),
    RGB(110, 190, 225), RGB(40, 42, 50), RGB(230, 232, 238), RGB(30, 110, 215), RGB(130, 40, 150)
};
const char *paint_names[NPAINTS] = { "Rouge", "Orange", "Bleu nuit", "Jaune", "Vert", "Ciel", "Noir", "Blanc", "Azur", "Violet" };
/* ------------------------------------------------------------------ livrées de course (faux sponsors, numéros, bandes) */
enum { P_CLEAN, P_CENTER, P_SIDE, P_ROCKER, P_DIAG, P_CHECK, P_ROOF, P_OFFSET };
typedef struct { const char *name; uint32_t base, c1, c2; int pat, num, sp1, sp2; } Livery;
static const Livery liveries[NLIV] = {
    { "Rouge Sprint",  RGB(214, 28, 36),  RGB(245, 245, 248), RGB(20, 22, 30),   P_CENTER, 7,  0, 1 },
    { "Bleu Endurance", RGB(22, 64, 170), RGB(245, 245, 248), RGB(250, 206, 20), P_SIDE,   24, 2, 3 },
    { "Noir Nocturne", RGB(18, 18, 24),   RGB(70, 220, 240),  RGB(214, 28, 36),  P_SIDE,   1,  5, 6 },
    { "Jaune Rallye",  RGB(250, 206, 20), RGB(20, 20, 24),    RGB(245, 245, 248), P_DIAG,   11, 3, 4 },
    { "Blanc Grand Prix", RGB(238, 238, 244), RGB(22, 64, 170), RGB(214, 28, 36), P_ROCKER, 5,  8, 9 },
    { "Vert Classique", RGB(16, 92, 52),  RGB(236, 228, 190), RGB(20, 20, 24),   P_CENTER, 3,  4, 1 },
    { "Orange Turbo",  RGB(255, 120, 20), RGB(20, 20, 24),    RGB(245, 245, 248), P_OFFSET, 88, 7, 0 },
    { "Violet Néon",   RGB(104, 40, 168), RGB(70, 220, 240),  RGB(245, 245, 248), P_CHECK,  66, 6, 9 },
    { "Argent Flèche", RGB(190, 196, 208), RGB(214, 28, 36),  RGB(20, 22, 30),   P_ROOF,   12, 8, 5 },
    { "Turquoise Damier", RGB(0, 150, 150), RGB(20, 20, 24),  RGB(245, 245, 248), P_CHECK,  42, 2, 7 },
};

int look_is_livery(int look) { return look >= NPAINTS && look < NLOOKS; }
const char *look_name(int look)
{
    if (look < 0 || look >= NLOOKS) look = 0;
    return look < NPAINTS ? paint_names[look] : liveries[look - NPAINTS].name;
}
uint32_t look_color(int look)
{
    if (look < 0 || look >= NLOOKS) look = 0;
    return look < NPAINTS ? paints[look] : liveries[look - NPAINTS].base;
}

const char *up_names[UP_COUNT] = { "Moteur", "Pneus", "Allègement", "Freins", "Aérodynamique" };
const int up_max[UP_COUNT] = { 3, 3, 3, 2, 2 };

const char *drive_name(int d) { return d == DRIVE_FWD ? "Traction" : d == DRIVE_RWD ? "Propulsion" : "4 roues motrices"; }

void car_spec(int m, const uint8_t *up, CarSpec *s)
{
    const CarModel *c = &car_models[m];
    static const uint8_t none[UP_COUNT] = { 0 };
    if (!up) up = none;
    s->power = c->power_kw * 1000.0f * (1.0f + 0.09f * up[UP_ENGINE]);
    s->mass = c->mass * (1.0f - 0.04f * up[UP_WEIGHT]);
    s->grip = c->grip * (1.0f + 0.04f * up[UP_TIRES]);
    s->brake = c->brake * (1.0f + 0.08f * up[UP_BRAKES]);
    s->downforce = c->downforce + 0.000012f * up[UP_AERO];
    s->vmax = c->vmax_kmh / 3.6f * (1.0f + 0.025f * up[UP_ENGINE]);
    s->gears = c->gears;
    s->drive = c->drive;
    s->electric = c->electric;
    s->crr = 0.015f;
    s->cd = (0.88f * s->power - s->crr * s->mass * 9.81f * s->vmax) / (s->vmax * s->vmax * s->vmax);
    if (s->cd < 0.15f) s->cd = 0.15f;
    static const float r5[] = { 0.28f, 0.44f, 0.62f, 0.81f, 1.05f };
    static const float r6[] = { 0.25f, 0.38f, 0.52f, 0.68f, 0.85f, 1.05f };
    for (int i = 0; i < 8; i++) s->gear_top[i] = s->vmax * 1.05f;
    if (s->gears == 5) for (int i = 0; i < 5; i++) s->gear_top[i] = s->vmax * r5[i];
    if (s->gears == 6) for (int i = 0; i < 6; i++) s->gear_top[i] = s->vmax * r6[i];
    if (s->gears == 1) s->gear_top[0] = s->vmax * 1.08f;
}

int car_pp(const CarSpec *s)
{
    float pw = s->power / s->mass;
    float pp = 90 + 0.8f * pw + 220 * (s->grip - 0.9f) + 0.35f * (s->vmax * 3.6f - 150) + 80000 * s->downforce
               + 60 * (s->brake - 0.95f) + (s->drive == DRIVE_AWD ? 10 : 0);
    return (int)(pp + 0.5f);
}

int car_base_pp(int m) { CarSpec s; car_spec(m, NULL, &s); return car_pp(&s); }

int up_price(int model, int type, int level)
{
    static const int base[UP_COUNT] = { 2200, 1400, 1800, 900, 1600 };
    float k = 1.0f + car_models[model].price / 55000.0f;
    return (int)(base[type] * level * k / 100) * 100;
}

/* ------------------------------------------------------------------ */
typedef struct { float z, w, h; } Station;

static void body_section(Builder *b, Station a, Station c, uint32_t col, V3 in)
{
    float y0 = 0.22f;
    uint32_t low = col_scale(col, 0.55f);
    for (int s = -1; s <= 1; s += 2) {
        V3 a0 = v3(s * a.w * 0.94f, y0, a.z), a1 = v3(s * a.w, y0 + 0.16f, a.z), a2 = v3(s * a.w, a.h * 0.80f, a.z), a3 = v3(s * a.w * 0.84f, a.h, a.z);
        V3 c0 = v3(s * c.w * 0.94f, y0, c.z), c1 = v3(s * c.w, y0 + 0.16f, c.z), c2 = v3(s * c.w, c.h * 0.80f, c.z), c3 = v3(s * c.w * 0.84f, c.h, c.z);
        b_quad_lit(b, a0, c0, c1, a1, low, in);
        b_quad_lit(b, a1, c1, c2, a2, col, in);
        b_quad_lit(b, a2, c2, c3, a3, col, in);
    }
    b_quad_lit(b, v3(-a.w * 0.84f, a.h, a.z), v3(a.w * 0.84f, a.h, a.z), v3(c.w * 0.84f, c.h, c.z), v3(-c.w * 0.84f, c.h, c.z), col, in);
}

static void end_cap(Builder *b, Station a, uint32_t col, V3 in)
{
    float y0 = 0.22f;
    V3 p0 = v3(-a.w * 0.94f, y0, a.z), p1 = v3(a.w * 0.94f, y0, a.z), p2 = v3(a.w, a.h * 0.80f, a.z), p3 = v3(-a.w, a.h * 0.80f, a.z);
    V3 p4 = v3(a.w * 0.84f, a.h, a.z), p5 = v3(-a.w * 0.84f, a.h, a.z);
    b_quad_lit(b, p0, p1, p2, p3, col, in);
    b_quad_lit(b, p3, p2, p4, p5, col, in);
}

static void front_rect(Builder *b, float x0, float x1, float y0, float y1, float z, uint32_t c)
{
    b_quad(b, v3(x0, y0, z), v3(x1, y0, z), v3(x1, y1, z), v3(x0, y1, z), c);
}

/* rectangle vertical texturé, vu de l'avant (back = 0) ou de l'arrière (back = 1, l'image n'est pas inversée) */
static void front_rect_uv(Builder *b, float x0, float x1, float y0, float y1, float z, int tx, int back)
{
    TexRect r = tex_rect(tx);
    if (tx == TX_PLATE) {
        r.u0 = 0.5f / 128.0f; r.u1 = 127.5f / 128.0f;
        r.v0 = 96.5f / 256.0f; r.v1 = 127.5f / 256.0f;
    }
    if (back) r = tex_flipu(r);
    b_quad_uv(b, v3(x0, y0, z), v3(x1, y0, z), v3(x1, y1, z), v3(x0, y1, z), tex_flipv(r), WHITE);
}

static float body_h_at(const Station *st, int n, float z)
{
    for (int i = 0; i + 1 < n; i++)
        if (z >= st[i].z && z <= st[i + 1].z)
            return lerpf(st[i].h, st[i + 1].h, (z - st[i].z) / (st[i + 1].z - st[i].z + 1e-5f));
    return st[0].h;
}

static void build_van(Builder *b, const CarModel *c, uint32_t col);
static void build_truck(Builder *b, const CarModel *c, uint32_t col);
/* ---- aides pour les livrées ---- */
static float body_w_at(const Station *st, int n, float z)
{
    for (int i = 0; i + 1 < n; i++)
        if (z >= st[i].z && z <= st[i + 1].z) return lerpf(st[i].w, st[i + 1].w, (z - st[i].z) / (st[i + 1].z - st[i].z + 1e-5f));
    return st[0].w;
}

/* bande de couleur sur les deux flancs, de z0 à z1, entre les hauteurs ya et yb (limitées à la caisse) */
/* bande de couleur sur les deux flancs, de z0 à z1, entre les hauteurs ya et yb (limitées à la caisse) */
static void flank_band(Builder *b, const Station *st, int n, float z0, float z1, float ya, float yb, uint32_t col)
{
    for (int i = 0; i + 1 < n; i++) {
        float za = z0 > st[i].z ? z0 : st[i].z, zb = z1 < st[i + 1].z ? z1 : st[i + 1].z;
        if (zb <= za) continue;
        float wa = body_w_at(st, n, za) + 0.028f, wb2 = body_w_at(st, n, zb) + 0.028f;
        float ma = body_h_at(st, n, za) * 0.78f, mb = body_h_at(st, n, zb) * 0.78f;
        float a1 = yb < ma ? yb : ma, b1 = yb < mb ? yb : mb;
        if (a1 <= ya || b1 <= ya) continue;
        for (int s = -1; s <= 1; s += 2)
            b_quad(b, v3(s * wa, ya, za), v3(s * wb2, ya, zb), v3(s * wb2, b1, zb), v3(s * wa, a1, za), col);
    }
}

/* bande sur le dessus (capot, toit, coffre), de x0 à x1 de chaque côté du milieu */
static void top_stripe(Builder *b, const Station *st, float zr, float zrr, float zrf, float hr, float x0, float x1, uint32_t sc)
{
    for (int s = -1; s <= 1; s += 2) {
        float xa = s * x0, xb = s * x1;
        for (int i = 3; i < 5; i++)
            b_quad(b, v3(xa, st[i].h + 0.012f, st[i].z), v3(xb, st[i].h + 0.012f, st[i].z), v3(xb, st[i + 1].h + 0.012f, st[i + 1].z), v3(xa, st[i + 1].h + 0.012f, st[i + 1].z), sc);
        b_quad(b, v3(xa, hr + 0.012f, zrr), v3(xb, hr + 0.012f, zrr), v3(xb, hr + 0.012f, zrf), v3(xa, hr + 0.012f, zrf), sc);
        for (int i = 0; i < 2; i++) {
            float za = st[i].z, zb = st[i + 1].z < zr ? st[i + 1].z : zr;
            if (zb > za) b_quad(b, v3(xa, st[i].h + 0.012f, za), v3(xb, st[i].h + 0.012f, za), v3(xb, body_h_at(st, 6, zb) + 0.012f, zb), v3(xa, body_h_at(st, 6, zb) + 0.012f, zb), sc);
        }
    }
}

/* image collée sur un flanc : lue de gauche à droite quand on regarde la voiture de ce côté.
   zc = centre, ox = position du bord gauche par rapport au centre (en lecture), w = largeur */
static void side_img(Builder *b, int s, float x, float zc, float ox, float w, float y0, float y1, TexRect r, uint32_t tint)
{
    float zl = zc - s * ox, zr2 = zc - s * (ox + w);
    b_quad_uv(b, v3(x, y0, zl), v3(x, y0, zr2), v3(x, y1, zr2), v3(x, y1, zl), tex_flipv(r), tint);
}

/* image à plat sur le capot : se lit depuis l'arrière de la voiture (caméra de poursuite) */
static void top_img(Builder *b, const Station *st, float xc, float zc, float hw, float hh, TexRect r, uint32_t tint)
{
    float za = zc - hh, zb = zc + hh;
    float ya = body_h_at(st, 6, za) + 0.032f, yb = body_h_at(st, 6, zb) + 0.032f;
    b_quad_uv(b, v3(xc + hw, ya, za), v3(xc - hw, ya, za), v3(xc - hw, yb, zb), v3(xc + hw, yb, zb), tex_flipv(r), tint);
}

/* numéro de course sur un flanc : chiffres teintés, centrés en zc */
static void side_number(Builder *b, int s, float x, float zc, float yc, int num, float dh, uint32_t tint)
{
    int d[2], nd = 0;
    if (num >= 10) d[nd++] = num / 10;
    d[nd++] = num % 10;
    float dw = dh * 0.62f, tw = dw * nd;
    for (int i = 0; i < nd; i++) side_img(b, s, x, zc, -tw / 2 + i * dw, dw, yc - dh / 2, yc + dh / 2, tex_digit(d[i]), tint);
}

static void top_number(Builder *b, const Station *st, float zc, int num, float dh, uint32_t tint)
{
    int d[2], nd = 0;
    if (num >= 10) d[nd++] = num / 10;
    d[nd++] = num % 10;
    float dw = dh * 0.62f, tw = dw * nd;
    for (int i = 0; i < nd; i++) top_img(b, st, -(-tw / 2 + i * dw + dw / 2), zc, dw / 2, dh / 2, tex_digit(d[i]), tint);
}



static void build_body(Builder *b, int m, uint32_t col, int look)
{
    const Livery *lv = look >= NPAINTS && look < NLOOKS ? &liveries[look - NPAINTS] : NULL;
    if (lv) col = lv->base;
    const CarModel *c = &car_models[m];
    if (c->style == 7) { build_van(b, c, col); return; }
    if (c->style == 8) { build_truck(b, c, col); return; }
    float L = c->len, W = c->half_w, belt = c->belt_h, nose = c->nose_h;
    Station st[6] = {
        { -0.50f * L, W * 0.90f, belt * 0.96f },
        { -0.40f * L, W * 1.00f, belt },
        { -0.10f * L, W * 0.96f, belt * 0.98f },
        { c->cab_front * L, W * 0.97f, belt * 0.97f },
        { 0.40f * L, W * 0.98f, nose + 0.06f },
        { 0.50f * L, W * 0.78f, nose * 0.86f },
    };
    V3 in = v3(0, 0.5f, 0);
    uint32_t glass = RGB(35, 55, 80), glass2 = RGB(60, 90, 125), trim = RGB(18, 18, 22);

    /* ombre */
    float sw = W * 1.12f, sl = L * 0.54f;
    b_quad(b, v3(-sw, 0.025f, -sl), v3(sw, 0.025f, -sl), v3(sw, 0.025f, sl), v3(-sw, 0.025f, sl), RGBA(0, 0, 0, 110));

    for (int i = 0; i < 5; i++) body_section(b, st[i], st[i + 1], col, v3(0, 0.45f, (st[i].z + st[i + 1].z) / 2));
    end_cap(b, st[0], col_scale(col, 0.85f), in);
    end_cap(b, st[5], col, in);

    float zr = c->cab_rear * L, zrr = c->roof_rear * L, zrf = c->roof_front * L, zf = c->cab_front * L;
    float hb = belt * 0.96f, hr = c->roof_h, wb = W * 0.82f, wr = W * 0.66f;
    V3 cin = v3(0, belt, (zrr + zrf) / 2);
    if (c->style == 6) {
        /* roadster : pare-brise bas, cockpit ouvert, sièges et arceaux */
        b_quad_lit_uv(b, v3(-wr, hr, zrf), v3(wr, hr, zrf), v3(wb, hb, zf), v3(-wb, hb, zf), tex_rect(TX_GLASS), WHITE, cin);
        for (int s = -1; s <= 1; s += 2) {
            b_box(b, v3(s * (wb + wr) * 0.5f, (hb + hr) * 0.5f, (zf + zrf) * 0.5f), v3(0.03f, (hr - hb) * 0.5f, 0.03f), 0, trim);
            b_box(b, v3(s * (W + 0.08f), belt + 0.06f, zf - 0.18f), v3(0.11f, 0.07f, 0.08f), 0, col);
            b_box(b, v3(s * 0.34f, hb + 0.10f, zr + 0.55f), v3(0.22f, 0.09f, 0.26f), 0, RGB(70, 52, 40));
            b_box(b, v3(s * 0.34f, hb + 0.34f, zr + 0.28f), v3(0.21f, 0.27f, 0.06f), 0, RGB(84, 62, 48));
            b_box(b, v3(s * 0.34f, hb + 0.66f, zr + 0.24f), v3(0.09f, 0.08f, 0.05f), 0, RGB(84, 62, 48));
            b_box(b, v3(s * 0.46f, hb + 0.42f, zr - 0.10f), v3(0.035f, 0.40f, 0.035f), 0, col_scale(col, 0.7f));
        }
        b_box(b, v3(0, hb + 0.80f, zr - 0.10f), v3(0.46f, 0.035f, 0.035f), 0, col_scale(col, 0.7f));
        b_quad(b, v3(-wb, hb + 0.012f, zr), v3(wb, hb + 0.012f, zr), v3(wb, hb + 0.012f, zf), v3(-wb, hb + 0.012f, zf), RGB(40, 34, 32));
        b_box(b, v3(0, hb + 0.12f, zf - 0.30f), v3(0.14f, 0.07f, 0.12f), 0, trim);       /* console */
        b_quad(b, v3(-wb, hb + 0.012f, zr - 0.02f), v3(wb, hb + 0.012f, zr - 0.02f), v3(wb, belt * 0.97f + 0.012f, zr - 0.55f), v3(-wb, belt * 0.97f + 0.012f, zr - 0.55f), col_scale(col, 0.9f));
    } else {
    b_quad_lit_uv(b, v3(-wb, hb, zr), v3(wb, hb, zr), v3(wr, hr, zrr), v3(-wr, hr, zrr), tex_flipv(tex_rect(TX_GLASS)), WHITE, cin);
    b_quad_lit_uv(b, v3(-wr, hr, zrf), v3(wr, hr, zrf), v3(wb, hb, zf), v3(-wb, hb, zf), tex_rect(TX_GLASS), WHITE, cin);
    b_quad_lit(b, v3(-wr, hr, zrr), v3(wr, hr, zrr), v3(wr, hr, zrf), v3(-wr, hr, zrf), c->style == 4 ? trim : col, cin);
    for (int s = -1; s <= 1; s += 2) {
        b_quad_lit_uv(b, v3(s * wb, hb, zr), v3(s * wb, hb, zf), v3(s * wr, hr, zrf), v3(s * wr, hr, zrr), tex_flipv(tex_rect(TX_GLASS_SIDE)), WHITE, cin);
        float zm = (zrr + zrf) * 0.5f - 0.1f;
        float x = s * (wb + 0.006f), x2 = s * (wr + 0.006f);
        b_quad(b, v3(x, hb, zm - 0.07f), v3(x, hb, zm + 0.07f), v3(x2, hr, zm + 0.07f), v3(x2, hr, zm - 0.07f), col_scale(col, 0.75f));
        /* rétroviseurs */
        b_box(b, v3(s * (W + 0.08f), belt + 0.06f, zf - 0.18f), v3(0.11f, 0.07f, 0.08f), 0, col);
    }
    }

    /* bandes de course */
    if (c->stripe && !lv) {
        uint32_t sc = (c->style == 4) ? RGB(235, 40, 45) : RGB(240, 240, 245);
        for (int s = -1; s <= 1; s += 2) {
            float x0 = s * 0.09f, x1 = s * 0.27f;
            for (int i = 3; i < 5; i++)
                b_quad(b, v3(x0, st[i].h + 0.012f, st[i].z), v3(x1, st[i].h + 0.012f, st[i].z), v3(x1, st[i + 1].h + 0.012f, st[i + 1].z), v3(x0, st[i + 1].h + 0.012f, st[i + 1].z), sc);
            b_quad(b, v3(x0, hr + 0.012f, zrr), v3(x1, hr + 0.012f, zrr), v3(x1, hr + 0.012f, zrf), v3(x0, hr + 0.012f, zrf), sc);
            for (int i = 0; i < 2; i++) {
                float za = st[i].z, zb = st[i + 1].z < zr ? st[i + 1].z : zr;
                if (zb > za) b_quad(b, v3(x0, st[i].h + 0.012f, za), v3(x1, st[i].h + 0.012f, za), v3(x1, body_h_at(st, 6, zb) + 0.012f, zb), v3(x0, body_h_at(st, 6, zb) + 0.012f, zb), sc);
            }
        }
    }

    /* portières (et disque de course sur les voitures de compétition) */
       /* portières (et disque de course sur les voitures de compétition) */
    float zd0_ = 0, zd1_ = 0;
    {
        TexRect td = tex_flipv(tex_rect(TX_DOOR)), tro = tex_flipv(tex_rect(TX_ROUNDEL));
        float zd0 = zf - 0.03f * L, zd1 = zf - 0.31f * L; zd0_ = zd0; zd1_ = zd1;
        float dy0 = 0.44f, dy1 = belt * 0.76f, xx = W * 0.97f + 0.026f;
        for (int s = -1; s <= 1; s += 2) {
            float x = s * xx;
            b_quad_uv(b, v3(x, dy0, zd0), v3(x, dy0, zd1), v3(x, dy1, zd1), v3(x, dy1, zd0), td, WHITE);
            if (c->style == 2 || c->style == 4 || lv) {
                float zm = (zd0 + zd1) * 0.5f + 0.12f, ym = (dy0 + dy1) * 0.5f, rr2 = 0.15f, x2 = x + s * 0.016f;
                b_quad_uv(b, v3(x2, ym - rr2, zm + rr2), v3(x2, ym - rr2, zm - rr2), v3(x2, ym + rr2, zm - rr2), v3(x2, ym + rr2, zm + rr2), tro, WHITE);
                side_number(b, s, x + s * 0.032f, zm, ym, lv ? lv->num : 7, rr2 * 1.25f, RGB(20, 20, 26));
            }
        }
    }
 
    if (lv) {
        /* bandes, sponsors et numéro de capot */
        uint32_t c1 = lv->c1, c2 = lv->c2, white = RGB(245, 245, 248);
        float zA = -0.43f * L, zB = 0.43f * L;
        switch (lv->pat) {
        case P_CENTER:
            top_stripe(b, st, zr, zrr, zrf, hr, 0.07f, 0.27f, c1);
            top_stripe(b, st, zr, zrr, zrf, hr, 0.31f, 0.35f, c2);
            break;
        case P_SIDE:
            flank_band(b, st, 6, zA, zB, 0.50f, 0.60f, c1);
            flank_band(b, st, 6, zA, zB, 0.43f, 0.46f, c2);
            top_stripe(b, st, zr, zrr, zrf, hr, 0.0f, 0.06f, c1);
            break;
        case P_ROCKER:
            flank_band(b, st, 6, zA, zB, 0.27f, 0.42f, c1);
            flank_band(b, st, 6, zA, zB, 0.44f, 0.465f, c2);
            top_stripe(b, st, zr, zrr, zrf, hr, 0.0f, 0.10f, c1);
            break;
        case P_DIAG: {
            /* deux bandes obliques sur chaque flanc */
            for (int k = 0; k < 2; k++) {
                float z0 = -0.30f * L + k * 0.20f * L, zw = 0.10f * L;
                for (int s = -1; s <= 1; s += 2) {
                    float xa = s * (body_w_at(st, 6, z0) + 0.012f), xb = s * (body_w_at(st, 6, z0 + zw) + 0.012f);
                    float ytop = body_h_at(st, 6, z0 + 0.12f * L) * 0.76f;
                    b_quad(b, v3(xa, 0.36f, z0), v3(xb, 0.36f, z0 + zw), v3(s * (body_w_at(st, 6, z0 + 0.16f * L + zw) + 0.012f), ytop, z0 + 0.16f * L + zw),
                           v3(s * (body_w_at(st, 6, z0 + 0.16f * L) + 0.012f), ytop, z0 + 0.16f * L), k ? c2 : c1);
                }
            }
            top_stripe(b, st, zr, zrr, zrf, hr, 0.0f, 0.07f, c1);
            break;
        }
        case P_CHECK:
            for (int r = 0; r < 2; r++)
                for (int i = 0; i < 18; i++) {
                    float z0 = zA + (zB - zA) * i / 18.0f, z1 = zA + (zB - zA) * (i + 1) / 18.0f;
                    flank_band(b, st, 6, z0, z1, 0.45f + r * 0.065f, 0.45f + (r + 1) * 0.065f, ((i + r) & 1) ? c1 : white);
                }
            top_stripe(b, st, zr, zrr, zrf, hr, 0.0f, 0.06f, c1);
            break;
        case P_ROOF:
            top_stripe(b, st, zr, zrr, zrf, hr, 0.0f, 0.70f * W, c1);
            top_stripe(b, st, zr, zrr, zrf, hr, 0.0f, 0.05f, c2);
            flank_band(b, st, 6, zA, zB, 0.44f, 0.47f, c1);
            break;
        case P_OFFSET:
            top_stripe(b, st, zr, zrr, zrf, hr, 0.04f, 0.36f, c1);
            top_stripe(b, st, zr, zrr, zrf, hr, 0.39f, 0.43f, c2);
            flank_band(b, st, 6, zA, zB, 0.47f, 0.55f, c1);
            break;
        default: break;
        }
        /* sponsors sur les bas de caisse, devant et derrière */
        float xs = W * 0.97f + 0.012f, zm = (zd0_ + zd1_) * 0.5f + 0.12f;
        for (int s = -1; s <= 1; s += 2) {
            float x = s * (body_w_at(st, 6, 0) + 0.016f);
            side_img(b, s, x, zm + 0.52f, -0.30f, 0.60f, 0.265f, 0.265f + 0.15f, tex_sponsor(lv->sp1), WHITE);
            side_img(b, s, x, zm - 0.52f, -0.30f, 0.60f, 0.265f, 0.265f + 0.15f, tex_sponsor(lv->sp2), WHITE);
        }
        (void)xs;
        /* numéro sur le capot */
        {
            float zc = (st[3].z + st[4].z) * 0.5f;
            top_img(b, st, 0, zc, 0.20f, 0.20f, tex_rect(TX_ROUNDEL), WHITE);
            top_number(b, st, zc, lv->num, 0.26f, RGB(20, 20, 26));
        }
    }

    /* phares, calandre, feux */
    float zn = st[5].z + 0.012f, zb = st[0].z - 0.012f;
    for (int s = -1; s <= 1; s += 2) {
        if (c->style == 5) {   /* grands phares ronds */
            float cx = s * W * 0.60f, cy = nose * 0.70f, rr = 0.15f;
            TexRect th = tex_rect(TX_HEAD);
            float uc = (th.u0 + th.u1) * 0.5f, vc = (th.v0 + th.v1) * 0.5f, hu = (th.u1 - th.u0) * 0.5f, hv = (th.v1 - th.v0) * 0.5f;
            for (int i = 0; i < 8; i++) {
                float a0 = i * PI_F / 4, a1 = (i + 1) * PI_F / 4;
                b_tri_uv(b, v3(cx, cy, zn), v3(cx + cosf(a0) * rr, cy + sinf(a0) * rr * 1.1f, zn), v3(cx + cosf(a1) * rr, cy + sinf(a1) * rr * 1.1f, zn),
                         uc, vc, uc + cosf(a0) * hu, vc - sinf(a0) * hv, uc + cosf(a1) * hu, vc - sinf(a1) * hv, WHITE);
            }
        } else if (c->style == 6) {   /* phares escamotables relevés */
            b_box(b, v3(s * W * 0.62f, nose * 0.98f, zn - 0.30f), v3(0.14f, 0.06f, 0.12f), 0, col);
            front_rect_uv(b, s * W * 0.50f, s * W * 0.74f, nose * 0.90f, nose * 1.04f, zn - 0.17f, TX_HEAD, 0);
        } else
        front_rect_uv(b, s * W * 0.40f, s * W * 0.70f, nose * 0.60f, nose * 0.78f, zn, TX_HEAD, 0);
        front_rect_uv(b, s * W * 0.42f, s * W * 0.82f, belt * 0.66f, belt * 0.80f, zb, TX_TAIL, 1);
        front_rect(b, s * 0.28f, s * 0.46f, 0.26f, 0.34f, zb, RGB(90, 90, 100));
    }
    front_rect_uv(b, -W * 0.34f, W * 0.34f, 0.30f, nose * 0.56f, zn, TX_GRILLE, 0);
    front_rect_uv(b, -0.24f, 0.24f, belt * 0.45f, belt * 0.60f, zb - 0.003f, TX_PLATE, 1);
    if (!c->electric)                                                      /* échappements */
        for (int s = -1; s <= 1; s += 2) b_box(b, v3(s * W * 0.58f, 0.28f, zb - 0.06f), v3(0.05f, 0.05f, 0.08f), 0, RGB(110, 113, 122));
    front_rect(b, -W * 0.92f, W * 0.92f, 0.22f, 0.36f, zb - 0.002f, trim);

    /* aileron */
    if (c->wing > 0.01f) {
        float wy = belt + c->wing * 0.85f, wz = -0.45f * L;
        uint32_t wc = (c->style >= 3) ? trim : col;
        for (int s = -1; s <= 1; s += 2) b_box(b, v3(s * W * 0.55f, (belt + wy) / 2, wz), v3(0.04f, (wy - belt) / 2 + 0.02f, 0.07f), 0, trim);
        b_box(b, v3(0, wy, wz), v3(W * (c->style == 4 ? 1.0f : 0.88f), 0.035f, 0.2f), 0, wc);
        if (c->style == 4) for (int s = -1; s <= 1; s += 2) b_box(b, v3(s * W, wy - 0.05f, wz), v3(0.025f, 0.17f, 0.26f), 0, col);
    }
    if (c->style == 2) { /* rallye : rampe de phares et prise d'air */
        b_box(b, v3(0, hr + 0.07f, zrr + 0.25f), v3(0.22f, 0.06f, 0.2f), 0, trim);
        for (int i = -1; i <= 1; i += 2) b_box(b, v3(i * 0.28f, nose + 0.14f, 0.43f * L), v3(0.12f, 0.1f, 0.07f), 0, RGB(255, 240, 160));
    }
    if (c->style == 3) /* entrées d'air latérales */
        for (int s = -1; s <= 1; s += 2) {
            float x = s * (W + 0.012f);
            b_quad(b, v3(x, 0.40f, -0.20f * L), v3(x, 0.40f, -0.05f * L), v3(x, 0.60f, -0.02f * L), v3(x, 0.58f, -0.18f * L), trim);
        }
    if (c->style == 4) { /* prototype : ailes et dérive */
        for (int s = -1; s <= 1; s += 2) {
            b_box(b, v3(s * W * 0.74f, 0.64f, 0.31f * L), v3(0.23f, 0.10f, 0.52f), 0, col);
            b_box(b, v3(s * W * 0.74f, 0.66f, -0.31f * L), v3(0.23f, 0.10f, 0.52f), 0, col);
        }
        b_quad(b, v3(0, hr, zrr), v3(0, hr + 0.15f, zrr - 0.2f), v3(0, 1.1f, -0.43f * L), v3(0, belt, -0.43f * L), RGB(235, 40, 45));
    }
    /* passages de roue */
    float wzp = L * 0.31f;
    for (int s = -1; s <= 1; s += 2)
        for (int a = -1; a <= 1; a += 2) {
            float x = s * (W + 0.008f), zc = a * wzp, r = c->wheel_r + 0.07f, cy = c->wheel_r;
            for (int i = 0; i < 6; i++) {
                float t0 = i * PI_F / 6, t1 = (i + 1) * PI_F / 6;
                b_tri(b, v3(x, cy, zc), v3(x, cy + sinf(t0) * r, zc + cosf(t0) * r), v3(x, cy + sinf(t1) * r, zc + cosf(t1) * r), trim);
            }
        }
}


/* face texturée d'une roue : éventail de triangles dont la texture (pneu + jante + rayons) est un disque */
static void wheel_face(Builder *b, float x, float r, int n, float phase)
{
    TexRect t = tex_rect(TX_WHEEL);
    float uc = (t.u0 + t.u1) * 0.5f, vc = (t.v0 + t.v1) * 0.5f, hu = (t.u1 - t.u0) * 0.5f, hv = (t.v1 - t.v0) * 0.5f;
    for (int i = 0; i < n; i++) {
        float a = phase + i * 2 * PI_F / n, c = phase + (i + 1) * 2 * PI_F / n;
        b_tri_uv(b, v3(x, 0, 0), v3(x, sinf(a) * r, cosf(a) * r), v3(x, sinf(c) * r, cosf(c) * r),
                 uc, vc, uc + cosf(a) * hu, vc - sinf(a) * hv, uc + cosf(c) * hu, vc - sinf(c) * hv, WHITE);
    }
}

/* roue posée dans le maillage du corps (essieux supplémentaires du camion) */
static void wheel_at(Builder *b, float r, float ox, float oy, float oz, int side)
{
    int n = 8;
    float hw = 0.13f;
    uint32_t tyre = RGB(28, 28, 32);
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI_F / n, c = (i + 1) * 2 * PI_F / n;
        V3 a0 = v3(ox - hw, oy + sinf(a) * r, oz + cosf(a) * r), a1 = v3(ox + hw, oy + sinf(a) * r, oz + cosf(a) * r);
        V3 c0 = v3(ox - hw, oy + sinf(c) * r, oz + cosf(c) * r), c1 = v3(ox + hw, oy + sinf(c) * r, oz + cosf(c) * r);
        b_quad(b, a0, a1, c1, c0, (i & 1) ? tyre : col_scale(tyre, 1.35f));
    }
    TexRect t = tex_rect(TX_WHEEL);
    float xo = ox + side * (hw + 0.008f), uc = (t.u0 + t.u1) * 0.5f, vc = (t.v0 + t.v1) * 0.5f, hu = (t.u1 - t.u0) * 0.5f, hv = (t.v1 - t.v0) * 0.5f;
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI_F / n, c = (i + 1) * 2 * PI_F / n;
        b_tri_uv(b, v3(xo, oy, oz), v3(xo, oy + sinf(a) * r, oz + cosf(a) * r), v3(xo, oy + sinf(c) * r, oz + cosf(c) * r),
                 uc, vc, uc + cosf(a) * hu, vc - sinf(a) * hv, uc + cosf(c) * hu, vc - sinf(c) * hv, WHITE);
    }
}

static void shadow(Builder *b, float W, float L)
{
    b_quad(b, v3(-W * 1.1f, 0.025f, -L * 0.54f), v3(W * 1.1f, 0.025f, -L * 0.54f), v3(W * 1.1f, 0.025f, L * 0.54f), v3(-W * 1.1f, 0.025f, L * 0.54f), RGBA(0, 0, 0, 110));
}

static void build_van(Builder *b, const CarModel *c, uint32_t col)
{
    float L = c->len, W = c->half_w;
    uint32_t glass = RGB(35, 55, 80), glass2 = RGB(60, 90, 125), trim = RGB(18, 18, 22), white = col_scale(col, 0.97f);
    V3 in = v3(0, 1.2f, 0);
    shadow(b, W, L);
    b_box(b, v3(0, 0.62f, 0), v3(W, 0.38f, L * 0.5f), 0, col_scale(col, 0.62f));                       /* bas de caisse */
    b_box(b, v3(0, 1.70f, -0.20f * L), v3(W * 0.99f, 0.66f, 0.30f * L), 0, white);                    /* caisse */
    b_box(b, v3(0, 1.38f, 0.17f * L), v3(W * 0.99f, 0.38f, 0.13f * L), 0, col);                       /* cabine basse */
    float zf = 0.30f * L, zr = 0.04f * L;
    b_quad_lit_uv(b, v3(-W * 0.9f, 2.18f, zr + 0.10f), v3(W * 0.9f, 2.18f, zr + 0.10f), v3(W * 0.9f, 1.62f, zf), v3(-W * 0.9f, 1.62f, zf), tex_rect(TX_GLASS), WHITE, in);
    b_quad_lit(b, v3(-W * 0.99f, 2.20f, zr + 0.02f), v3(W * 0.99f, 2.20f, zr + 0.02f), v3(W * 0.99f, 2.20f, zf - 0.30f), v3(-W * 0.99f, 2.20f, zf - 0.30f), col, in);
    for (int s = -1; s <= 1; s += 2) {
        float x = s * (W * 0.99f + 0.01f);
        b_quad_uv(b, v3(x, 1.66f, zr + 0.10f), v3(x, 1.66f, zf - 0.08f), v3(x, 2.10f, zf - 0.34f), v3(x, 2.10f, zr + 0.10f), tex_flipv(tex_rect(TX_GLASS_SIDE)), WHITE);
        b_box(b, v3(s * (W + 0.10f), 1.85f, zf - 0.10f), v3(0.10f, 0.14f, 0.05f), 0, trim);        /* rétroviseurs */
    }
    b_box(b, v3(0, 1.0f, 0.43f * L), v3(W * 0.98f, 0.30f, 0.07f * L), 0, col);                         /* capot */
    float zn = 0.5f * L + 0.012f, zb = -0.5f * L - 0.012f;
    for (int s = -1; s <= 1; s += 2) {
        front_rect_uv(b, s * W * 0.45f, s * W * 0.85f, 0.92f, 1.08f, zn, TX_HEAD, 0);
        front_rect_uv(b, s * W * 0.80f, s * W * 0.97f, 1.05f, 1.40f, zb, TX_TAIL, 1);
    }
    front_rect_uv(b, -W * 0.38f, W * 0.38f, 0.62f, 0.92f, zn, TX_GRILLE, 0);
    front_rect(b, -W * 0.98f, W * 0.98f, 0.30f, 0.50f, zn, trim);
    front_rect(b, -W * 0.98f, W * 0.98f, 0.30f, 0.50f, zb, trim);
    front_rect_uv(b, -0.25f, 0.25f, 0.62f, 0.76f, zb - 0.003f, TX_PLATE, 1);
    b_quad(b, v3(0, 1.0f, zb), v3(0, 1.0f, zb), v3(0, 2.3f, zb), v3(0, 2.3f, zb), trim);
    for (int s = -1; s <= 1; s += 2) {                                                                 /* bandeau latéral */
        float x = s * (W * 0.99f + 0.012f);
        b_quad(b, v3(x, 1.25f, -0.50f * L), v3(x, 1.25f, 0.02f * L), v3(x, 1.50f, 0.02f * L), v3(x, 1.50f, -0.50f * L), col_scale(RGB(30, 90, 190), 1.0f));
    }
}

static void build_truck(Builder *b, const CarModel *c, uint32_t col)
{
    float L = c->len, W = c->half_w;
    uint32_t glass2 = RGB(60, 90, 125), trim = RGB(18, 18, 22), cabc = RGB(220, 120, 25), tarp = RGB(228, 230, 236);
    (void)col;
    V3 in = v3(0, 2.0f, 0);
    shadow(b, W, L);
    b_box(b, v3(0, 0.78f, 0), v3(W * 0.62f, 0.14f, L * 0.49f), 0, RGB(50, 50, 56));                    /* châssis */
    float zt = 0.25f * L;                                                                              /* remorque */
    b_box(b, v3(0, 2.65f, (zt - 0.5f * L) * 0.5f), v3(W, 1.5f, (zt + 0.5f * L) * 0.5f), 0, tarp);
    b_quad(b, v3(-W, 4.17f, -0.5f * L), v3(W, 4.17f, -0.5f * L), v3(W, 4.17f, zt), v3(-W, 4.17f, zt), col_scale(tarp, 0.92f));
    for (int s = -1; s <= 1; s += 2) {
        float x = s * (W + 0.012f);
        b_quad(b, v3(x, 1.7f, -0.5f * L), v3(x, 1.7f, zt), v3(x, 2.3f, zt), v3(x, 2.3f, -0.5f * L), RGB(30, 90, 190));
        b_quad(b, v3(x, 2.4f, -0.5f * L), v3(x, 2.4f, zt), v3(x, 2.55f, zt), v3(x, 2.55f, -0.5f * L), RGB(220, 40, 45));
        b_box(b, v3(s * (W * 0.9f), 1.0f, -0.2f * L), v3(0.12f, 0.12f, 0.4f), 0, trim);
    }
    float zc0 = 0.29f * L, zc1 = 0.5f * L;                                                              /* cabine */
    b_box(b, v3(0, 1.85f, (zc0 + zc1) * 0.5f), v3(W * 0.98f, 1.15f, (zc1 - zc0) * 0.5f), 0, cabc);
    b_box(b, v3(0, 3.20f, (zc0 + zc1) * 0.5f - 0.2f), v3(W * 0.95f, 0.12f, (zc1 - zc0) * 0.5f - 0.35f), 0, col_scale(cabc, 0.85f));
    b_quad_lit_uv(b, v3(-W * 0.88f, 2.95f, zc1 - 0.02f), v3(W * 0.88f, 2.95f, zc1 - 0.02f), v3(W * 0.88f, 2.05f, zc1 + 0.02f), v3(-W * 0.88f, 2.05f, zc1 + 0.02f), tex_rect(TX_GLASS), WHITE, in);
    for (int s = -1; s <= 1; s += 2) {
        float x = s * (W * 0.98f + 0.01f);
        b_quad_uv(b, v3(x, 2.05f, zc0 + 0.35f), v3(x, 2.05f, zc1 - 0.35f), v3(x, 2.95f, zc1 - 0.35f), v3(x, 2.95f, zc0 + 0.35f), tex_flipv(tex_rect(TX_GLASS_SIDE)), WHITE);
        b_box(b, v3(s * (W + 0.18f), 2.6f, zc1 - 0.45f), v3(0.08f, 0.30f, 0.07f), 0, trim);            /* rétroviseurs */
        front_rect_uv(b, s * W * 0.45f, s * W * 0.9f, 1.05f, 1.30f, zc1 + 0.03f, TX_HEAD, 0);
        b_box(b, v3(s * (W * 0.95f), 1.5f, zc0 - 0.12f), v3(0.20f, 0.30f, 0.30f), 0, RGB(170, 175, 185));  /* réservoirs */
        wheel_at(b, c->wheel_r, s * (W - 0.05f), c->wheel_r, -0.5f * L + 1.2f, s);                      /* essieu supplémentaire */
    }
    front_rect_uv(b, -W * 0.5f, W * 0.5f, 0.85f, 1.60f, zc1 + 0.03f, TX_GRILLE, 0);
    front_rect(b, -W * 0.98f, W * 0.98f, 0.40f, 0.62f, zc1 + 0.03f, trim);
    b_box(b, v3(W - 0.30f, 3.7f, zc0 + 0.2f), v3(0.05f, 0.5f, 0.05f), 0, RGB(170, 175, 185));          /* cheminée */
    for (int s = -1; s <= 1; s += 2) front_rect_uv(b, s * W * 0.75f, s * W * 0.95f, 0.95f, 1.25f, -0.5f * L - 0.012f, TX_TAIL, 1);
    front_rect(b, -W * 0.98f, W * 0.98f, 0.62f, 0.82f, -0.5f * L - 0.012f, trim);
}

static void build_wheel(Builder *b, float r)
{
    int n = 12;
    float hw = 0.13f;
    uint32_t tyre = RGB(28, 28, 32);
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI_F / n, c = (i + 1) * 2 * PI_F / n;
        V3 a0 = v3(-hw, sinf(a) * r, cosf(a) * r), a1 = v3(hw, sinf(a) * r, cosf(a) * r);
        V3 c0 = v3(-hw, sinf(c) * r, cosf(c) * r), c1 = v3(hw, sinf(c) * r, cosf(c) * r);
        b_quad(b, a0, a1, c1, c0, (i & 1) ? tyre : col_scale(tyre, 1.35f));
        b_tri(b, v3(-hw, 0, 0), a0, c0, tyre);
    }
    wheel_face(b, hw + 0.006f, r, n, 0);
}

void car_gfx_build(CarGfx *g, int model, int paint)
{
    const CarModel *c = &car_models[model];
    car_gfx_free(g);
    Builder b;
    b_init(&b);
    build_body(&b, model, look_color(paint), paint);
    g->body = b_mesh(&b); g->nbody = b.count;
    b_free(&b);
    build_wheel(&b, c->wheel_r);
    g->wheel = b_mesh(&b); g->nwheel = b.count;
    b_free(&b);
    g->wx = c->half_w - 0.05f; g->wz = c->len * (c->wbase > 0 ? c->wbase : 0.31f); g->wr = c->wheel_r;
}

void car_gfx_free(CarGfx *g)
{
    if (g->body) p_mesh_free(g->body);
    if (g->wheel) p_mesh_free(g->wheel);
    memset(g, 0, sizeof *g);
}
