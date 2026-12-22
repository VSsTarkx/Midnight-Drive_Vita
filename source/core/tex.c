#include <math.h>
#include <string.h>
#include "tex.h"
#include "font_data.h"

#define AW 128
#define AH 256
#define TS 32
static uint8_t atlas[AW * AH * 4];

static unsigned rngs = 12345u;
static int rnd(int n) { rngs = rngs * 1664525u + 1013904223u; return (int)((rngs >> 8) % (unsigned)n); }

static int clampi(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

static void put(int tile, int x, int y, int r, int g, int b, int a)
{
    if (x < 0 || y < 0 || x >= TS || y >= TS) return;
    int px = (tile % 4) * TS + x, py = (tile / 4) * TS + y;
    uint8_t *p = &atlas[(py * AW + px) * 4];
    p[0] = (uint8_t)clampi(r); p[1] = (uint8_t)clampi(g); p[2] = (uint8_t)clampi(b); p[3] = (uint8_t)clampi(a);
}

static void get(int tile, int x, int y, int *c)
{
    int px = (tile % 4) * TS + x, py = (tile / 4) * TS + y;
    const uint8_t *p = &atlas[(py * AW + px) * 4];
    for (int i = 0; i < 4; i++) c[i] = p[i];
}

static void fill(int tile, int x0, int y0, int x1, int y1, int r, int g, int b, int a)
{
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) put(tile, x, y, r, g, b, a);
}

static void frame(int tile, int x0, int y0, int x1, int y1, int r, int g, int b, int a)
{
    for (int x = x0; x <= x1; x++) { put(tile, x, y0, r, g, b, a); put(tile, x, y1, r, g, b, a); }
    for (int y = y0; y <= y1; y++) { put(tile, x0, y, r, g, b, a); put(tile, x1, y, r, g, b, a); }
}

static void noise(int tile, int amount)
{
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        int c[4]; get(tile, x, y, c);
        if (c[3] < 8) continue;
        int d = rnd(2 * amount + 1) - amount;
        put(tile, x, y, c[0] + d, c[1] + d, c[2] + d, c[3]);
    }
}

/* petite police 3x5 pour la plaque et les numéros */
static const char *glyph(char ch)
{
    switch (ch) {
    case 'G': return "111100101101111"; case 'T': return "111010010010010"; case 'D': return "110101101101110";
    case 'S': return "111100111001111"; case '3': return "111001011001111"; case '7': return "111001010100100";
    case '0': return "111101101101111"; case '1': return "010110010010111"; case '4': return "101101111001001";
    default: return "000000000000000";
    }
}

static void text(int tile, int x, int y, int sx, int sy, const char *s, int r, int g, int b)
{
    for (; *s; s++, x += 3 * sx + sx) {
        const char *gl = glyph(*s);
        for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++)
            if (gl[j * 3 + i] == '1') fill(tile, x + i * sx, y + j * sy, x + (i + 1) * sx - 1, y + (j + 1) * sy - 1, r, g, b, 255);
    }
}

static void make_white(void) { fill(TX_WHITE, 0, 0, TS - 1, TS - 1, 255, 255, 255, 255); }

static void make_glass(void)
{
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        float t = y / (float)(TS - 1);
        int r = (int)(104 - 74 * t), g = (int)(146 - 96 * t), b = (int)(184 - 108 * t);
        int d = (x + 2 * y) % 32;                       /* reflets en diagonale */
        if (d > 8 && d < 13) { r += 38; g += 38; b += 34; }
        if (d > 17 && d < 19) { r += 20; g += 20; b += 18; }
        put(TX_GLASS, x, y, r, g, b, 255);
    }
    frame(TX_GLASS, 0, 0, TS - 1, TS - 1, 10, 12, 16, 255);
    frame(TX_GLASS, 1, 1, TS - 2, TS - 2, 24, 30, 40, 255);
    noise(TX_GLASS, 3);
}

