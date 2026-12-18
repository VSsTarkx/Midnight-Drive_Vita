#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "track.h"

#define N(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const CtrlPt p_azur[] = {
    {0,0,0,8},{0,150,0,8},{0,300,0,8},{30,400,0,8},{115,452,0,8},{210,438,0,8},{275,370,0,8},{292,285,0,8},
    {290,205,0,7.5f},{262,155,0,7},{268,112,0,7},{294,65,0,7.5f},{292,-70,0,8},{262,-170,0,8},{180,-224,0,8},{80,-212,0,8},{18,-140,0,8}
};
static const CtrlPt p_pins[] = {
    {0,0,0,7},{0,120,0,7},{-22,222,2,7},{-104,272,6,7},{-192,250,10,7},{-232,170,12,6.5f},{-178,92,9,6.5f},{-198,0,6,7},
    {-290,-42,5,7},{-362,-122,3,7},{-332,-224,0,7},{-232,-254,-1,7},{-152,-198,0,7},{-80,-238,0,7},{8,-220,1,7},{44,-120,1,7}
};
static const CtrlPt p_cote[] = {
    {0,0,3,7.5f},{0,200,3,7.5f},{38,330,6,7},{150,384,12,7},{264,342,16,7},{304,240,14,7},{248,158,10,6.5f},{300,62,8,7},
    {420,42,6,7.5f},{502,-58,3,7.5f},{484,-192,3,7.5f},{362,-244,3,7},{252,-188,5,7},{150,-250,6,7},{38,-232,5,7},{-22,-130,3,7.5f}
};
static const CtrlPt p_desert[] = {
    {0,0,0,8.5f},{0,250,0,8.5f},{0,480,1,8.5f},{-42,572,2,8},{-142,592,3,8},{-222,522,4,8},{-232,400,3,8},{-322,300,1,8},
    {-442,282,0,8},{-504,178,0,8},{-470,62,2,8},{-360,30,5,7.5f},{-280,-60,3,8},{-302,-182,1,8},{-220,-264,0,8},{-90,-262,0,8},{-14,-170,0,8.5f}
};
static const CtrlPt p_lynx[] = {
    {0,0,0,6.5f},{0,100,2,6.5f},{32,192,8,6.5f},{122,222,16,6.5f},{184,172,22,6.5f},{152,92,27,6},{200,20,32,6},{302,30,36,6.5f},
    {352,132,40,6.5f},{444,162,38,6.5f},{504,80,32,6.5f},{470,-30,26,6.5f},{380,-72,22,6},{340,-162,16,6},{240,-202,10,6.5f},{168,-122,7,6},{90,-152,3,6.5f},{8,-100,0,6.5f}
};
static const CtrlPt p_neon[] = {
    {0,0,0,7},{0,100,0,7},{0,196,0,7},{16,236,0,6.5f},{60,250,0,6.5f},{138,252,0,6.5f},{180,268,0,6},{196,310,0,6},{202,352,0,6},
    {232,386,0,6.5f},{285,390,0,6.5f},{335,376,0,6.5f},{352,332,0,6.5f},{352,255,0,7},{350,180,0,6.5f},{330,144,0,6},{286,130,0,6},
    {232,128,0,6},{198,108,0,6},{190,68,0,6},{202,28,0,6},{242,8,0,6},{298,4,0,6},{340,-22,0,6},{350,-70,0,6.5f},{328,-116,0,6.5f},
    {278,-132,0,7},{160,-132,0,7},{62,-132,0,7},{16,-116,0,6.5f},{0,-70,0,7}
};

#include "tracks_circuits_pts.inc"
#include "tracks_highway_pts.inc"

const TrackDef track_defs[NTRACKS] = {
    { "Anneau d'Azur", "Autodrome en bord de ville", "Facile", p_azur, N(p_azur), 8.0f, 24,
      RGB(78,80,88), RGB(70,150,60), RGB(80,165,68), RGB(225,225,230), RGB(40,90,200), RGB(75,140,62), RGB(86,140,66),
      RGB(55,120,215), RGB(175,210,240), 130, 430, 0.62f, 1.8f, 0.6f, TH_PARK, TK_CIRCUIT },
    { "Forêt des Pins", "Route forestière vallonnée", "Moyen", p_pins, N(p_pins), 6.0f, 28,
      RGB(70,70,76), RGB(60,112,48), RGB(68,124,52), RGB(165,120,70), RGB(125,88,52), RGB(45,92,42), RGB(40,80,38),
      RGB(75,135,200), RGB(190,215,210), 90, 360, 0.55f, 2.4f, 0.8f, TH_FOREST, TK_CIRCUIT },
    { "Côte d'Argent", "Corniche au soleil couchant", "Moyen", p_cote, N(p_cote), 6.5f, 22,
      RGB(88,80,86), RGB(222,190,125), RGB(212,178,115), RGB(235,230,220), RGB(220,70,55), RGB(160,140,85), RGB(35,95,150),
      RGB(70,70,150), RGB(250,170,110), 130, 440, 0.55f, 2.8f, 4.0f, TH_COAST, TK_CIRCUIT },
    { "Désert Rouge", "Grandes lignes droites", "Facile", p_desert, N(p_desert), 10.0f, 28,
      RGB(92,78,74), RGB(205,120,70), RGB(215,132,78), RGB(235,215,180), RGB(170,60,40), RGB(190,108,62), RGB(188,105,60),
      RGB(70,140,215), RGB(240,205,165), 150, 480, 0.50f, 3.2f, 0.8f, TH_DESERT, TK_CIRCUIT },
    { "Col du Lynx", "Montagne enneigée", "Difficile", p_lynx, N(p_lynx), 4.5f, 40,
      RGB(68,70,80), RGB(228,235,245), RGB(214,224,238), RGB(240,180,30), RGB(45,45,55), RGB(165,180,200), RGB(150,168,190),
      RGB(100,130,175), RGB(205,218,232), 90, 360, 0.45f, 3.0f, 1.0f, TH_ALPINE, TK_CIRCUIT },
    { "Néon City", "Circuit urbain de nuit", "Difficile", p_neon, N(p_neon), 1.8f, 14,
      RGB(52,52,64), RGB(78,76,92), RGB(86,84,100), RGB(30,220,235), RGB(240,40,170), RGB(34,34,48), RGB(28,28,42),
      RGB(6,6,24), RGB(52,32,80), 100, 380, 0.82f, 0.8f, 0.5f, TH_NIGHT, TK_CIRCUIT },
#include "tracks_circuits_defs.inc"
#include "tracks_highway_defs.inc"
    { "Autoestrada Chuva", "Rodovia infinita sob chuva", "Medio", NULL, 0, 2.5f, 22,
      RGB(72,74,82), RGB(62,118,52), RGB(70,126,58), RGB(170,175,185), RGB(150,156,168), RGB(68,112,56), RGB(76,120,62),
      RGB(64,82,110), RGB(145,160,178), 120, 420, 0.52f, 2.0f, 0.6f, TH_AUTOBAHN, TK_HIGHWAY },
    { "Tempestade Noturna", "Rodovia noturna sob tempestade", "Dificil", NULL, 0, 1.5f, 18,
      RGB(46,48,58), RGB(42,44,60), RGB(48,50,68), RGB(115,118,128), RGB(95,98,108), RGB(30,32,46), RGB(24,26,38),
      RGB(8,10,24), RGB(46,38,72), 110, 390, 0.48f, 1.8f, 0.6f, TH_NIGHT, TK_HIGHWAY },
};

static float hashf(int a, int b)
{
    unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFF) / 65535.0f;
}

float track_wrap(const Track *t, float s)
{
    s = fmodf(s, t->length);
    return s < 0 ? s + t->length : s;
}

int track_index(const Track *t, float s)
{
    int i = (int)(track_wrap(t, s) / t->ds);
    return i >= t->n ? t->n - 1 : i;
}

