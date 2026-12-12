/* Dessin 2D (interface, textes) et construction de maillages 3D. */
#pragma once
#include "platform.h"
#include "font_data.h"
#include "tex.h"

#define RGB(r, g, b) ((uint32_t)(r) | ((uint32_t)(g) << 8) | ((uint32_t)(b) << 16) | 0xFF000000u)
#define RGBA(r, g, b, a) ((uint32_t)(r) | ((uint32_t)(g) << 8) | ((uint32_t)(b) << 16) | ((uint32_t)(a) << 24))
#define WHITE RGB(255, 255, 255)
#define BLACK RGB(0, 0, 0)
#define GREY  RGB(150, 155, 165)
#define DARK  RGB(22, 24, 32)
#define PANEL RGBA(14, 18, 30, 205)
#define ACCENT RGB(235, 40, 45)
#define GOLD  RGB(255, 205, 60)
#define GREEN RGB(70, 220, 110)
#define CYAN  RGB(80, 200, 255)

static inline uint32_t col_scale(uint32_t c, float s)
{
    int r = (int)((c & 255) * s), g = (int)(((c >> 8) & 255) * s), b = (int)(((c >> 16) & 255) * s);
    if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
    return RGBA(r, g, b, c >> 24);
}
static inline uint32_t col_mix(uint32_t a, uint32_t b, float t)
{
    int r[4];
    for (int i = 0; i < 4; i++) {
        int x = (a >> (i * 8)) & 255, y = (b >> (i * 8)) & 255;
        r[i] = (int)(x + (y - x) * t);
    }
    return RGBA(r[0], r[1], r[2], r[3]);
}

/* ---- 2D ---- */
void d2_begin(void);
void d2_flush(void);
void d2_img(int img, float x, float y, float w, float h, uint32_t tint);   /* image couleur (logo) */
void d2_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c);
void d2_quad4(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c);
void d2_rect(float x, float y, float w, float h, uint32_t c);
void d2_grad(float x, float y, float w, float h, uint32_t top, uint32_t bottom);
void d2_frame(float x, float y, float w, float h, uint32_t c);
void d2_line(float x0, float y0, float x1, float y1, float width, uint32_t c);
void d2_circle(float cx, float cy, float r, uint32_t c);
void d2_arc(float cx, float cy, float r0, float r1, float a0, float a1, uint32_t c);
enum { FS, FM, FB };
float d2_text_width(int font, const char *s);
void d2_text(float x, float y, int font, uint32_t c, const char *s);
/* texte agrandi, centré */
void d2_text_big(float cx, float y, int font, float k, uint32_t c, const char *s);
void d2_textc(float cx, float y, int font, uint32_t c, const char *s);
void d2_textr(float rx, float y, int font, uint32_t c, const char *s);
void d2_textf(float x, float y, int font, uint32_t c, const char *fmt, ...);

/* ---- construction de maillages ---- */
typedef struct { Vertex *v; int count, cap; } Builder;
void b_init(Builder *b);
void b_free(Builder *b);
void b_tri(Builder *b, V3 p0, V3 p1, V3 p2, uint32_t c);
void b_quad(Builder *b, V3 p0, V3 p1, V3 p2, V3 p3, uint32_t c);
/* quadrilatère éclairé : la teinte dépend de la normale orientée vers l'extérieur */
void b_quad_lit(Builder *b, V3 p0, V3 p1, V3 p2, V3 p3, uint32_t c, V3 inside);
void b_tri_lit(Builder *b, V3 p0, V3 p1, V3 p2, uint32_t c, V3 inside);
void b_box(Builder *b, V3 center, V3 half, float yaw, uint32_t c);
void b_cone(Builder *b, V3 base, float radius, float height, int sides, uint32_t c);
void b_prism(Builder *b, V3 base, float radius, float height, int sides, uint32_t c);
/* faces texturées : p0 = (u0,v0), p1 = (u1,v0), p2 = (u1,v1), p3 = (u0,v1) ; r.v0 > r.v1 retourne l'image */
void b_tri_uv(Builder *b, V3 p0, V3 p1, V3 p2, float u0, float v0, float u1, float v1, float u2, float v2, uint32_t c);
void b_quad_uv(Builder *b, V3 p0, V3 p1, V3 p2, V3 p3, TexRect r, uint32_t c);
void b_quad_lit_uv(Builder *b, V3 p0, V3 p1, V3 p2, V3 p3, TexRect r, uint32_t c, V3 inside);
static inline TexRect tex_flipv(TexRect r) { float t = r.v0; r.v0 = r.v1; r.v1 = t; return r; }
static inline TexRect tex_flipu(TexRect r) { float t = r.u0; r.u0 = r.u1; r.u1 = t; return r; }
Mesh *b_mesh(Builder *b);