static void make_glass_side(void)
{
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        float t = y / (float)(TS - 1);
        int r = (int)(96 - 70 * t), g = (int)(136 - 92 * t), b = (int)(176 - 104 * t);
        int d = (x * 2 + y) % 40;
        if (d > 10 && d < 15) { r += 34; g += 34; b += 30; }
        put(TX_GLASS_SIDE, x, y, r, g, b, 255);
    }
    fill(TX_GLASS_SIDE, 14, 0, 17, TS - 1, 16, 18, 24, 255);   /* montant central */
    frame(TX_GLASS_SIDE, 0, 0, TS - 1, TS - 1, 10, 12, 16, 255);
    fill(TX_GLASS_SIDE, 0, TS - 3, TS - 1, TS - 1, 12, 14, 18, 255);
    noise(TX_GLASS_SIDE, 3);
}

static void make_head(void)
{
    fill(TX_HEAD, 0, 0, TS - 1, TS - 1, 38, 38, 44, 255);
    for (int y = 3; y < TS - 3; y++) for (int x = 3; x < TS - 3; x++) {
        float dx = (x - 15.5f) / 12.5f, dy = (y - 15.5f) / 12.5f, d = sqrtf(dx * dx + dy * dy);
        if (d > 1.0f) continue;
        int r = 255, g = 252, b = 218;
        if (d > 0.85f) { r = 190; g = 190; b = 196; }                    /* chrome */
        else if (((int)(d * 7)) & 1) { r = 255; g = 236; b = 170; }     /* anneaux de réflecteur */
        if (d < 0.3f) { r = 255; g = 255; b = 255; }
        put(TX_HEAD, x, y, r, g, b, 255);
    }
    frame(TX_HEAD, 0, 0, TS - 1, TS - 1, 14, 14, 18, 255);
}

static void make_tail(void)
{
    fill(TX_TAIL, 0, 0, TS - 1, TS - 1, 214, 24, 28, 255);
    fill(TX_TAIL, 2, 2, TS - 3, 10, 168, 12, 18, 255);
    fill(TX_TAIL, 2, 21, TS - 3, TS - 3, 255, 150, 26, 255);
    fill(TX_TAIL, 2, 14, 12, 18, 235, 235, 235, 255);                   /* feu de recul */
    for (int x = 4; x < TS - 3; x += 4) fill(TX_TAIL, x, 2, x, TS - 3, 120, 8, 12, 255);
    frame(TX_TAIL, 0, 0, TS - 1, TS - 1, 14, 10, 12, 255);
    noise(TX_TAIL, 4);
}

static void make_grille(void)
{
    fill(TX_GRILLE, 0, 0, TS - 1, TS - 1, 14, 14, 18, 255);
    for (int y = 3; y < TS - 3; y += 4) fill(TX_GRILLE, 2, y, TS - 3, y + 1, 112, 116, 126, 255);
    for (int y = 3; y < TS - 3; y++) for (int x = 3; x < TS - 3; x++) {
        float dx = x - 15.5f, dy = y - 15.5f;
        if (dx * dx + dy * dy < 20) put(TX_GRILLE, x, y, 205, 210, 220, 255);
        if (dx * dx + dy * dy < 7) put(TX_GRILLE, x, y, 60, 64, 76, 255);
    }
    frame(TX_GRILLE, 0, 0, TS - 1, TS - 1, 150, 154, 164, 255);
}
static const Glyph *find_glyph(int font, int cp);
static void blit_glyph(const Glyph *gl, int x0, int y0, int x1, int y1, int ox, int oy, float sx, float sy, int r, int g, int b);
static void rect_px(int x0, int y0, int x1, int y1, int r, int g, int b, int a);

static void make_plate(void)
{
    /* Placa em alta resolucao (128x32) na faixa livre y = 96..127 do atlas */
    rect_px(0, 96, 127, 127, 238, 238, 232, 255);
    rect_px(0, 96, 12, 127, 30, 64, 170, 255);       /* tarja azul lateral */
    rect_px(0, 96, 127, 97, 40, 40, 46, 255);         /* borda superior */
    rect_px(0, 126, 127, 127, 40, 40, 46, 255);       /* borda inferior */
    rect_px(0, 96, 1, 127, 40, 40, 46, 255);          /* borda esquerda */
    rect_px(126, 96, 127, 127, 40, 40, 46, 255);      /* borda direita */

    const char *label = "VSM GAMMER";
    float w = 0;
    for (const char *c = label; *c; c++) {
        const Glyph *gl = find_glyph(1, *c);
        w += gl ? gl->adv : 8;
    }
    float sx = 104.0f / w;
    if (sx > 1.25f) sx = 1.25f;
    float x = 15.0f + (108.0f - w * sx) * 0.5f;
    for (const char *c = label; *c; c++) {
        const Glyph *gl = find_glyph(1, *c);
        if (!gl) { x += 8 * sx; continue; }
        int gh = gl->h > 24 ? 24 : gl->h;
        blit_glyph(gl, 0, 0, gl->w, gh, (int)(x + gl->left * sx), 102, sx, 1.35f, 20, 20, 26);
        x += gl->adv * sx;
    }
}