V3 track_point(const Track *t, float s, float lat)
{
    s = track_wrap(t, s);
    int i = (int)(s / t->ds); if (i >= t->n) i = t->n - 1;
    float f = s / t->ds - i;
    const Seg *a = &t->seg[i], *b = &t->seg[(i + 1) % t->n];
    V3 c = vadd(a->c, vmul(vsub(b->c, a->c), f));
    V3 n = vnorm(vadd(a->n, vmul(vsub(b->n, a->n), f)));
    return vadd(c, vmul(n, lat));
}

float track_yaw(const Track *t, float s)
{
    s = track_wrap(t, s);
    int i = (int)(s / t->ds); if (i >= t->n) i = t->n - 1;
    float f = s / t->ds - i;
    float a = t->seg[i].yaw, b = t->seg[(i + 1) % t->n].yaw;
    return a + wrap_angle(b - a) * f;
}

float track_line(const Track *t, float s)
{
    s = track_wrap(t, s);
    int i = (int)(s / t->ds); if (i >= t->n) i = t->n - 1;
    float f = s / t->ds - i;
    return lerpf(t->seg[i].line, t->seg[(i + 1) % t->n].line, f);
}

void track_project(const Track *t, int *seg, V3 pos, float *s, float *lat)
{
    int i = *seg;
    for (int guard = 0; guard < 12; guard++) {
        const Seg *a = &t->seg[i], *b = &t->seg[(i + 1) % t->n];
        float dx = b->c.x - a->c.x, dz = b->c.z - a->c.z;
        float l2 = dx * dx + dz * dz;
        float f = ((pos.x - a->c.x) * dx + (pos.z - a->c.z) * dz) / l2;
        /* correction pour les virages : on suit la normale interpolée */
        V3 n = vnorm(vadd(a->n, vmul(vsub(b->n, a->n), clampf(f, 0, 1))));
        float cx = a->c.x + dx * f, cz = a->c.z + dz * f;
        float d = (pos.x - cx) * n.x + (pos.z - cz) * n.z;
        float ta = (pos.x - a->c.x) * a->t.x + (pos.z - a->c.z) * a->t.z;
        float tb = (pos.x - b->c.x) * b->t.x + (pos.z - b->c.z) * b->t.z;
        if (ta < -0.01f) { i = (i + t->n - 1) % t->n; continue; }
        if (tb > 0.01f) { i = (i + 1) % t->n; continue; }
        f = ta / (ta - tb + 1e-5f);
        cx = a->c.x + dx * f; cz = a->c.z + dz * f;
        n = vnorm(vadd(a->n, vmul(vsub(b->n, a->n), f)));
        d = (pos.x - cx) * n.x + (pos.z - cz) * n.z;
        *seg = i; *s = (i + clampf(f, 0, 0.999f)) * t->ds; *lat = d;
        return;
    }
    const Seg *a = &t->seg[i];
    *seg = i; *s = i * t->ds;
    *lat = (pos.x - a->c.x) * a->n.x + (pos.z - a->c.z) * a->n.z;
}

void track_speed_profile(const Track *t, const CarSpec *car, float grip_scale, float *out)
{
    float A = car->grip * grip_scale * PACE_GRIP * 9.81f, df = car->downforce;
    for (int i = 0; i < t->n; i++) {
        float k = fabsf(t->seg[i].line_curv);
        float v = car->vmax;
        if (k > A * df + 1e-5f) v = sqrtf(A * 0.97f / (k - A * df * 0.9f));
        out[i] = v < car->vmax ? v : car->vmax;
    }
    for (int pass = 0; pass < 2; pass++)
        for (int i = t->n - 1; i >= 0; i--) {
            float vn = out[(i + 1) % t->n];
            float ab = car->brake * A * 0.80f * (1 + df * vn * vn);
            float v = sqrtf(vn * vn + 2 * ab * t->ds);
            if (v < out[i]) out[i] = v;
        }
}

/* ---------------------------------------------------------------- spline */
static float knot(float t, CtrlPt a, CtrlPt b)
{
    float dx = b.x - a.x, dz = b.z - a.z;
    return t + sqrtf(sqrtf(dx * dx + dz * dz)) + 1e-4f;
}

static CtrlPt lerp_pt(CtrlPt a, CtrlPt b, float ta, float tb, float t)
{
    float f = (t - ta) / (tb - ta);
    CtrlPt r = { lerpf(a.x, b.x, f), lerpf(a.z, b.z, f), lerpf(a.y, b.y, f), lerpf(a.w, b.w, f) };
    return r;
}

static CtrlPt catmull(CtrlPt p0, CtrlPt p1, CtrlPt p2, CtrlPt p3, float u)
{
    float t0 = 0, t1 = knot(t0, p0, p1), t2 = knot(t1, p1, p2), t3 = knot(t2, p2, p3);
    float t = lerpf(t1, t2, u);
    CtrlPt a1 = lerp_pt(p0, p1, t0, t1, t), a2 = lerp_pt(p1, p2, t1, t2, t), a3 = lerp_pt(p2, p3, t2, t3, t);
    CtrlPt b1 = lerp_pt(a1, a2, t0, t2, t), b2 = lerp_pt(a2, a3, t1, t3, t);
    return lerp_pt(b1, b2, t1, t2, t);
}

int track_outline(int id, float *xz, int max)
{
    const TrackDef *d = &track_defs[id];
    int per = max / d->npts, n = 0;
    if (per < 1) per = 1;
    for (int i = 0; i < d->npts; i++)
        for (int k = 0; k < per && n < max; k++, n++) {
            CtrlPt p = catmull(d->pts[(i + d->npts - 1) % d->npts], d->pts[i], d->pts[(i + 1) % d->npts], d->pts[(i + 2) % d->npts], (float)k / per);
            xz[n * 2] = p.x; xz[n * 2 + 1] = p.z;
        }
    return n;
}

#define SUB 40
static void sample_spline(Track *t)
{
    const TrackDef *d = t->def;
    int nd = d->npts * SUB;
    CtrlPt *dense = malloc((nd + 1) * sizeof *dense);
    float *cum = malloc((nd + 1) * sizeof *cum);
    for (int i = 0; i < d->npts; i++)
        for (int k = 0; k < SUB; k++)
            dense[i * SUB + k] = catmull(d->pts[(i + d->npts - 1) % d->npts], d->pts[i], d->pts[(i + 1) % d->npts], d->pts[(i + 2) % d->npts], (float)k / SUB);
    dense[nd] = dense[0];
    cum[0] = 0;
    for (int i = 1; i <= nd; i++) {
        float dx = dense[i].x - dense[i - 1].x, dz = dense[i].z - dense[i - 1].z;
        cum[i] = cum[i - 1] + sqrtf(dx * dx + dz * dz);
    }
    t->length = cum[nd];
    t->n = (int)(t->length / 5.0f + 0.5f);
    if (t->n > MAX_SEG) t->n = MAX_SEG;
    t->ds = t->length / t->n;
    t->seg = calloc(t->n, sizeof(Seg));
    int j = 0;
    for (int i = 0; i < t->n; i++) {
        float s = i * t->ds;
        while (cum[j + 1] < s) j++;
        float f = (s - cum[j]) / (cum[j + 1] - cum[j] + 1e-6f);
        t->seg[i].c = v3(lerpf(dense[j].x, dense[j + 1].x, f), lerpf(dense[j].y, dense[j + 1].y, f), lerpf(dense[j].z, dense[j + 1].z, f));
        t->seg[i].w = lerpf(dense[j].w, dense[j + 1].w, f);
    }
    free(dense); free(cum);
    for (int i = 0; i < t->n; i++) {
        Seg *g = &t->seg[i];
        V3 d2 = vsub(t->seg[(i + 1) % t->n].c, t->seg[(i + t->n - 1) % t->n].c);
        d2.y = 0;
        g->t = vnorm(d2);
        g->n = v3(-g->t.z, 0, g->t.x);
        g->yaw = atan2f(g->t.x, g->t.z);
    }
    for (int i = 0; i < t->n; i++) {
        float dy = wrap_angle(t->seg[(i + 2) % t->n].yaw - t->seg[(i + t->n - 2) % t->n].yaw);
        t->seg[i].curv = -dy / (4 * t->ds);
    }
}

