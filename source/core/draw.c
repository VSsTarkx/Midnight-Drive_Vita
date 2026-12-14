#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "draw.h"

#define D2_MAX 1800
static Vertex d2buf[D2_MAX];
static int d2n;

static const float WU = 3.5f / FONT_ATLAS_W, WV = 3.5f / FONT_ATLAS_H;

void d2_begin(void) { d2n = 0; }

void d2_flush(void)
{
    if (d2n) {
        Mat34 id = m_identity();
        p_draw_stream(d2buf, d2n, &id, 0xFFFFFFFF);
        d2n = 0;
    }
}

void d2_img(int img, float x, float y, float w, float h, uint32_t tint)
{
    d2_flush();
    p_img_draw(img, x, y, w, h, tint);
}

static void put(float x, float y, float u, float v, uint32_t c)
{
    Vertex *p = &d2buf[d2n++];
    p->x = x; p->y = y; p->z = 0; p->u = u; p->v = v;
    p->r = c & 255; p->g = (c >> 8) & 255; p->b = (c >> 16) & 255; p->a = c >> 24;
}

static void reserve(int n) { if (d2n + n > D2_MAX) d2_flush(); }

void d2_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c)
{
    reserve(3);
    put(x0, y0, WU, WV, c); put(x1, y1, WU, WV, c); put(x2, y2, WU, WV, c);
}

void d2_quad4(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c)
{
    d2_tri(x0, y0, x1, y1, x2, y2, c);
    d2_tri(x0, y0, x2, y2, x3, y3, c);
}

void d2_rect(float x, float y, float w, float h, uint32_t c) { d2_quad4(x, y, x + w, y, x + w, y + h, x, y + h, c); }

void d2_grad(float x, float y, float w, float h, uint32_t top, uint32_t bottom)
{
    reserve(6);
    put(x, y, WU, WV, top); put(x + w, y, WU, WV, top); put(x + w, y + h, WU, WV, bottom);
    put(x, y, WU, WV, top); put(x + w, y + h, WU, WV, bottom); put(x, y + h, WU, WV, bottom);
}

void d2_frame(float x, float y, float w, float h, uint32_t c)
{
    d2_rect(x, y, w, 1, c); d2_rect(x, y + h - 1, w, 1, c);
    d2_rect(x, y, 1, h, c); d2_rect(x + w - 1, y, 1, h, c);
}

void d2_line(float x0, float y0, float x1, float y1, float width, uint32_t c)
{
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy);
    if (l < 0.01f) return;
    float nx = -dy / l * width * 0.5f, ny = dx / l * width * 0.5f;
    d2_quad4(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
}

void d2_circle(float cx, float cy, float r, uint32_t c)
{
    int n = r < 6 ? 8 : 18;
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI_F / n, b = (i + 1) * 2 * PI_F / n;
        d2_tri(cx, cy, cx + cosf(a) * r, cy + sinf(a) * r, cx + cosf(b) * r, cy + sinf(b) * r, c);
    }
}

void d2_arc(float cx, float cy, float r0, float r1, float a0, float a1, uint32_t c)
{
    int n = (int)(fabsf(a1 - a0) / 0.2f) + 1;
    for (int i = 0; i < n; i++) {
        float a = a0 + (a1 - a0) * i / n, b = a0 + (a1 - a0) * (i + 1) / n;
        d2_quad4(cx + cosf(a) * r0, cy + sinf(a) * r0, cx + cosf(a) * r1, cy + sinf(a) * r1,
                 cx + cosf(b) * r1, cy + sinf(b) * r1, cx + cosf(b) * r0, cy + sinf(b) * r0, c);
    }
}