static void make_wheel(void)
{
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        float dx = x - 15.5f, dy = y - 15.5f, d = sqrtf(dx * dx + dy * dy), a = atan2f(dy, dx);
        int r = 24, g = 24, b = 28;
        if (d > 13.4f) { r = 20; g = 20; b = 24; }
        else if (d > 12.2f) { r = 58; g = 58; b = 64; }               /* flanc du pneu */
        else if (d > 11.0f) { r = 214; g = 218; b = 226; }            /* bord de jante */
        else if (d > 4.5f) {
            float s = fmodf(a + 3.14159f + 0.3f, 6.28318f / 5.0f) / (6.28318f / 5.0f);   /* 5 rayons */
            int spoke = s < 0.36f || d < 6.5f;
            if (spoke) { r = 198; g = 202; b = 212; if (s > 0.1f && s < 0.2f) { r = 235; g = 238; b = 244; } }
            else { r = 44; g = 46; b = 54; }
        } else if (d > 1.8f) { r = 150; g = 154; b = 166; }
        else { r = 52; g = 54; b = 62; }
        put(TX_WHEEL, x, y, r, g, b, 255);
    }
}

static void make_door(void)
{
    fill(TX_DOOR, 0, 0, TS - 1, TS - 1, 0, 0, 0, 0);
    frame(TX_DOOR, 1, 2, TS - 3, TS - 3, 0, 0, 0, 120);
    fill(TX_DOOR, 1, 2, TS - 3, 2, 0, 0, 0, 90);
    fill(TX_DOOR, 21, 7, 28, 8, 205, 210, 220, 235);                   /* poignée */
    fill(TX_DOOR, 21, 9, 28, 9, 0, 0, 0, 110);
}

static void make_roundel(void)
{
    fill(TX_ROUNDEL, 0, 0, TS - 1, TS - 1, 0, 0, 0, 0);
    for (int y = 0; y < TS; y++) for (int x = 0; x < TS; x++) {
        float dx = x - 15.5f, dy = y - 15.5f, d = sqrtf(dx * dx + dy * dy);
        if (d < 14.5f) put(TX_ROUNDEL, x, y, d > 12.5f ? 20 : 245, d > 12.5f ? 20 : 245, d > 12.5f ? 24 : 240, 255);
    }
}

static void make_sign(void)
{
    fill(TX_SIGN, 0, 0, TS - 1, TS - 1, 18, 112, 66, 255);
    frame(TX_SIGN, 1, 1, TS - 2, TS - 2, 240, 244, 240, 255);
    fill(TX_SIGN, 14, 14, 17, 28, 244, 248, 244, 255);                  /* flèche vers le haut */
    for (int i = 0; i < 9; i++) fill(TX_SIGN, 15 - i, 5 + i, 16 + i, 5 + i, 244, 248, 244, 255);
}


/* ---- décalques des livrées : chiffres blancs et autocollants de (faux) sponsors, dans la moitié basse de l'atlas ---- */
static const Glyph *find_glyph(int font, int cp)
{
    const Font *f = &fonts[font];
    for (int i = 0; i < f->count; i++) if (f->g[i].cp == cp) return &f->g[i];
    return NULL;
}

/* dessine le glyphe réduit (sx, sy) avec son coin haut-gauche en (ox, oy) ; r < 0 : blanc avec transparence, sinon peint dans la couleur donnée.
   (x0, y0, x1, y1) : partie du glyphe à reproduire (en pixels du glyphe). */