static void racing_line(Track *t)
{
    float *o = calloc(t->n, sizeof(float));
    static const int ks[] = { 14, 9, 5, 3, 2, 1 };
    for (int pass = 0; pass < N(ks); pass++) {
        int k = ks[pass];
        for (int it = 0; it < 60; it++)
            for (int i = 0; i < t->n; i++) {
                const Seg *g = &t->seg[i];
                int a = (i + t->n - k) % t->n, b = (i + k) % t->n;
                V3 pa = vadd(t->seg[a].c, vmul(t->seg[a].n, o[a])), pb = vadd(t->seg[b].c, vmul(t->seg[b].n, o[b]));
                V3 mid = vmul(vadd(pa, pb), 0.5f);
                float d = (mid.x - g->c.x) * g->n.x + (mid.z - g->c.z) * g->n.z;
                float lim = g->w - 1.25f;
                o[i] = clampf(lerpf(o[i], d, 0.8f), -lim, lim);
            }
    }
    for (int i = 0; i < t->n; i++) t->seg[i].line = o[i];
    for (int i = 0; i < t->n; i++) {
        int a = (i + t->n - 3) % t->n, b = (i + 3) % t->n;
        V3 pa = vadd(t->seg[a].c, vmul(t->seg[a].n, o[a])), p = vadd(t->seg[i].c, vmul(t->seg[i].n, o[i])), pb = vadd(t->seg[b].c, vmul(t->seg[b].n, o[b]));
        float y0 = atan2f(p.x - pa.x, p.z - pa.z), y1 = atan2f(pb.x - p.x, pb.z - p.z);
        float l = 0.5f * (sqrtf((p.x - pa.x) * (p.x - pa.x) + (p.z - pa.z) * (p.z - pa.z)) + sqrtf((pb.x - p.x) * (pb.x - p.x) + (pb.z - p.z) * (pb.z - p.z)));
        t->seg[i].line_curv = -wrap_angle(y1 - y0) / (l + 1e-4f);
    }
    free(o);
}

static int ring_dist(const Track *t, int a, int b)
{
    int d = abs(a - b);
    return d < t->n - d ? d : t->n - d;
}

/* segments d'une autre partie du circuit assez proches du segment i pour gêner */
static short near_list[MAX_SEG];
static int near_count;

static void find_near(const Track *t, int i)
{
    near_count = 0;
    for (int j = 0; j < t->n; j++) {
        if (ring_dist(t, i, j) < 16) continue;
        float dx = t->seg[i].c.x - t->seg[j].c.x, dz = t->seg[i].c.z - t->seg[j].c.z;
        if (dx * dx + dz * dz < 150 * 150) near_list[near_count++] = (short)j;
    }
}

/* le point à "dist" du segment i est-il bien plus proche de i que de toute autre partie ? */
static int side_clear(const Track *t, int i, int side, float dist)
{
    const Seg *g = &t->seg[i];
    float px = g->c.x + g->n.x * side * dist, pz = g->c.z + g->n.z * side * dist;
    for (int k = 0; k < near_count; k++) {
        int j = near_list[k];
        float dx = px - t->seg[j].c.x, dz = pz - t->seg[j].c.z;
        float lim = dist > t->seg[j].w + 3.0f ? dist : t->seg[j].w + 3.0f;
        if (dx * dx + dz * dz < lim * lim) return 0;
    }
    return 1;
}

static void compute_edges(Track *t)
{
    float *tmp = malloc(t->n * 4 * sizeof(float));
    for (int i = 0; i < t->n; i++) {
        Seg *g = &t->seg[i];
        find_near(t, i);
        float k = 0;
        for (int q = -2; q <= 2; q++) { float c = t->seg[(i + q + t->n) % t->n].curv; if (fabsf(c) > fabsf(k)) k = c; }
        for (int side = -1; side <= 1; side += 2) {
            float maxoff = 200;
            if (k * side > 0.004f) maxoff = 0.80f / fabsf(k);
            float wall = g->w + 1.2f + t->def->runoff;
            if (wall > maxoff) wall = maxoff;
            float minw = g->w + 1.8f;
            if (wall < minw) wall = minw;
            while (wall > minw && !side_clear(t, i, side, wall)) wall -= 0.5f;
            float skirt = t->def->skirt;
            if (wall + skirt > maxoff) skirt = maxoff - wall;
            if (skirt < 0) skirt = 0;
            while (skirt > 0.5f && !side_clear(t, i, side, wall + skirt)) skirt -= 2;
            if (skirt < 0) skirt = 0;
            tmp[i * 4 + (side < 0 ? 0 : 1)] = wall;
            tmp[i * 4 + (side < 0 ? 2 : 3)] = skirt;
        }
    }
    for (int i = 0; i < t->n; i++) {
        Seg *g = &t->seg[i];
        float v[4];
        for (int k = 0; k < 4; k++) {
            float mn = 1e9f, sum = 0;
            for (int q = -2; q <= 2; q++) {
                float x = tmp[((i + q + t->n) % t->n) * 4 + k];
                sum += x; if (x < mn) mn = x;
            }
            v[k] = (mn + sum / 5) * 0.5f;
        }
        g->wl = v[0]; g->wr = v[1]; g->sl = v[2]; g->sr = v[3];
    }
    free(tmp);
}

/* ---------------------------------------------------------------- décor */
static V3 at(const Track *t, int i, float off, float dy)
{
    const Seg *g = &t->seg[((i % t->n) + t->n) % t->n];
    V3 p = vadd(g->c, vmul(g->n, off));
    p.y += dy;
    return p;
}

static void strip(Builder *b, const Track *t, int i, float a0, float a1, float c0, float c1, float dy, uint32_t col)
{
    b_quad(b, at(t, i, a0, dy), at(t, i, a1, dy), at(t, i + 1, c1, dy), at(t, i + 1, c0, dy), col);
}