static unsigned utf8_next(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    unsigned c = *p++;
    if (c >= 0xF0) { c = ((c & 7) << 18) | ((p[0] & 63) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); p += 3; }
    else if (c >= 0xE0) { c = ((c & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2; }
    else if (c >= 0xC0) { c = ((c & 31) << 6) | (p[0] & 63); p += 1; }
    *s = (const char *)p;
    return c;
}

static const Glyph *find_glyph(const Font *f, unsigned cp)
{
    int lo = 0, hi = f->count - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (f->g[m].cp == cp) return &f->g[m];
        if (f->g[m].cp < cp) lo = m + 1; else hi = m - 1;
    }
    return &f->g['?' - 32];
}

float d2_text_width(int font, const char *s)
{
    float w = 0;
    while (*s) w += find_glyph(&fonts[font], utf8_next(&s))->adv;
    return w;
}

static void text_scaled(float x, float y, int font, float k, uint32_t c, const char *s)
{
    static int outlining = 0;
    if (!outlining && c != BLACK && (c & 0xFF000000) != 0) {
        outlining = 1;
        uint32_t border = RGBA(0, 0, 0, (c >> 24) & 0xFF);
        text_scaled(x - 1, y, font, k, border, s);
        text_scaled(x + 1, y, font, k, border, s);
        text_scaled(x, y - 1, font, k, border, s);
        text_scaled(x, y + 1, font, k, border, s);
        outlining = 0;
    }
    x = floorf(x); y = floorf(y);
    while (*s) {
        unsigned cp = utf8_next(&s);
        const Glyph *g = find_glyph(&fonts[font], cp);
        if (cp != ' ') {
            float x0 = x + g->xleft * k, x1 = x0 + g->w * k, y1 = y + g->h * k;
            float u0 = (float)g->x / FONT_ATLAS_W, u1 = (float)(g->x + g->w) / FONT_ATLAS_W;
            float v0 = (float)g->y / FONT_ATLAS_H, v1 = (float)(g->y + g->h) / FONT_ATLAS_H;
            reserve(6);
            put(x0, y, u0, v0, c); put(x1, y, u1, v0, c); put(x1, y1, u1, v1, c);
            put(x0, y, u0, v0, c); put(x1, y1, u1, v1, c); put(x0, y1, u0, v1, c);
        }
        x += g->xadv * k;
    }
}

void d2_text(float x, float y, int font, uint32_t c, const char *s) { text_scaled(x, y, font, 1.0f, c, s); }

void d2_text_big(float cx, float y, int font, float k, uint32_t c, const char *s)
{
    text_scaled(cx - d2_text_width(font, s) * k / 2, y, font, k, c, s);
}

void d2_textc(float cx, float y, int font, uint32_t c, const char *s) { d2_text(cx - d2_text_width(font, s) / 2, y, font, c, s); }
void d2_textr(float rx, float y, int font, uint32_t c, const char *s) { d2_text(rx - d2_text_width(font, s), y, font, c, s); }

void d2_textf(float x, float y, int font, uint32_t c, const char *fmt, ...)
{
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    d2_text(x, y, font, c, buf);
}

/* ------------------------------------------------------------------ */
void b_init(Builder *b) { b->v = NULL; b->count = b->cap = 0; }
void b_free(Builder *b) { free(b->v); b_init(b); }

static void b_put_uv(Builder *b, V3 p, float u, float vv, uint32_t c)
{
    if (b->count >= b->cap) {
        int nc = b->cap ? b->cap * 2 : 1024;
        Vertex *nv = realloc(b->v, nc * sizeof(Vertex));
        if (!nv) return;
        b->v = nv; b->cap = nc;
    }
    Vertex *v = &b->v[b->count++];
    v->x = p.x; v->y = p.y; v->z = p.z; v->u = u; v->v = vv;
    v->r = c & 255; v->g = (c >> 8) & 255; v->b = (c >> 16) & 255; v->a = c >> 24;
}

static void b_put(Builder *b, V3 p, uint32_t c) { b_put_uv(b, p, 0, 0, c); }

void b_tri(Builder *b, V3 p0, V3 p1, V3 p2, uint32_t c) { b_put(b, p0, c); b_put(b, p1, c); b_put(b, p2, c); }
void b_quad(Builder *b, V3 p0, V3 p1, V3 p2, V3 p3, uint32_t c) { b_tri(b, p0, p1, p2, c); b_tri(b, p0, p2, p3, c); }

void b_tri_uv(Builder *b, V3 p0, V3 p1, V3 p2, float u0, float v0, float u1, float v1, float u2, float v2, uint32_t c)
{
    b_put_uv(b, p0, u0, v0, c); b_put_uv(b, p1, u1, v1, c); b_put_uv(b, p2, u2, v2, c);
}

void b_quad_uv(Builder *b, V3 p0, V3 p1, V3 p2, V3 p3, TexRect r, uint32_t c)
{
    b_tri_uv(b, p0, p1, p2, r.u0, r.v0, r.u1, r.v0, r.u1, r.v1, c);
    b_tri_uv(b, p0, p2, p3, r.u0, r.v0, r.u1, r.v1, r.u0, r.v1, c);
}

static float light_of(V3 p0, V3 p1, V3 p2, V3 inside)
{
    V3 n = vnorm(vcross(vsub(p1, p0), vsub(p2, p0)));
    V3 mid = vmul(vadd(vadd(p0, p1), p2), 1.0f / 3);
    if (vdot(n, vsub(mid, inside)) < 0) n = vmul(n, -1);
    V3 l = vnorm(v3(0.35f, 0.85f, 0.4f));
    float d = vdot(n, l);
    return 0.58f + 0.5f * (d > 0 ? d : d * 0.25f);
}

void b_tri_lit(Builder *b, V3 p0, V3 p1, V3 p2, uint32_t c, V3 inside) { b_tri(b, p0, p1, p2, col_scale(c, light_of(p0, p1, p2, inside))); }

void b_quad_lit(Builder *b, V3 p0, V3 p1, V3 p2, V3 p3, uint32_t c, V3 inside)
{
    V3 a = p1;
    if (vlen(vsub(p1, p0)) < 0.001f) a = p2;
    float s = light_of(p0, a, p3, inside);
    b_quad(b, p0, p1, p2, p3, col_scale(c, s));
}

void b_quad_lit_uv(Builder *b, V3 p0, V3 p1, V3 p2, V3 p3, TexRect r, uint32_t c, V3 inside)
{
    V3 a = p1;
    if (vlen(vsub(p1, p0)) < 0.001f) a = p2;
    b_quad_uv(b, p0, p1, p2, p3, r, col_scale(c, light_of(p0, a, p3, inside)));
}

void b_box(Builder *b, V3 c, V3 h, float yaw, uint32_t col)
{
    Mat34 r = m_rot_y(yaw), t = m_translate(c.x, c.y, c.z), m = m_mul(&t, &r);
    V3 p[8];
    for (int i = 0; i < 8; i++)
        p[i] = m_apply(&m, v3(i & 1 ? h.x : -h.x, i & 2 ? h.y : -h.y, i & 4 ? h.z : -h.z));
    b_quad_lit(b, p[2], p[3], p[7], p[6], col, c); /* haut */
    b_quad_lit(b, p[0], p[1], p[3], p[2], col, c);
    b_quad_lit(b, p[4], p[5], p[7], p[6], col, c);
    b_quad_lit(b, p[0], p[2], p[6], p[4], col, c);
    b_quad_lit(b, p[1], p[3], p[7], p[5], col, c);
}

void b_cone(Builder *b, V3 base, float r, float h, int sides, uint32_t c)
{
    V3 top = vadd(base, v3(0, h, 0)), in = vadd(base, v3(0, h * 0.3f, 0));
    for (int i = 0; i < sides; i++) {
        float a = i * 2 * PI_F / sides, d = (i + 1) * 2 * PI_F / sides;
        b_tri_lit(b, vadd(base, v3(cosf(a) * r, 0, sinf(a) * r)), vadd(base, v3(cosf(d) * r, 0, sinf(d) * r)), top, c, in);
    }
}

void b_prism(Builder *b, V3 base, float r, float h, int sides, uint32_t c)
{
    V3 top = vadd(base, v3(0, h, 0)), in = vadd(base, v3(0, h * 0.5f, 0));
    for (int i = 0; i < sides; i++) {
        float a = i * 2 * PI_F / sides, d = (i + 1) * 2 * PI_F / sides;
        V3 o0 = v3(cosf(a) * r, 0, sinf(a) * r), o1 = v3(cosf(d) * r, 0, sinf(d) * r);
        b_quad_lit(b, vadd(base, o0), vadd(base, o1), vadd(top, o1), vadd(top, o0), c, in);
        b_tri_lit(b, top, vadd(top, o0), vadd(top, o1), c, in);
    }
}

Mesh *b_mesh(Builder *b) { return b->count ? p_mesh_create(b->v, b->count) : NULL; }