static void blit_glyph(const Glyph *gl, int x0, int y0, int x1, int y1, int ox, int oy, float sx, float sy, int r, int g, int b)
{
    int dw = (int)((x1 - x0) * sx + 0.999f), dh = (int)((y1 - y0) * sy + 0.999f);
    for (int y = 0; y < dh; y++) for (int x = 0; x < dw; x++) {
        float sum = 0, cnt = 0;
        int sx0 = x0 + (int)(x / sx), sx1 = x0 + (int)((x + 1) / sx + 0.999f), sy0 = y0 + (int)(y / sy), sy1 = y0 + (int)((y + 1) / sy + 0.999f);
        for (int yy = sy0; yy < sy1 && yy < y1; yy++) for (int xx = sx0; xx < sx1 && xx < x1; xx++) { sum += font_atlas[(gl->y + yy) * FONT_ATLAS_W + gl->x + xx]; cnt++; }
        if (cnt == 0) continue;
        float a = sum / (cnt * 255.0f);
        int px = ox + x, py = oy + y;
        if (px < 0 || py < 0 || px >= AW || py >= AH || a <= 0.02f) continue;
        uint8_t *q = &atlas[(py * AW + px) * 4];
        if (r < 0) {
            q[0] = q[1] = q[2] = 255; q[3] = (uint8_t)(a * 255);
        } else {
            q[0] = (uint8_t)(q[0] + (r - q[0]) * a); q[1] = (uint8_t)(q[1] + (g - q[1]) * a); q[2] = (uint8_t)(q[2] + (b - q[2]) * a); q[3] = 255;
        }
    }
}

/* partie visible d'un glyphe */
static void glyph_bbox(const Glyph *gl, int *x0, int *y0, int *x1, int *y1)
{
    *x0 = gl->w; *y0 = gl->h; *x1 = 0; *y1 = 0;
    for (int y = 0; y < gl->h; y++) for (int x = 0; x < gl->w; x++)
        if (font_atlas[(gl->y + y) * FONT_ATLAS_W + gl->x + x] > 40) {
            if (x < *x0) *x0 = x;
            if (y < *y0) *y0 = y;
            if (x + 1 > *x1) *x1 = x + 1;
            if (y + 1 > *y1) *y1 = y + 1;
        }
    if (*x1 <= *x0 || *y1 <= *y0) { *x0 = *y0 = 0; *x1 = gl->w; *y1 = gl->h; }
}

static void rect_px(int x0, int y0, int x1, int y1, int r, int g, int b, int a)
{
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        uint8_t *q = &atlas[(y * AW + x) * 4];
        q[0] = (uint8_t)r; q[1] = (uint8_t)g; q[2] = (uint8_t)b; q[3] = (uint8_t)a;
    }
}

static const struct { const char *name; int panel[3], text[3], accent[3]; } sponsors[NSPONSORS] = {
    { "NOVAFUEL", { 214, 28, 36 }, { 255, 255, 255 }, { 255, 220, 40 } },
    { "KAIROS", { 238, 238, 242 }, { 20, 24, 40 }, { 214, 28, 36 } },
    { "BLUEWAVE", { 20, 70, 180 }, { 255, 255, 255 }, { 255, 210, 30 } },
    { "MAKO TIRES", { 250, 206, 20 }, { 18, 18, 22 }, { 18, 18, 22 } },
    { "ZETA LUBE", { 18, 120, 64 }, { 255, 255, 255 }, { 255, 255, 255 } },
    { "ORBITEK", { 16, 18, 26 }, { 70, 220, 240 }, { 70, 220, 240 } },
    { "NIGHTOWL", { 96, 36, 150 }, { 255, 255, 255 }, { 255, 120, 220 } },
    { "STARDUST", { 255, 130, 24 }, { 20, 20, 26 }, { 20, 20, 26 } },
    { "AXIOM", { 242, 242, 246 }, { 200, 24, 36 }, { 20, 24, 40 } },
    { "VOLTRA", { 20, 34, 98 }, { 255, 255, 255 }, { 255, 224, 40 } },
};