static void build_road(Builder *b, Track *t, int i)
{
    const TrackDef *d = t->def;
    Seg *g = &t->seg[i], *h = &t->seg[(i + 1) % t->n];
    const int th = t->def->theme;
    int night = (th == TH_NIGHT || th == TH_TUNNEL);
    uint32_t road = col_scale(d->road, 1.0f + ((i / 3) & 1) * 0.055f + (hashf(i, 7) - 0.5f) * 0.03f);
    float w0 = g->w, w1 = h->w;
    int corner = fabsf(g->curv) > 0.0085f || fabsf(h->curv) > 0.0085f;
    /* talus puis bas-côtés */
    for (int side = -1; side <= 1; side += 2) {
        float W0 = side < 0 ? g->wl : g->wr, W1 = side < 0 ? h->wl : h->wr;
        float S0 = side < 0 ? g->sl : g->sr, S1 = side < 0 ? h->sl : h->sr;
        if (S0 + S1 > 0.5f) {
            V3 p0 = at(t, i, side * W0, -0.03f), p1 = at(t, i + 1, side * W1, -0.03f);
            V3 q0 = at(t, i, side * (W0 + S0), 0), q1 = at(t, i + 1, side * (W1 + S1), 0);
            q0.y = lerpf(g->c.y, t->base_y, clampf(S0 / 14.0f, 0, 1));
            q1.y = lerpf(h->c.y, t->base_y, clampf(S1 / 14.0f, 0, 1));
            float sh = 0.9f + 0.2f * hashf(i, side + 3);
            b_quad(b, p0, q0, q1, p1, col_scale(d->far_ground, sh));
        }
        uint32_t gr = ((i / 4) & 1) ? d->grass : d->grass2;
        float k0 = w0 + 1.1f, k1 = w1 + 1.1f;
        strip(b, t, i, side * k0, side * W0, side * k1, side * W1, -0.025f, gr);
        if (corner)
            strip(b, t, i, side * w0, side * k0, side * w1, side * k1, 0.015f, (i & 1) ? RGB(225, 40, 40) : RGB(235, 235, 235));
        else
            strip(b, t, i, side * w0, side * k0, side * w1, side * k1, 0.0f, col_scale(d->road, 1.3f));
    }
    /* chaussée */
    strip(b, t, i, -w0, w0, -w1, w1, 0.0f, road);
    uint32_t paint = night ? RGB(160, 165, 190) : RGB(228, 228, 225);
    for (int side = -1; side <= 1; side += 2)
        strip(b, t, i, side * (w0 - 0.45f), side * (w0 - 0.2f), side * (w1 - 0.45f), side * (w1 - 0.2f), 0.030f, paint);
    if (i % 4 < 2) strip(b, t, i, -0.09f, 0.09f, -0.09f, 0.09f, 0.030f, col_mix(paint, road, 0.35f));
    /* traces de gomme dans les virages */
    if (corner && i % 2 == 0) strip(b, t, i, g->line - 1.0f, g->line - 0.65f, h->line - 1.0f, h->line - 0.65f, 0.008f, col_scale(road, 0.78f));
    if (corner && i % 2 == 0) strip(b, t, i, g->line + 0.65f, g->line + 1.0f, h->line + 0.65f, h->line + 1.0f, 0.008f, col_scale(road, 0.78f));
    /* damier de départ et emplacements de grille */
    if (i == 0) {
        int nx = 10;
        float cw = 2 * (w0 - 0.2f) / nx;
        for (int x = 0; x < nx; x++)
            for (int r = 0; r < 2; r++) {
                float a = -w0 + 0.2f + x * cw;
                V3 p = at(t, 0, a, 0.02f), q = at(t, 0, a + cw, 0.02f), fw = vmul(g->t, 1.1f);
                b_quad(b, vadd(p, vmul(fw, r)), vadd(q, vmul(fw, r)), vadd(q, vmul(fw, r + 1)), vadd(p, vmul(fw, r + 1)), ((x + r) & 1) ? RGB(20, 20, 20) : RGB(245, 245, 245));
            }
    }
    if (i >= t->n - 10) {
        float lat = (i & 1) ? 2.8f : -2.8f;
        strip(b, t, i, lat - 1.3f, lat + 1.3f, lat - 1.3f, lat - 1.3f, 0.02f, RGBA(255, 255, 255, 120));
    }
    /* barrières */
    for (int side = -1; side <= 1; side += 2) {
        float W0 = side < 0 ? g->wl : g->wr, W1 = side < 0 ? h->wl : h->wr;
        V3 p0 = at(t, i, side * W0, -0.05f), p1 = at(t, i + 1, side * W1, -0.05f);
        float ht = night ? 1.15f : 0.8f;
        V3 u = v3(0, ht, 0);
        uint32_t wc = ((i / 2) & 1) ? d->wall : d->wall2;
        if (night) {
            b_quad(b, p0, p1, vadd(p1, u), vadd(p0, u), RGB(55, 55, 70));
            V3 l = v3(0, ht - 0.2f, 0);
            b_quad(b, vadd(p0, l), vadd(p1, l), vadd(p1, u), vadd(p0, u), side < 0 ? d->wall : d->wall2);
        } else {
            b_quad(b, p0, p1, vadd(p1, u), vadd(p0, u), col_scale(wc, side < 0 ? 0.92f : 0.78f));
            V3 top = v3(0, ht + 0.12f, 0);
            b_quad(b, vadd(p0, u), vadd(p1, u), vadd(p1, top), vadd(p0, top), RGB(90, 92, 100));
        }
    }
}

static int spot_free(const Track *t, float x, float z, float margin)
{
    for (int j = 0; j < t->n; j++) {
        const Seg *g = &t->seg[j];
        float dx = x - g->c.x, dz = z - g->c.z;
        float lim = (g->wl > g->wr ? g->wl : g->wr) + margin;
        if (dx * dx + dz * dz < lim * lim) return 0;
    }
    return 1;
}

/* point posé sur le terrain, au-delà de la barrière */
static V3 ground_spot(const Track *t, int i, int side, float extra)
{
    const Seg *g = &t->seg[i];
    float W = side < 0 ? g->wl : g->wr, S = side < 0 ? g->sl : g->sr;
    V3 p = at(t, i, side * (W + extra), 0);
    float f = S > 0.5f ? clampf(extra / S, 0, 1) : 1;
    float edge = lerpf(g->c.y, t->base_y, clampf(S / 14.0f, 0, 1));
    p.y = extra <= S ? lerpf(g->c.y, edge, f) : t->base_y;
    return p;
}

static void pine(Builder *b, V3 p, float s, int snowy)
{
    b_prism(b, p, 0.3f * s, 1.3f * s, 3, RGB(95, 65, 40));
    uint32_t g = snowy ? RGB(45, 95, 80) : RGB(35, 105, 50);
    b_cone(b, vadd(p, v3(0, 1.0f * s, 0)), 2.1f * s, 3.2f * s, 5, g);
    b_cone(b, vadd(p, v3(0, 2.7f * s, 0)), 1.55f * s, 3.0f * s, 5, snowy ? RGB(215, 232, 240) : col_scale(g, 1.15f));
}

static void round_tree(Builder *b, V3 p, float s)
{
    b_prism(b, p, 0.4f * s, 2.0f * s, 4, RGB(100, 70, 45));
    b_cone(b, vadd(p, v3(0, 2.8f * s, 0)), 1.9f * s, 2.1f * s, 6, RGB(60, 135, 55));
    V3 c = vadd(p, v3(0, 2.8f * s, 0)), bot = vadd(p, v3(0, 1.1f * s, 0));
    for (int i = 0; i < 6; i++) {
        float a = i * 2 * PI_F / 6, d = (i + 1) * 2 * PI_F / 6;
        b_tri_lit(b, vadd(c, v3(cosf(a) * 1.9f * s, 0, sinf(a) * 1.9f * s)), vadd(c, v3(cosf(d) * 1.9f * s, 0, sinf(d) * 1.9f * s)), bot, RGB(50, 112, 48), c);
    }
}

static void palm(Builder *b, V3 p, float s, float rot)
{
    b_prism(b, p, 0.24f * s, 5.2f * s, 4, RGB(135, 100, 65));
    V3 top = vadd(p, v3(0, 5.2f * s, 0));
    for (int i = 0; i < 6; i++) {
        float a = rot + i * 2 * PI_F / 6;
        V3 dir = v3(cosf(a), 0, sinf(a)), per = v3(-dir.z, 0, dir.x);
        V3 mid = vadd(top, vadd(vmul(dir, 1.7f * s), v3(0, 0.35f * s, 0)));
        V3 tip = vadd(top, vadd(vmul(dir, 3.1f * s), v3(0, -0.8f * s, 0)));
        uint32_t g = (i & 1) ? RGB(50, 140, 55) : RGB(70, 160, 60);
        b_tri(b, top, vadd(mid, vmul(per, 0.55f * s)), tip, g);
        b_tri(b, top, tip, vadd(mid, vmul(per, -0.55f * s)), col_scale(g, 0.8f));
    }
}

static void rock(Builder *b, V3 p, float s, uint32_t c, int seed)
{
    V3 top = vadd(p, v3((hashf(seed, 1) - 0.5f) * s, s * (0.7f + hashf(seed, 2) * 0.6f), (hashf(seed, 3) - 0.5f) * s));
    V3 base[5];
    for (int i = 0; i < 5; i++) {
        float a = i * 2 * PI_F / 5, r = s * (0.8f + 0.5f * hashf(seed, 4 + i));
        base[i] = vadd(p, v3(cosf(a) * r, -0.2f, sinf(a) * r));
    }
    for (int i = 0; i < 5; i++) b_tri_lit(b, base[i], base[(i + 1) % 5], top, c, p);
}

static void cactus(Builder *b, V3 p, float s, float yaw)
{
    uint32_t g = RGB(65, 125, 65);
    b_prism(b, p, 0.35f * s, 4.0f * s, 5, g);
    V3 side = v3(cosf(yaw), 0, sinf(yaw));
    for (int k = -1; k <= 1; k += 2) {
        float h = (k < 0 ? 1.4f : 2.1f) * s;
        V3 a = vadd(p, vadd(vmul(side, k * 0.9f * s), v3(0, h, 0)));
        b_box(b, vadd(p, vadd(vmul(side, k * 0.5f * s), v3(0, h, 0))), v3(0.5f * s, 0.2f * s, 0.2f * s), -yaw, g);
        b_prism(b, a, 0.22f * s, 1.3f * s, 4, g);
    }
}

static void mesa(Builder *b, V3 p, float r, float h, int seed)
{
    int n = 7;
    V3 in = vadd(p, v3(0, h * 0.5f, 0)), top = vadd(p, v3(0, h, 0));
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI_F / n, d = (i + 1) * 2 * PI_F / n;
        float ra = r * (0.8f + 0.4f * hashf(seed, i)), rd = r * (0.8f + 0.4f * hashf(seed, (i + 1) % n));
        V3 a0 = vadd(p, v3(cosf(a) * ra, -1, sinf(a) * ra)), d0 = vadd(p, v3(cosf(d) * rd, -1, sinf(d) * rd));
        V3 am = vadd(p, v3(cosf(a) * ra * 0.78f, h * 0.5f, sinf(a) * ra * 0.78f)), dm = vadd(p, v3(cosf(d) * rd * 0.78f, h * 0.5f, sinf(d) * rd * 0.78f));
        V3 a1 = vadd(p, v3(cosf(a) * ra * 0.62f, h, sinf(a) * ra * 0.62f)), d1 = vadd(p, v3(cosf(d) * rd * 0.62f, h, sinf(d) * rd * 0.62f));
        b_quad_lit(b, a0, d0, dm, am, RGB(180, 85, 52), in);
        b_quad_lit(b, am, dm, d1, a1, RGB(200, 108, 62), in);
        b_tri_lit(b, a1, d1, top, RGB(215, 130, 78), in);
    }
}

static void building(Builder *b, V3 p, float wx, float h, float yaw, int seed, int day)
{
    static const uint32_t walls[4] = { RGB(42, 44, 66), RGB(56, 40, 66), RGB(34, 52, 66), RGB(60, 56, 70) };
    static const uint32_t lights[4] = { RGB(255, 220, 130), RGB(130, 230, 255), RGB(255, 140, 210), RGB(245, 245, 220) };
    static const uint32_t dwalls[5] = { RGB(232, 222, 200), RGB(240, 238, 232), RGB(222, 190, 140), RGB(200, 204, 212), RGB(236, 206, 170) };
    static const uint32_t dglass[3] = { RGB(95, 130, 170), RGB(70, 105, 145), RGB(120, 150, 180) };
    uint32_t wc = day ? dwalls[seed % 5] : walls[seed & 3], lc = day ? dglass[(seed >> 2) % 3] : lights[(seed >> 2) & 3];
    b_box(b, vadd(p, v3(0, h / 2 - 0.5f, 0)), v3(wx, h / 2 + 0.5f, wx), yaw, wc);
    Mat34 r = m_rot_y(yaw), tr = m_translate(p.x, p.y, p.z), m = m_mul(&tr, &r);
    int rows = (int)(h / 3.4f); if (rows > 6) rows = 6;
    for (int f = 0; f < 4; f++) {
        Mat34 q = m_rot_y(f * PI_F / 2), mm = m_mul(&m, &q);
        for (int k = 0; k < rows; k++) {
            float y = 2.0f + k * (h - 3.0f) / rows, z = wx + 0.05f;
            if (hashf(seed + f * 31, k) < 0.22f) continue;
            float x0 = -wx * 0.78f, x1 = wx * (hashf(seed + f, k + 9) < 0.5f ? 0.78f : 0.1f);
            b_quad(b, m_apply(&mm, v3(x0, y, z)), m_apply(&mm, v3(x1, y, z)), m_apply(&mm, v3(x1, y + 1.0f, z)), m_apply(&mm, v3(x0, y + 1.0f, z)),
                   col_scale(lc, 0.7f + 0.3f * hashf(seed, k + f)));
        }
    }
}

static void lamp(Builder *b, const Track *t, int i, int side)
{
    V3 p = ground_spot(t, i, side, 0.9f);
    b_prism(b, p, 0.12f, 6.0f, 3, RGB(110, 112, 125));
    V3 head = vadd(p, vadd(vmul(t->seg[i].n, -side * 1.1f), v3(0, 6.0f, 0)));
    b_box(b, head, v3(0.9f, 0.07f, 0.12f), -t->seg[i].yaw, RGB(110, 112, 125));
    b_box(b, vadd(head, v3(0, -0.12f, 0)), v3(0.35f, 0.06f, 0.2f), -t->seg[i].yaw, RGB(255, 250, 210));
}

static void billboard(Builder *b, const Track *t, int i, int side, int seed)
{
    static const uint32_t c1[5] = { RGB(220, 40, 45), RGB(25, 80, 200), RGB(250, 190, 20), RGB(20, 150, 90), RGB(35, 35, 45) };
    V3 p = ground_spot(t, i, side, 1.6f);
    V3 f = vmul(t->seg[i].t, 3.2f);
    V3 a = vsub(p, f), c = vadd(p, f);
    for (int k = -1; k <= 1; k += 2) b_prism(b, vadd(p, vmul(f, k * 0.8f)), 0.12f, 1.8f, 3, RGB(80, 80, 90));
    V3 y0 = v3(0, 1.4f, 0), y1 = v3(0, 3.5f, 0), ym = v3(0, 2.1f, 0), yn = v3(0, 2.8f, 0);
    b_quad(b, vadd(a, y0), vadd(c, y0), vadd(c, y1), vadd(a, y1), c1[seed % 5]);
    V3 in = vmul(t->seg[i].n, -side * 0.06f);
    V3 a2 = vadd(vsub(p, vmul(f, 0.78f)), in), c2 = vadd(vadd(p, vmul(f, 0.78f)), in);
    b_quad(b, vadd(a2, ym), vadd(c2, ym), vadd(c2, yn), vadd(a2, yn), RGB(240, 240, 240));
}