static void make_decals(void)
{
    /* chiffres 0-9 : cellules de 16 x 24 (8 par ligne), blancs sur fond transparent, réduits à la partie visible */
    for (int d = 0; d < 10; d++) {
        int cx = (d % 8) * 16, cy = 128 + (d / 8) * 24;
        const Glyph *gl = find_glyph(2, '0' + d);
        if (!gl) continue;
        int x0, y0, x1, y1;
        glyph_bbox(gl, &x0, &y0, &x1, &y1);
        float sy = 22.0f / (y1 - y0), sx = 14.0f / (x1 - x0);
        if (sx > sy) sx = sy;
        int dw = (int)((x1 - x0) * sx + 0.999f);
        blit_glyph(gl, x0, y0, x1, y1, cx + (16 - dw) / 2, cy + 1, sx, sy, -1, 0, 0);
    }
    /* autocollants 64 x 16 : 2 par ligne, 5 lignes, de y = 176 à 255 */
    for (int k = 0; k < NSPONSORS; k++) {
        int cx = (k % 2) * 64, cy = 176 + (k / 2) * 16;
        const int *pn = sponsors[k].panel, *tx = sponsors[k].text, *ac = sponsors[k].accent;
        rect_px(cx, cy, cx + 63, cy + 15, pn[0], pn[1], pn[2], 255);
        rect_px(cx, cy, cx + 63, cy, ac[0], ac[1], ac[2], 255);               /* filets en haut et en bas */
        rect_px(cx, cy + 15, cx + 63, cy + 15, ac[0], ac[1], ac[2], 255);
        float w = 0;
        for (const char *c = sponsors[k].name; *c; c++) { const Glyph *gl = find_glyph(1, *c); w += gl ? gl->adv : 8; }
        float sx = 56.0f / w; if (sx > 0.95f) sx = 0.95f;
        float x = cx + (64 - w * sx) / 2;
        for (const char *c = sponsors[k].name; *c; c++) {
            const Glyph *gl = find_glyph(1, *c);
            if (!gl) { x += 8 * sx; continue; }
            int gh = gl->h > 15 ? 15 : gl->h;
            blit_glyph(gl, 0, 0, gl->w, gh, (int)(x + gl->left * sx), cy, sx, 1.0f, tx[0], tx[1], tx[2]);
            x += gl->adv * sx;
        }
    }
}

static void swizzle_and_send(void)
{
    /* la console attend l'image en tuiles 8x8 : voir p_tex_set dans main.c, qui s'en charge */
    p_tex_set(atlas, AW, AH);
}

void tex_init(void)
{
    memset(atlas, 0, sizeof atlas);
    make_white(); make_glass(); make_glass_side(); make_head(); make_tail(); make_grille(); make_plate();
    make_wheel(); make_door(); make_roundel(); make_sign(); make_decals();
    swizzle_and_send();
}

TexRect tex_rect(int id)
{
    float tx = (float)(id % 4), ty = (float)(id / 4);
    TexRect r;
    r.u0 = (tx * TS + 0.5f) / AW; r.u1 = ((tx + 1) * TS - 0.5f) / AW;
    r.v0 = (ty * TS + 0.5f) / AH; r.v1 = ((ty + 1) * TS - 0.5f) / AH;
    return r;
}

/* chiffre 0..9 (blanc sur transparent : se teinte avec la couleur des sommets) */
TexRect tex_digit(int d)
{
    if (d < 0 || d > 9) d = 0;
    float cx = (float)((d % 8) * 16), cy = (float)(128 + (d / 8) * 24);
    TexRect r = { (cx + 0.5f) / AW, (cy + 0.5f) / AH, (cx + 16 - 0.5f) / AW, (cy + 24 - 0.5f) / AH };
    return r;
}

/* autocollant de sponsor n° k (0..NSPONSORS-1), rapport 4:1 */
TexRect tex_sponsor(int k)
{
    if (k < 0 || k >= NSPONSORS) k = 0;
    float cx = (float)((k % 2) * 64), cy = (float)(176 + (k / 2) * 16);
    TexRect r = { (cx + 0.5f) / AW, (cy + 0.5f) / AH, (cx + 64 - 0.5f) / AW, (cy + 16 - 0.5f) / AH };
    return r;
}

const char *tex_sponsor_name(int k) { return k >= 0 && k < NSPONSORS ? sponsors[k].name : ""; }