static void grandstand(Builder *b, const Track *t, int i, int side)
{
    const Seg *g = &t->seg[i];
    for (int step = 0; step < 4; step++) {
        V3 p = ground_spot(t, i, side, 3.0f + step * 1.6f);
        if (!spot_free(t, p.x, p.z, 1.5f)) return;
        float h = 0.7f + step * 0.8f;
        b_box(b, vadd(p, v3(0, h / 2, 0)), v3(0.8f, h / 2, t->ds * 0.52f), g->yaw, RGB(150, 155, 170));
        for (int k = 0; k < 3; k++) {
            static const uint32_t crowd[6] = { RGB(230, 60, 60), RGB(60, 120, 230), RGB(240, 210, 60), RGB(240, 240, 240), RGB(80, 190, 100), RGB(220, 120, 200) };
            V3 q = vadd(p, vadd(vmul(g->t, (k - 1) * 1.5f), v3(0, h + 0.35f, 0)));
            b_box(b, q, v3(0.25f, 0.35f, 0.3f), g->yaw, crowd[(int)(hashf(i * 5 + k, step) * 5.99f)]);
        }
    }
    V3 p = ground_spot(t, i, side, 9.4f);
    if (spot_free(t, p.x, p.z, 1.5f)) {
        if (i % 3 == 0) b_prism(b, p, 0.14f, 5.4f, 3, RGB(90, 90, 100));
        b_box(b, vadd(ground_spot(t, i, side, 6.6f), v3(0, 5.4f, 0)), v3(3.4f, 0.12f, t->ds * 0.52f), g->yaw, side < 0 ? RGB(200, 40, 45) : RGB(235, 235, 240));
    }
}

static void gantry(Builder *b, const Track *t)
{
    const Seg *g = &t->seg[0];
    float x = g->w + 1.4f;
    for (int s = -1; s <= 1; s += 2) b_box(b, vadd(g->c, vadd(vmul(g->n, s * x), v3(0, 3.0f, 0))), v3(0.22f, 3.0f, 0.22f), g->yaw, RGB(60, 62, 75));
    int nx = 14;
    float cw = 2 * x / nx;
    for (int i = 0; i < nx; i++)
        for (int r = 0; r < 2; r++) {
            V3 a = vadd(g->c, vadd(vmul(g->n, -x + i * cw), v3(0, 5.2f + r * 0.55f, 0))), c = vadd(a, vmul(g->n, cw));
            b_quad(b, a, c, vadd(c, v3(0, 0.55f, 0)), vadd(a, v3(0, 0.55f, 0)), ((i + r) & 1) ? RGB(20, 20, 24) : RGB(245, 245, 245));
        }
    b_box(b, vadd(g->c, v3(0, 6.45f, 0)), v3(x + 0.2f, 0.14f, 0.2f), g->yaw, ACCENT);
}

static void build_props(Builder *b, Track *t, int i)
{
    const Seg *g = &t->seg[i];
    const int th = t->def->theme;
    if (i == 0) gantry(b, t);
    /* panneaux de freinage et chevrons */
    for (int dist = 20; dist >= 10; dist -= 10) {
        int j = (i + dist) % t->n;
        int sharp = fabsf(t->seg[j].curv) > 0.022f && fabsf(t->seg[(j + t->n - 1) % t->n].curv) <= 0.022f;
        if (sharp) {
            int side = t->seg[j].curv > 0 ? -1 : 1;
            V3 p = ground_spot(t, i, side, -0.7f);
            b_box(b, vadd(p, v3(0, 1.2f, 0)), v3(0.75f, 0.7f, 0.07f), g->yaw, RGB(245, 245, 245));
            int bars = dist / 10;
            V3 back = vmul(g->t, -0.09f);
            for (int k = 0; k < bars; k++) {
                V3 q = vadd(p, vadd(back, v3(0, 1.2f + (k - (bars - 1) * 0.5f) * 0.55f, 0)));
                b_quad(b, vadd(q, vadd(vmul(g->n, -0.55f), v3(0, -0.16f, 0))), vadd(q, vadd(vmul(g->n, 0.55f), v3(0, -0.16f, 0))),
                       vadd(q, vadd(vmul(g->n, 0.55f), v3(0, 0.16f, 0))), vadd(q, vadd(vmul(g->n, -0.55f), v3(0, 0.16f, 0))), RGB(20, 20, 24));
            }
        }
    }
    if (fabsf(g->curv) > 0.018f && i % 3 == 0) {
        int side = g->curv > 0 ? -1 : 1;
        float dir = g->curv > 0 ? 1.0f : -1.0f;
        V3 p = vadd(ground_spot(t, i, side, -0.25f), v3(0, 1.55f, 0));
        V3 f = vmul(g->t, 1.0f), u = v3(0, 0.6f, 0);
        b_quad(b, vsub(vsub(p, f), u), vsub(vadd(p, f), u), vadd(vadd(p, f), u), vadd(vsub(p, f), u), RGB(215, 35, 35));
        V3 in = vmul(g->n, -side * 0.05f);
        V3 q = vadd(p, in);
        V3 tip = vadd(q, vmul(g->t, 0.65f * (side * dir < 0 ? 1.0f : -1.0f))), tail = vsub(q, vmul(g->t, 0.35f * (side * dir < 0 ? 1.0f : -1.0f)));
        b_tri(b, vadd(tail, v3(0, 0.45f, 0)), tip, vadd(tail, v3(0, -0.45f, 0)), RGB(250, 250, 250));
    }
    int near_start = (i < 22 || i > t->n - 14);
    switch (th) {
    case TH_PARK:
        if (near_start && i % 1 == 0) grandstand(b, t, i, -1);
        if (near_start && i % 9 == 4) billboard(b, t, i, 1, i);
        break;
    case TH_NIGHT:
        if (i % 6 == 0) lamp(b, t, i, (i / 6) & 1 ? 1 : -1);
        break;
    default:
        if (near_start && i > t->n - 12) grandstand(b, t, i, -1);
        break;
    }
    if (!near_start && i % 23 == 11 && fabsf(g->curv) < 0.006f && th != TH_NIGHT && th != TH_CITY) billboard(b, t, i, (i / 23) & 1 ? 1 : -1, i / 23);

    for (int side = -1; side <= 1; side += 2) {
        if (near_start && (th == TH_PARK || side < 0) && th != TH_NIGHT && th != TH_CITY) continue;
        float r = hashf(i, side + 11), r2 = hashf(i, side + 23), r3 = hashf(i, side + 37);
        float extra = 2.5f + r2 * r2 * 22.0f;
        V3 p = ground_spot(t, i, side, extra);
        if (th == TH_NIGHT || th == TH_CITY) {
            if (i % 3 != (side < 0 ? 0 : 1)) continue;
            float wx = 3.0f + r * 3.5f;
            p = ground_spot(t, i, side, 4.0f + wx + r2 * 7);
            if (!spot_free(t, p.x, p.z, wx * 1.5f)) continue;
            p.y = t->base_y + 0.4f;
            building(b, p, wx, 8 + r3 * r3 * 28, g->yaw, i * 7 + side + 3, th == TH_CITY);
            continue;
        }
        if (!spot_free(t, p.x, p.z, 1.8f)) continue;
        switch (th) {
        case TH_PARK:
            if (r < 0.22f) round_tree(b, p, 0.9f + r3 * 0.5f);
            else if (r < 0.27f) palm(b, p, 1.0f, r3 * 6);
            else if (r > 0.985f && spot_free(t, p.x, p.z, 8)) building(b, p, 4.0f, 9 + r3 * 8, g->yaw, i, 1);
            break;
        case TH_FOREST:
            if (r < 0.74f) pine(b, p, 0.8f + r3 * 0.7f, 0);
            else if (r < 0.80f) rock(b, p, 0.8f + r3, RGB(130, 130, 125), i * 2 + side);
            break;
        case TH_COAST:
            if (side < 0) { if (r < 0.24f) palm(b, p, 0.85f + r3 * 0.4f, r3 * 6); else if (r > 0.93f) rock(b, p, 1.2f + r3 * 2, RGB(175, 130, 100), i + side); }
            else { if (r < 0.12f) rock(b, p, 1.0f + r3 * 2.2f, RGB(160, 120, 100), i + side); else if (r > 0.92f) palm(b, p, 0.9f, r3 * 6); }
            if (r > 0.45f && r < 0.47f && spot_free(t, p.x, p.z, 7)) { b_box(b, vadd(p, v3(0, 2, 0)), v3(2.8f, 2.4f, 2.2f), g->yaw, RGB(240, 235, 225)); b_cone(b, vadd(p, v3(0, 4.4f, 0)), 4.2f, 2.2f, 4, RGB(190, 75, 50)); }
            break;
        case TH_DESERT:
            if (r < 0.15f) cactus(b, p, 0.8f + r3 * 0.6f, r2 * 6);
            else if (r < 0.27f) rock(b, p, 0.7f + r3 * 1.8f, RGB(190, 105, 65), i + side);
            if (i % 19 == 5 && side == ((i / 19) & 1 ? 1 : -1)) {
                V3 q = at(t, i, side * (45 + r3 * 45), 0); q.y = t->base_y;
                float rad = 9 + r * 12;
                if (spot_free(t, q.x, q.z, rad * 1.3f)) mesa(b, q, rad, 12 + r2 * 18, i);
            }
            break;
        case TH_ALPINE:
            if (r < 0.48f) pine(b, p, 0.75f + r3 * 0.6f, 1);
            else if (r < 0.62f) rock(b, p, 1.0f + r3 * 2.0f, RGB(125, 130, 145), i + side);
            break;
        }
        if (i % 2 == 0 && (th == TH_FOREST || th == TH_ALPINE)) {
            V3 q = ground_spot(t, i, side, 14 + r3 * 18);
            if (spot_free(t, q.x, q.z, 4)) pine(b, q, 1.1f + r2 * 0.6f, th == TH_ALPINE);
        }
    }
}

static void build_horizon_th(Builder *b, Builder *clouds, const TrackDef *d, int th)
{
    const float R = 520;
    const int nightish = th == TH_NIGHT || th == TH_TUNNEL, cityish = nightish || th == TH_CITY;
    int n = 48;
    float prev = 0, first = 0;
    for (int layer = 0; layer < 2; layer++) {
        float rad = R - layer * 20;
        for (int i = 0; i <= n; i++) {
            float h;
            switch (th) {
            case TH_PARK: h = 10 + 18 * hashf(i, 50 + layer); break;
            case TH_FOREST: h = 25 + 35 * hashf(i, 60 + layer); break;
            case TH_COAST: h = (i > 8 && i < 26) ? 8 + 45 * hashf(i, 70 + layer) : (i % 13 == 3 ? 16 : 0.5f); break;
            case TH_DESERT: h = ((i / 2) % 3 == 0) ? 35 + 25 * hashf(i / 2, 80 + layer) : 5 + 8 * hashf(i, 80); break;
            case TH_ALPINE: h = (i & 1) ? 95 + 85 * hashf(i, 90 + layer) : 30 + 40 * hashf(i, 91 + layer); break;
            case TH_AUTOBAHN: h = 14 + 26 * hashf(i, 120 + layer); break;
            default: h = 0; break;
            }
            if (layer) h *= 0.55f;
            if (i == 0) first = h;
            if (i == n) h = first;
            if (i && !cityish) {
                float a = (i - 1) * 2 * PI_F / n, c = i * 2 * PI_F / n;
                static const uint32_t hills[9] = { RGB(80, 130, 110), RGB(45, 95, 70), RGB(110, 80, 115), RGB(185, 95, 70), RGB(110, 125, 160), RGB(0, 0, 0), RGB(84, 138, 96), RGB(0, 0, 0), RGB(150, 160, 175) };
                uint32_t base = col_mix(hills[th], d->sky_hor, layer ? 0.25f : 0.5f);
                V3 a0 = v3(cosf(a) * rad, -30, sinf(a) * rad), c0 = v3(cosf(c) * rad, -30, sinf(c) * rad);
                V3 a1 = v3(cosf(a) * rad, prev, sinf(a) * rad), c1 = v3(cosf(c) * rad, h, sinf(c) * rad);
                b_quad(b, a0, c0, c1, a1, base);
                if (th == TH_ALPINE && !layer) {
                    float hm = h > prev ? h : prev;
                    if (hm > 90) {
                        V3 pk = h > prev ? c1 : a1, other = h > prev ? a1 : c1;
                        V3 s1 = vadd(pk, vmul(vsub(other, pk), 0.28f)), s2 = vadd(pk, v3(0, -hm * 0.28f, 0));
                        b_tri(b, vmul(pk, 0.999f), vmul(s1, 0.999f), vmul(s2, 0.999f), RGB(238, 242, 250));
                    }
                }
            }
            prev = h;
        }
    }
    if (cityish) {
        for (int i = 0; i < 70; i++) {
            float a = i * 2 * PI_F / 70, w = 14 + 14 * hashf(i, 1), h = 20 + 85 * hashf(i, 2) * hashf(i, 3);
            float rad = R - hashf(i, 4) * 30;
            V3 c = v3(cosf(a) * rad, 0, sinf(a) * rad), s = v3(-sinf(a) * w, 0, cosf(a) * w);
            uint32_t col = nightish ? col_mix(RGB(20, 18, 45), d->sky_hor, 0.25f + 0.3f * hashf(i, 5)) : col_mix(RGB(150, 160, 182), d->sky_hor, 0.30f + 0.3f * hashf(i, 5));
            b_quad(b, vadd(vsub(c, s), v3(0, -30, 0)), vadd(vadd(c, s), v3(0, -30, 0)), vadd(vadd(c, s), v3(0, h, 0)), vadd(vsub(c, s), v3(0, h, 0)), col);
            for (int k = 0; k < (nightish ? 6 : 0); k++) {
                float y = 4 + hashf(i, 10 + k) * (h - 8), x = (hashf(i, 20 + k) - 0.5f) * 1.5f;
                V3 q = vadd(vmul(c, 0.995f), vadd(vmul(s, x), v3(0, y, 0)));
                V3 e = vmul(s, 0.13f);
                b_quad(b, vsub(q, e), vadd(q, e), vadd(vadd(q, e), v3(0, 2.2f, 0)), vadd(vsub(q, e), v3(0, 2.2f, 0)), (k & 1) ? RGB(255, 215, 120) : RGB(110, 220, 255));
            }
        }
        if (nightish) for (int i = 0; i < 90; i++) { /* étoiles */
            float a = hashf(i, 101) * 2 * PI_F, el = 0.2f + hashf(i, 102) * 0.9f;
            V3 q = v3(cosf(a) * cosf(el) * 500, sinf(el) * 500, sinf(a) * cosf(el) * 500);
            float s = 0.8f + hashf(i, 103);
            b_tri(clouds, vadd(q, v3(-s, 0, 0)), vadd(q, v3(s, 0, 0)), vadd(q, v3(0, s * 1.7f, 0)), RGB(220, 225, 255));
        }
        if (nightish) for (int i = 0; i < 12; i++) { /* lune */
            float a = i * 2 * PI_F / 12, c = (i + 1) * 2 * PI_F / 12;
            V3 m = v3(180, 190, 420);
            b_tri(clouds, m, vadd(m, v3(cosf(a) * 20, sinf(a) * 20, 0)), vadd(m, v3(cosf(c) * 20, sinf(c) * 20, 0)), RGB(240, 240, 215));
        }
    }
    if (!nightish) {
        for (int i = 0; i < 16; i++) {
            float a = i * 2 * PI_F / 16 + hashf(i, 111), y = 95 + 120 * hashf(i, 112), w = 30 + 45 * hashf(i, 113);
            float rad = 470;
            V3 c = v3(cosf(a) * rad, y, sinf(a) * rad), s = v3(-sinf(a) * w, 0, cosf(a) * w);
            uint32_t cc = col_mix(th == TH_COAST ? RGB(255, 200, 175) : RGB(250, 250, 255), d->sky_hor, 0.3f);
            b_tri(clouds, vsub(c, s), vadd(c, v3(0, w * 0.28f, 0)), vadd(c, s), cc);
            b_tri(clouds, vsub(c, s), vadd(c, s), vadd(c, v3(0, -w * 0.09f, 0)), col_scale(cc, 0.93f));
            V3 c2 = vadd(c, vmul(s, 0.55f));
            b_tri(clouds, vsub(c2, vmul(s, 0.55f)), vadd(c2, v3(0, w * 0.2f, 0)), vadd(c2, vmul(s, 0.75f)), cc);
        }
        if (th == TH_COAST)
            for (int i = 0; i < 16; i++) { /* soleil couchant */
                float a = i * 2 * PI_F / 16, c = (i + 1) * 2 * PI_F / 16;
                V3 m = v3(-470, 45, 80);
                b_tri(clouds, m, vadd(m, v3(0, sinf(a) * 36, cosf(a) * 36)), vadd(m, v3(0, sinf(c) * 36, cosf(c) * 36)), RGB(255, 225, 140));
            }
    }
}

static void build_ground(Builder *b, const Track *t)
{
    const float T = 100;
    float x0 = t->minx - 300, z0 = t->minz - 300;
    int nx = (int)((t->maxx - t->minx + 600) / T) + 1, nz = (int)((t->maxz - t->minz + 600) / T) + 1;
    for (int i = 0; i < nx; i++)
        for (int j = 0; j < nz; j++) {
            float x = x0 + i * T, z = z0 + j * T, y = t->base_y - 0.1f;
            uint32_t c = col_scale(t->def->base, 0.95f + 0.1f * hashf(i, j));
            b_quad(b, v3(x, y, z), v3(x + T, y, z), v3(x + T, y, z + T), v3(x, y, z + T), c);
        }
}

static void build_horizon(Builder *b, Builder *clouds, const Track *t) { build_horizon_th(b, clouds, t->def, t->def->theme); }

#include "highway.inc"

void track_free(Track *t)
{
    hw_free_net(t);
    if (t->road) p_mesh_free(t->road);
    if (t->props) p_mesh_free(t->props);
    if (t->horizon) p_mesh_free(t->horizon);
    if (t->ground) p_mesh_free(t->ground);
    if (t->clouds) p_mesh_free(t->clouds);
    free(t->seg);
    memset(t, 0, sizeof *t);
}

static int ncloud_count;

void track_load(Track *t, int id)
{
    track_free(t);
    t->id = id;
    t->def = &track_defs[id];
    if (t->def->kind == TK_HIGHWAY) { hw_init(t, id); return; }
    sample_spline(t);
    t->minx = t->minz = 1e9f; t->maxx = t->maxz = -1e9f;
    float miny = 1e9f;
    for (int i = 0; i < t->n; i++) {
        V3 c = t->seg[i].c;
        if (c.x < t->minx) t->minx = c.x; if (c.x > t->maxx) t->maxx = c.x;
        if (c.z < t->minz) t->minz = c.z; if (c.z > t->maxz) t->maxz = c.z;
        if (c.y < miny) miny = c.y;
    }
    t->base_y = miny - t->def->base_drop;
    racing_line(t);
    compute_edges(t);
    t->lanes = 0;
    if (0) {
        static const float ranges[3][2] = { { 0.07f, 0.19f }, { 0.38f, 0.47f }, { 0.68f, 0.82f } };
        for (int i = 0; i < t->n; i++) {
            float u = (float)i / t->n;
            for (int r = 0; r < 3; r++)
                if (u >= ranges[r][0] && u < ranges[r][1]) {
                    Seg *g = &t->seg[i];
                    g->tun = 1; g->wl = g->wr = g->w + 1.0f; g->sl = g->sr = 0;
                }
        }
    }
    t->sky_top = t->def->sky_top; t->sky_hor = t->def->sky_hor; t->tint = 0xFFFFFFFF; t->fog_mul = 1.0f; t->cam_seg = 0;

    Builder b;
    b_init(&b);
    for (int i = 0; i < t->n; i++) {
        t->seg[i].road_first = b.count;
        build_road(&b, t, i);
        t->seg[i].road_count = b.count - t->seg[i].road_first;
    }
    t->road = b_mesh(&b);
    b_free(&b);
    for (int i = 0; i < t->n; i++) {
        t->seg[i].prop_first = b.count;
        build_props(&b, t, i);
        t->seg[i].prop_count = b.count - t->seg[i].prop_first;
    }
    t->props = b_mesh(&b);
    b_free(&b);
    Builder c;
    b_init(&c);
    build_horizon(&b, &c, t);
    t->horizon = b_mesh(&b); t->nhorizon = b.count;
    t->clouds = b_mesh(&c); ncloud_count = c.count;
    b_free(&b); b_free(&c);
    build_ground(&b, t);
    t->ground = b_mesh(&b); t->nground = b.count;
    b_free(&b);
}

void track_draw_sky(const Track *t, float hy)
{
    hy = clampf(hy, -100, 340);
    if (hy - 150 > 0) d2_rect(0, 0, 400, hy - 150, t->sky_top);
    d2_grad(0, hy - 150, 400, 150, t->sky_top, t->sky_hor);
    if (hy < 240) d2_rect(0, hy, 400, 240 - hy, t->sky_hor);
}

static void draw_runs(const Track *t, const Mesh *m, int props, const Mat34 *view, V3 eye, V3 fwd, float dist, uint32_t tint)
{
    int start = -1, count = 0;
    for (int i = 0; i <= t->n; i++) {
        int vis = 0;
        if (i < t->n) {
            const Seg *g = &t->seg[i];
            float dx = g->c.x - eye.x, dz = g->c.z - eye.z;
            float d2 = dx * dx + dz * dz;
            if (d2 < dist * dist) {
                float f = dx * fwd.x + dz * fwd.z;
                float side = fabsf(dx * fwd.z - dz * fwd.x);
                vis = (d2 < 120 * 120) || (f > -60 && side < f * 2.0f + 120);
            }
        }
        if (vis) {
            const Seg *g = &t->seg[i];
            int first = props ? g->prop_first : g->road_first, n = props ? g->prop_count : g->road_count;
            if (start < 0) { start = first; count = 0; }
            count += n;
        } else if (start >= 0) {
            if (count) p_draw_mesh(m, start, count, view, tint);
            start = -1;
        }
    }
}

void track_draw(Track *t, const Mat34 *view, V3 eye, V3 fwd)
{
    if (t->hw) { hw_draw(t, view, eye, fwd); return; }
    const TrackDef *d = t->def;
    fwd.y = 0; fwd = vnorm(fwd);
    float s0, lat0;
    track_project(t, &t->cam_seg, eye, &s0, &lat0);
    int tun = t->seg[t->cam_seg].tun;
    uint32_t fogc = tun ? RGB(20, 13, 8) : t->sky_hor;
    float fs = d->fog_start * t->fog_mul, fe = d->fog_end * t->fog_mul;
    if (tun) { fs = 30; fe = 240; }
    /* lointain : sans brouillard ni profondeur */
    p_fog(5000, 6000, t->sky_hor);
    p_depth(false, false);
    Mat34 tr = m_translate(eye.x, eye.y - 6 - (eye.y - t->base_y) * 0.35f, eye.z), mv = m_mul(view, &tr);
    Mat34 tr2 = m_translate(eye.x, eye.y, eye.z), mv2 = m_mul(view, &tr2);
    if (t->clouds) p_draw_mesh(t->clouds, 0, ncloud_count, &mv2, 0xFFFFFFFF);
    if (t->horizon) p_draw_mesh(t->horizon, 0, t->nhorizon, &mv, t->tint);
    p_fog(fs, fe, fogc);
    p_depth(false, false);
    p_draw_mesh(t->ground, 0, t->nground, view, t->tint);
    p_depth(true, true);
    draw_runs(t, t->road, 0, view, eye, fwd, fe, t->tint);
    draw_runs(t, t->props, 1, view, eye, fwd, fe * 0.72f, t->tint);
}
