/* =====================================================================================================
   Autoroutes procédurales (incluses par track.c)

   Le circuit est un ANNEAU de HW_N segments de 5 m : la voiture roule vers l'avant, la route se génère devant
   elle et se libère derrière. Aux embranchements, la branche secondaire vit dans un second tableau (alt[]) ;
   quand la voiture franchit la ligne de décision (G), la branche la plus proche d'elle devient la route
   (échange de segments), l'autre disparaît peu après.
   ===================================================================================================== */
#define HW_N 448              /* segments de l'anneau (2240 m) */
#define HW_K 16               /* segments par bloc de maillage */
#define HW_BEHIND 64          /* segments gardés derrière la voiture */
#define HW_LOOK 148           /* segmentos gerados a frente do carro (740 m) */
#define HW_FORK_LEN 180       /* comprimento dos dois ramos apos G (900 m) */
#define HW_ALT_N (HW_FORK_LEN + 3)
#define HW_NCHUNK 64
#define HW_BUILD_SEGS 8       /* segmentos construidos por frame (evita pista cortada a 300+ km/h) */
#define HW_MARGIN 4           /* segmentos de margem antes de montar um bloco */
#define HW_SIGN_A 100         /* portique d'annonce, en segments avant G */
#define HW_SIGN_B 60
#define HW_AUX_LEN 42         /* voie de sortie : segments avant G */
#define HW_AUX_TAPER 28
#define HW_PLAN_AHEAD 105     /* un embranchement est décidé quand la tête arrive à G - 105 */
#define HW_LANE_W 3.8f
#define HW_SLOPE 2.5f         /* talus : 2,5 m de large pour 1 m de haut */

enum { Z_PLAIN, Z_FOREST, Z_DESERT, Z_COAST, Z_ALPINE, Z_CITY, Z_BAY, Z_SUBURB, HW_NZONES };
typedef struct {
    const char *name;
    uint32_t grass, grass2, skirt, base, road, wall, sky_top, sky_hor;
    float fog_s, fog_e, ymin, ymax, runoff;
    int th, night;
} HwZone;

static const HwZone hw_zone[HW_NZONES] = {
    { "Planicie", RGB(80,140,60), RGB(88,150,66), RGB(92,140,66), RGB(104,150,72), RGB(86,86,92), RGB(170,175,185), RGB(70,130,215), RGB(190,220,245), 200, 560, 0.8f, 7.5f, 2.5f, TH_AUTOBAHN, 0 },
    { "Floresta", RGB(52,112,56), RGB(58,120,60), RGB(60,108,58), RGB(46,98,52), RGB(80,82,88), RGB(160,166,176), RGB(78,130,205), RGB(180,208,230), 150, 460, 0.8f, 6.5f, 2.5f, TH_FOREST, 0 },
    { "Deserto", RGB(206,172,112), RGB(214,181,122), RGB(196,158,100), RGB(202,164,106), RGB(96,92,92), RGB(190,184,176), RGB(92,150,228), RGB(238,214,170), 260, 700, 0.6f, 5.5f, 2.5f, TH_DESERT, 0 },
    { "Costa", RGB(120,168,96), RGB(126,174,100), RGB(206,190,146), RGB(52,112,172), RGB(88,88,94), RGB(180,184,192), RGB(82,150,232), RGB(204,226,246), 220, 620, 3.8f, 9.5f, 2.5f, TH_COAST, 0 },
    { "Montanha", RGB(96,140,88), RGB(104,150,96), RGB(134,138,128), RGB(120,148,108), RGB(84,86,92), RGB(170,174,182), RGB(60,118,214), RGB(198,224,246), 200, 600, 2.0f, 14.0f, 2.5f, TH_ALPINE, 0 },
    { "Centro da cidade (noite)", RGB(54,56,74), RGB(60,62,82), RGB(36,36,52), RGB(26,26,40), RGB(58,58,66), RGB(120,122,130), RGB(6,6,24), RGB(60,36,88), 160, 520, 8.0f, 14.5f, 1.5f, TH_TUNNEL, 1 },
    { "Baia (noite)", RGB(30,36,60), RGB(34,40,66), RGB(40,42,60), RGB(12,22,52), RGB(56,58,68), RGB(110,114,126), RGB(8,10,38), RGB(74,50,112), 200, 600, 8.0f, 13.0f, 1.5f, TH_NIGHT, 1 },
    { "Suburbio (noite)", RGB(44,50,66), RGB(48,54,72), RGB(34,36,50), RGB(28,30,42), RGB(60,60,68), RGB(116,118,128), RGB(10,8,34), RGB(66,44,100), 170, 540, 6.0f, 12.0f, 1.5f, TH_TUNNEL, 1 },
};
static const signed char hw_net_zones[2][5] = { { Z_PLAIN, Z_FOREST, Z_DESERT, Z_COAST, Z_ALPINE }, { Z_CITY, Z_BAY, Z_SUBURB, -1, -1 } };

/* destinos ficticios (placas e exibicao) */
static const char *hw_dest_day[] = { "NOVA VISTA", "PORTO LAGUNA", "MONTE AZUL", "VALE DOURADO", "SERRA ALTA", "LAGO BRANCO", "CABO DO SOL", "PICO DA AGUIA",
"BELA PLANICIE", "COSTA ROCHOSA", "VALE DO LOBO", "TERRA VERMELHA", "VALE CLARO", "VILA FLORES", "SERRA VERDE", "MIRAMAR", "PORTO AMBAR", "BOSQUE BELO" };
static const char *hw_dest_night[] = { "CENTRO", "AEROPORTO", "ZONA PORTUARIA", "ESTACAO NORTE", "ESTADIO", "UNIVERSIDADE", "POLO TECH", "BAIA NEGRA",
"DISTRITO NEON", "PONTE REAL", "TORRE SUL", "MERCADO CENTRAL", "MIRANTE", "OBSERVATORIO" };
#define HW_NDEST_DAY ((int)(sizeof hw_dest_day / sizeof *hw_dest_day))
#define HW_NDEST_NIGHT ((int)(sizeof hw_dest_night / sizeof *hw_dest_night))

/* ------------------------------------------------------------------------------------------ générateur */
typedef struct {
    float x, z, y, yaw;
    unsigned rng;
    int hl, hn; float hk;          /* pièce horizontale : segments restants / total, courbure de crête (+ = gauche) */
    int vl, vn; float vs;          /* pièce verticale : pente de crête */
    int lanes; float w;
    int zone, zone_left;
    int tun_left, tun_cool;
    int fork_cool;                 /* segments avant le prochain embranchement */
    int force_dir, force_left;     /* sens de virage imposé pendant force_left segments (0 = libre) */
    int ramp;                      /* >0 : prochaine pièce = bretelle serrée */
    int straight_left;
    int gid, rib, net;
    float ref_yaw;
} HwGen;

typedef struct {
    int active;
    int F, G;                      /* gid du début de la voie de sortie, de la ligne de décision */
    int side;                      /* +1 sortie à droite */
    int lanes_main, lanes_alt;
    char name_main[28], name_alt[28];
    int alt_len;                   /* segments générés après G dans la branche secondaire */
    int fixed;                     /* segments de la zone d'îlot déjà traités */
    int decided;                   /* la voiture a franchi G + 30 segments : le choix est définitif */
    int swapped;                   /* les tableaux ont été échangés : alt[] contient l'ancienne route */
} HwFork;

typedef struct { Mesh *road, *props; int ng, nroad, nprop, refs, used; } HwChunk;

typedef struct HwNet {
    int net;                       /* 0 : jour, 1 : nuit */
    unsigned seed;
    HwGen gen, agen;               /* tête de l'anneau / tête de la branche secondaire */
    HwFork fork;
    Seg alt[HW_ALT_N + 1];         /* alt[0] = copie du segment G-1, alt[k] = segment G+k-1 */
    int head, tail;                /* gid du prochain segment à générer / du plus ancien conservé */
    int swaps, swap_cool;
    HwChunk chunk[HW_NCHUNK];
    int jon, jalt, jcur, jend, jc;  /* construction en cours : active, branche ?, prochain/fin (gid ou indice k), bloc */
    int rnext, anext;               /* début du prochain bloc de l'anneau (gid) / de la branche (indice k) */
    Builder rb, pb;
    TrackDef def;                  /* copie modifiable de la définition (couleurs du ciel et du décor, brouillard) */
    Mesh *hz[HW_NZONES], *cl[HW_NZONES];
    int nhz[HW_NZONES], ncl[HW_NZONES];
    int cur_zone, next_zone; float zone_mix;
    float assist_lat;
    int car_gid;
} HwNet;

static float hw_rnd(HwGen *g) { g->rng = g->rng * 1664525u + 1013904223u; return ((g->rng >> 8) & 0xFFFF) / 65536.0f; }
static float hw_range(HwGen *g, float a, float b) { return a + (b - a) * hw_rnd(g); }
static inline int slot_of(int gid) { return ((gid % HW_N) + HW_N) % HW_N; }
static float smooth01(float u) { u = clampf(u, 0, 1); return u * u * (3 - 2 * u); }

static float hw_halfwidth(int lanes) { return lanes * HW_LANE_W * 0.5f + 1.0f; }

static void hw_pick_zone(HwGen *g)
{
    int n = 0, list[5];
    for (int k = 0; k < 5; k++) { int z = hw_net_zones[g->net][k]; if (z >= 0 && z != g->zone) list[n++] = z; }
    g->zone = list[(int)(hw_rnd(g) * n) % n];
    g->zone_left = (int)hw_range(g, 560, 1100);
}

static void hw_pick_h(HwGen *g, int ramp)
{
    const HwZone *Z = &hw_zone[g->zone];
    g->hn = g->hl = 0;
    if (g->straight_left > 0) { g->hn = g->hl = g->straight_left; g->hk = 0; g->straight_left = 0; return; }
    float r = hw_rnd(g);
    if (!ramp && r < 0.38f && !g->force_left) { g->hn = g->hl = (int)hw_range(g, 18, 110); g->hk = 0; return; }
    /* sens : on revient vers le cap de référence pour que le réseau ne se replie pas sur lui-même */
    float dev = wrap_angle(g->yaw - g->ref_yaw);
    float pl = clampf(0.5f - dev * 0.85f, 0.12f, 0.88f);
    int dir = hw_rnd(g) < pl ? 1 : -1;
    if (g->force_left > 0 && g->force_dir) dir = g->force_dir;
    float R, th;
    if (ramp) { R = hw_range(g, 190, 330); th = hw_range(g, 0.30f, 0.46f); }
    else if (Z->night) { R = hw_range(g, 330, 900); th = hw_range(g, 0.12f, 0.55f); }
    else { R = hw_range(g, 480, 1500); th = hw_range(g, 0.12f, 0.60f); }
    int n = (int)(2 * th * R / 5.0f);
    if (n < 16) n = 16;
    g->hn = g->hl = n;
    g->hk = dir / R;
}

static void hw_pick_v(HwGen *g)
{
    const HwZone *Z = &hw_zone[g->zone];
    int n = (int)hw_range(g, 50, 150);
    float dir = hw_rnd(g) < 0.5f ? 1.0f : -1.0f;
    float lo = Z->ymin + 1.2f, hi = Z->ymax - 1.2f;
    if (g->y > hi - 2.0f) dir = -1;
    else if (g->y < lo + 2.0f) dir = 1;
    float peak = dir * hw_range(g, 0.006f, 0.030f);
    float dy = peak * n * 5.0f * 0.5f;       /* variation de hauteur de la pièce */
    float ny = g->y + dy;
    if (ny > Z->ymax - 0.4f || ny < Z->ymin + 0.4f) peak = (clampf(ny, Z->ymin + 0.4f, Z->ymax - 0.4f) - g->y) * 2.0f / (n * 5.0f);
    if (g->y > Z->ymax || g->y < Z->ymin) peak = (clampf(g->y, Z->ymin + 1.0f, Z->ymax - 1.0f) - g->y) * 2.0f / (n * 5.0f);
    g->vn = g->vl = n; g->vs = peak;
}

static void hw_gen_init(HwGen *g, int net, unsigned seed)
{
    memset(g, 0, sizeof *g);
    g->net = net; g->rng = seed * 2654435761u + 12345u;
    g->zone = net ? Z_CITY : Z_PLAIN;
    g->zone_left = (int)hw_range(g, 700, 1100);
    g->lanes = 4; g->w = hw_halfwidth(4);
    g->y = (hw_zone[g->zone].ymin + hw_zone[g->zone].ymax) * 0.5f;
    g->fork_cool = 150;
    g->tun_cool = 90;
    g->straight_left = 120;
}

/* produit le segment suivant de la branche g ; s est complété (hors maillage, murs et flags de scénario) */
static void hw_gen_step(HwGen *g, Seg *s)
{
    if (g->hl <= 0) hw_pick_h(g, g->ramp ? (g->ramp = 0, 1) : 0);
    if (g->vl <= 0) hw_pick_v(g);
    if (g->zone_left <= 0) hw_pick_zone(g);
    const HwZone *Z = &hw_zone[g->zone];
    float u = 1.0f - (float)g->hl / g->hn;
    float sn = sinf(PI_F * u);
    float kappa = g->hk * sn * sn;
    float uv = 1.0f - (float)g->vl / g->vn;
    float sv = sinf(PI_F * uv);
    float slope = g->vs * sv * sv;

    memset(s, 0, sizeof *s);
    s->c = v3(g->x, g->y, g->z);
    s->yaw = g->yaw;
    s->t = v3(sinf(g->yaw), 0, cosf(g->yaw));
    s->n = v3(-s->t.z, 0, s->t.x);
    s->w = g->w; s->lanes = (unsigned char)g->lanes; s->zone = (unsigned char)g->zone; s->gid = g->gid;
    s->curv = -kappa; s->line_curv = -kappa; s->line = 0;
    s->chunk = -1;
    s->flags = g->rib ? SF_ALT : 0;
    /* tunnel */
    if (g->tun_left > 0) s->tun = 1;

    /* avance */
    float ym = g->yaw + 0.5f * kappa * 5.0f;
    g->x += sinf(ym) * 5.0f; g->z += cosf(ym) * 5.0f;
    g->yaw = wrap_angle(g->yaw + kappa * 5.0f);
    g->y += slope * 5.0f;
    g->hl--; g->vl--; g->zone_left--;
    if (g->force_left > 0) g->force_left--;
    if (g->tun_left > 0) g->tun_left--;
    if (g->tun_cool > 0) g->tun_cool--;
    if (g->fork_cool > 0) g->fork_cool--;
    g->gid++;
    (void)Z;
}

/* murs, talus : fonction de la hauteur et de la zone ; la zone d'embranchement est retouchée plus tard */
static void hw_edges(Seg *s)
{
    const HwZone *Z = &hw_zone[s->zone];
    float er = s->w + s->xr, el = s->w + s->xl;
    float h = s->c.y;
    float S = h < 4.0f ? HW_SLOPE * h : (h < 6.0f ? 5.0f * (6.0f - h) : 0.0f);
    if (S < 0) S = 0;
    if (s->tun) { s->wl = el + 1.0f; s->wr = er + 1.0f; s->sl = s->sr = 0; return; }
    s->wl = el + 1.2f + Z->runoff; s->wr = er + 1.2f + Z->runoff;
    s->sl = s->sr = S;
    if (s->flags & SF_OPENL) { s->wl = el + 30.0f; }
    if (s->flags & SF_OPENR) { s->wr = er + 30.0f; }
}

/* ------------------------------------------------------------------------------------------ construction */
typedef struct { const Track *t; const Track *T; const HwNet *N; } HwCtx;   /* t : anneau ; T : tableau de segments construit (anneau ou branche) */

static V3 gat(const Track *T, int i, float off, float y)
{
    const Seg *g = &T->seg[((i % T->n) + T->n) % T->n];
    V3 p = vadd(g->c, vmul(g->n, off));
    p.y = y;
    return p;
}

/* y du terrain à la distance extra au-delà de la glissière (talus puis sol plat) */
static float hw_terrain(const Seg *g, int side, float extra)
{
    float S = side < 0 ? g->sl : g->sr;
    if (extra > S) return 0.0f;
    float y = g->c.y - extra / HW_SLOPE;
    return y < 0 ? 0 : y;
}

static V3 hw_spot(const Track *T, int i, int side, float extra)
{
    const Seg *g = &T->seg[i];
    float W = side < 0 ? g->wl : g->wr;
    V3 p = gat(T, i, side * (W + extra), 0);
    p.y = hw_terrain(g, side, extra);
    return p;
}

/* le point (x,z) est-il libre de route (anneau voisin + branche secondaire) ? */
static int hw_free(const HwCtx *X, float x, float z, float margin)
{
    const Track *t = X->t;
    const HwNet *N = X->N;
    int gid = X->T->seg[0].gid;   /* repère inutile : on teste tout le voisinage proche */
    (void)gid;
    for (int g = N->tail; g < N->head; g++) {
        const Seg *s = &t->seg[slot_of(g)];
        float dx = x - s->c.x, dz = z - s->c.z;
        float lim = (s->wl > s->wr ? s->wl : s->wr);
        if (lim > s->w + 12.0f) lim = s->w + 12.0f;
        lim += margin;
        if (dx * dx + dz * dz < lim * lim) return 0;
    }
    for (int k = 1; k <= N->fork.alt_len; k++) {
        const Seg *s = &N->alt[k];
        float dx = x - s->c.x, dz = z - s->c.z;
        float lim = s->w + 12.0f + margin;
        if (dx * dx + dz * dz < lim * lim) return 0;
    }
    return 1;
}

static void hw_ground(Builder *b, const Track *T, int i)
{
    const Seg *g = &T->seg[i];
    const HwZone *Z = &hw_zone[g->zone];
    const float L = 640;
    b_quad(b, gat(T, i, -L, -0.1f), gat(T, i, L, -0.1f), gat(T, i + 1, L, -0.1f), gat(T, i + 1, -L, -0.1f), col_scale(Z->base, 0.96f + 0.08f * hashf(g->gid, 3)));
}

/* chevrons, ligne et voies de la sortie */
static void hw_road(Builder *b, const HwCtx *X, int i)
{
    const Track *T = X->T;
    const int n = T->n;
    const Seg *g = &T->seg[i], *h = &T->seg[(i + 1) % n], *pg = &T->seg[(i + n - 1) % n];
    const HwZone *Z = &hw_zone[g->zone];
    const int night = Z->night;
    const int sd = g->gid * 2 + ((g->flags & SF_ALT) ? 1 : 0);
    uint32_t road = col_scale(Z->road, 1.0f + ((g->gid / 6) & 1) * 0.04f + (hashf(sd, 7) - 0.5f) * 0.03f);
    uint32_t paint = night ? RGB(225, 225, 240) : RGB(238, 238, 234);
    const float H = 5.8f;
    const int lanes = g->lanes;
    const float e = lanes * HW_LANE_W * 0.5f;
    /* bord droit de la strie suivante : si le segment suivant est G, la voie de sortie reste large jusqu'à lui */
    float xl1 = (h->flags & SF_G) ? g->xl : h->xl, xr1 = (h->flags & SF_G) ? g->xr : h->xr;
    float el0 = g->w + g->xl, er0 = g->w + g->xr, el1 = h->w + xl1, er1 = h->w + xr1;

       if (!g->tun) {
        for (int side = -1; side <= 1; side += 2) {
            const int open = (g->flags & (side < 0 ? SF_OPENL : SF_OPENR)) != 0;
            float E0 = side < 0 ? el0 : er0, E1 = side < 0 ? el1 : er1;
            float W0 = side < 0 ? g->wl : g->wr, W1 = side < 0 ? h->wl : h->wr;
               if (open) {
                float gapW0 = E0 + 28.0f;
                float gapW1 = E1 + 28.0f;
                V3 p0 = gat(T, i, side * E0, g->c.y - 0.03f), p1 = gat(T, i + 1, side * E1, h->c.y - 0.03f);
                V3 q0 = gat(T, i, side * gapW0, 0.0f), q1 = gat(T, i + 1, side * gapW1, 0.0f);
                b_quad(b, p0, q0, q1, p1, ((g->gid / 4) & 1) ? Z->grass : Z->grass2);
                continue;
            }
            float S0 = side < 0 ? g->sl : g->sr, S1 = side < 0 ? h->sl : h->sr;
            if (S0 + S1 > 0.5f) {
                V3 p0 = gat(T, i, side * W0, g->c.y - 0.03f), p1 = gat(T, i + 1, side * W1, h->c.y - 0.03f);
                float y0 = g->c.y - S0 / HW_SLOPE, y1 = h->c.y - S1 / HW_SLOPE;
                V3 q0 = gat(T, i, side * (W0 + S0), y0 < 0 ? 0 : y0), q1 = gat(T, i + 1, side * (W1 + S1), y1 < 0 ? 0 : y1);
                b_quad(b, p0, q0, q1, p1, col_scale(Z->skirt, 0.9f + 0.2f * hashf(sd, side + 3)));
            }
            if (W0 + W1 > E0 + E1 + 0.1f)
                strip(b, T, i, side * E0, side * W0, side * E1, side * W1, -0.025f, ((g->gid / 4) & 1) ? Z->grass : Z->grass2);
        }
    }
    strip(b, T, i, -el0, er0, -el1, er1, 0.0f, road);
    for (int side = -1; side <= 1; side += 2) {
        float x0 = side < 0 ? g->xl : g->xr, x1 = side < 0 ? xl1 : xr1;
        float E0 = e, E1 = e;
        strip(b, T, i, side * E0, side * g->w, side * E1, side * h->w, 0.006f, col_scale(road, 0.88f));   /* bande d'arrêt d'urgence */
        if (x0 > 0.05f || x1 > 0.05f) {          /* voie de sortie : ligne pointillée puis ligne de rive extérieure */
            if (g->gid % 2 == 0) strip(b, T, i, side * (E0 - 0.13f), side * (E0 + 0.05f), side * (E1 - 0.13f), side * (E1 + 0.05f), 0.012f, paint);
            strip(b, T, i, side * (g->w + x0 - 1.0f), side * (g->w + x0 - 0.82f), side * (h->w + x1 - 1.0f), side * (h->w + x1 - 0.82f), 0.012f, paint);
        } else
            strip(b, T, i, side * (E0 - 0.13f), side * (E0 + 0.05f), side * (E1 - 0.13f), side * (E1 + 0.05f), 0.012f, paint);
    }
    if (g->gid % 3 == 0)
        for (int k = 1; k < lanes; k++) {
            float o = (k - lanes * 0.5f) * HW_LANE_W;
            strip(b, T, i, o - 0.09f, o + 0.09f, o - 0.09f, o + 0.09f, 0.012f, paint);
        }
    /* hachures de l'îlot de séparation */
    if ((g->flags & SF_GORE) && (g->xl > 1.5f || g->xr > 1.5f)) {
        int side = g->xr > g->xl ? 1 : -1;
        float x0 = side > 0 ? g->xr : g->xl;
        if (g->gid % 2 == 0 && x0 > 3.5f)
            strip(b, T, i, side * (e + 0.2f), side * (e + 0.65f), side * (g->w + 1.0f), side * (g->w + 1.45f), 0.014f, paint);
    }
    /* voies de la sortie, dans la partie élargie */
    if (!g->tun && g->gid % 3 == 0) {
        int side = g->xr > g->xl ? 1 : -1;
        float x0 = side > 0 ? g->xr : g->xl;
        if (x0 > 3.0f && X->N->fork.active)
            for (int k = 1; k < X->N->fork.lanes_alt; k++) {
                float o = g->w + 1.0f + k * HW_LANE_W;
                if (o + 1.0f < g->w + x0) strip(b, T, i, side * (o - 0.09f), side * (o + 0.09f), side * (o - 0.09f), side * (o + 0.09f), 0.012f, paint);
            }
    }
    if (!g->tun) {
        for (int side = -1; side <= 1; side += 2) {
            if (g->flags & (side < 0 ? SF_OPENL : SF_OPENR)) continue;
            float W0 = side < 0 ? g->wl : g->wr, W1 = side < 0 ? h->wl : h->wr;
            V3 p0 = gat(T, i, side * W0, g->c.y), p1 = gat(T, i + 1, side * W1, h->c.y);
            if (!night) {   /* glissière métallique */
                b_quad(b, vadd(p0, v3(0, 0.42f, 0)), vadd(p1, v3(0, 0.42f, 0)), vadd(p1, v3(0, 0.78f, 0)), vadd(p0, v3(0, 0.78f, 0)), (g->gid & 1) ? RGB(178, 183, 192) : RGB(162, 167, 176));
                b_quad(b, vadd(p0, v3(0, 0.2f, 0)), vadd(p1, v3(0, 0.2f, 0)), vadd(p1, v3(0, 0.42f, 0)), vadd(p0, v3(0, 0.42f, 0)), RGB(110, 114, 122));
                if (g->gid % 2 == 0) b_box(b, vadd(p0, v3(0, 0.4f, 0)), v3(0.06f, 0.4f, 0.06f), 0, RGB(105, 108, 114));
            } else {        /* mur de béton */
                uint32_t wc = col_scale(Z->wall, side < 0 ? 0.95f : 0.8f);
                b_quad(b, p0, p1, vadd(p1, v3(0, 0.95f, 0)), vadd(p0, v3(0, 0.95f, 0)), wc);
                b_quad(b, vadd(p0, v3(0, 0.95f, 0)), vadd(p1, v3(0, 0.95f, 0)), vadd(p1, v3(0, 1.08f, 0)), vadd(p0, v3(0, 1.08f, 0)), RGB(90, 92, 100));
                if (g->gid % 4 == 0) b_quad(b, vadd(p0, v3(0, 0.55f, 0)), vadd(p1, v3(0, 0.55f, 0)), vadd(p1, v3(0, 0.70f, 0)), vadd(p0, v3(0, 0.70f, 0)), RGB(255, 140, 30));
            }
        }
        /* viaduc : tranche du tablier et piles */
        if (g->c.y > 5.6f) {
            for (int side = -1; side <= 1; side += 2) {
                float E0 = side < 0 ? el0 : er0, E1 = side < 0 ? el1 : er1;
                if (g->flags & (side < 0 ? SF_OPENL : SF_OPENR)) continue;
                b_quad(b, gat(T, i, side * E0, g->c.y - 0.03f), gat(T, i + 1, side * E1, h->c.y - 0.03f), gat(T, i + 1, side * E1, h->c.y - 1.2f), gat(T, i, side * E0, g->c.y - 1.2f), col_scale(Z->wall, 0.7f));
            }
            b_quad(b, gat(T, i, -el0, g->c.y - 1.2f), gat(T, i, er0, g->c.y - 1.2f), gat(T, i + 1, er1, h->c.y - 1.2f), gat(T, i + 1, -el1, h->c.y - 1.2f), col_scale(Z->wall, 0.45f));
            if (g->gid % 6 == 0) {
                float ph = (g->c.y - 1.2f) * 0.5f;
                for (int side = -1; side <= 1; side += 2)
                    b_box(b, vadd(g->c, vadd(vmul(g->n, side * g->w * 0.5f), v3(0, -1.2f - ph, 0))), v3(0.9f, ph, 0.9f), g->yaw, col_scale(Z->wall, 0.6f));
            }
        }
    } else {
        /* tunnel : parois, plafond, éclairage, entrée et sortie */
        float X0 = g->w + 1.0f, X1 = h->w + 1.0f;
        for (int side = -1; side <= 1; side += 2) {
            uint32_t wc = col_scale(Z->wall, ((g->gid / 3) & 1) ? 0.9f : 1.0f);
            b_quad(b, at(T, i, side * X0, 0), at(T, i + 1, side * X1, 0), at(T, i + 1, side * X1, H), at(T, i, side * X0, H), wc);
            b_quad(b, at(T, i, side * (X0 - 0.01f), 0), at(T, i + 1, side * (X1 - 0.01f), 0), at(T, i + 1, side * (X1 - 0.01f), 0.5f), at(T, i, side * (X0 - 0.01f), 0.5f), RGB(40, 40, 46));
            b_quad(b, at(T, i, side * (X0 - 0.01f), 2.3f), at(T, i + 1, side * (X1 - 0.01f), 2.3f), at(T, i + 1, side * (X1 - 0.01f), 2.55f), at(T, i, side * (X0 - 0.01f), 2.55f), RGB(255, 150, 40));
        }
        strip(b, T, i, -X0, X0, -X1, X1, H, RGB(46, 46, 54));
        if (g->gid % 2 == 0)
            for (int side = -1; side <= 1; side += 2)
                strip(b, T, i, side * (X0 - 2.6f), side * (X0 - 1.6f), side * (X0 - 2.6f), side * (X0 - 1.6f), H - 0.04f, RGB(255, 178, 80));
        if (!pg->tun || !h->tun) {   /* portail : façade au-dessus et de chaque côté */
            int j = h->tun ? i : i + 1;
            const Seg *sj = &T->seg[((j % n) + n) % n];
            float Xj = sj->w + 1.0f;
            uint32_t pc = RGB(138, 140, 150);
            b_quad(b, at(T, j, -Xj - 7, H), at(T, j, Xj + 7, H), at(T, j, Xj + 7, H + 5), at(T, j, -Xj - 7, H + 5), pc);
            for (int side = -1; side <= 1; side += 2)
                b_quad(b, at(T, j, side * Xj, 0), at(T, j, side * (Xj + 7), 0), at(T, j, side * (Xj + 7), H + 5), at(T, j, side * Xj, H + 5), pc);
        }
    }
}

/* ---- décor : portiques, ponts routiers, arbres... (toutes les boîtes sont orientées avec yaw : half.x = en travers de la route) ---- */
static void hw_panel_arrow(Builder *b, V3 o, V3 n, float ang, int side)
{
    V3 up = v3(0, 1, 0);
    V3 d = vadd(vmul(n, side * sinf(ang)), vmul(up, cosf(ang)));
    V3 p = vadd(vmul(n, -cosf(ang)), vmul(up, side * sinf(ang)));
    uint32_t w = RGB(245, 245, 245);
    V3 a = vsub(o, vmul(d, 0.8f)), c = vadd(o, vmul(d, 0.2f));
    b_quad(b, vsub(a, vmul(p, 0.13f)), vadd(a, vmul(p, 0.13f)), vadd(c, vmul(p, 0.13f)), vsub(c, vmul(p, 0.13f)), w);
    b_tri(b, vsub(c, vmul(p, 0.62f)), vadd(c, vmul(p, 0.62f)), vadd(o, vmul(d, 0.95f)), w);
}

/* portique en travers de la route : poteaux, poutre, panneaux (kind 1 = annonce de sortie, bars = nombre de balises) */
static void hw_gantry(Builder *b, const Seg *g, int night, int kind, int side, int bars)
{
    float X = (g->wl > g->wr ? g->wl : g->wr) + 0.7f;
    if (g->wl > g->w + g->xl + 12 || g->wr > g->w + g->xr + 12) X = g->w + (g->xl > g->xr ? g->xl : g->xr) + 3.0f;
    float top = 7.0f;
    for (int s = -1; s <= 1; s += 2) {
        V3 base = vadd(g->c, vmul(g->n, s * X));
        float gy = hw_terrain(g, s, 0.7f);
        float hh = (g->c.y + top - gy) * 0.5f;
        b_box(b, v3(base.x, gy + hh, base.z), v3(0.22f, hh, 0.22f), g->yaw, RGB(120, 124, 132));
    }
    b_box(b, vadd(g->c, v3(0, top, 0)), v3(X + 0.25f, 0.3f, 0.25f), g->yaw, RGB(125, 130, 138));
    uint32_t bg = kind ? RGB(20, 120, 70) : (night ? RGB(20, 70, 170) : RGB(20, 70, 170));
    int np = kind ? 2 : 1;
    for (int k = 0; k < np; k++) {
        float cx = kind ? (k ? 1 : -1) * 4.2f : 0;
        V3 f = vmul(g->t, -0.28f);
        V3 a = vadd(g->c, vadd(vmul(g->n, cx - 2.6f), vadd(f, v3(0, 4.5f, 0))));
        V3 c = vadd(g->c, vadd(vmul(g->n, cx + 2.6f), vadd(f, v3(0, 4.5f, 0))));
        b_quad(b, a, c, vadd(c, v3(0, 2.3f, 0)), vadd(a, v3(0, 2.3f, 0)), RGB(240, 240, 240));
        V3 f2 = vmul(g->t, -0.31f);
        V3 a2 = vadd(g->c, vadd(vmul(g->n, cx - 2.45f), vadd(f2, v3(0, 4.65f, 0))));
        V3 c2 = vadd(g->c, vadd(vmul(g->n, cx + 2.45f), vadd(f2, v3(0, 4.65f, 0))));
        b_quad(b, a2, c2, vadd(c2, v3(0, 2.0f, 0)), vadd(a2, v3(0, 2.0f, 0)), bg);
        V3 m = vadd(vadd(g->c, vadd(vmul(g->n, cx), v3(0, 5.95f, 0))), vmul(g->t, -0.34f));
        float ang = 0;
        int sd = 1;
        if (kind && ((k == 1) == (side > 0))) { ang = 0.78f; sd = side; }   /* le panneau côté sortie montre une flèche oblique */
        hw_panel_arrow(b, m, g->n, ang, sd);
        if (kind && bars > 0) {   /* balises : 1 à 3 barres */
            for (int q = 0; q < bars; q++) {
                V3 bb = vadd(vadd(g->c, vadd(vmul(g->n, cx - 1.9f + q * 0.42f), v3(0, 4.85f, 0))), vmul(g->t, -0.34f));
                b_quad(b, bb, vadd(bb, vmul(g->n, 0.2f)), vadd(vadd(bb, vmul(g->n, 0.2f)), v3(0, 0.3f, 0)), vadd(bb, v3(0, 0.3f, 0)), RGB(245, 245, 245));
            }
        }
    }
}

/* pont routier qui enjambe l'autoroute : tablier en travers, piles de chaque côté, deux rampes jusqu'au sol */
static void hw_overpass(Builder *b, const Seg *g, int night)
{
    float Xw = (g->wl > g->wr ? g->wl : g->wr) + 3.0f;
    float deck = g->c.y + 7.2f;
    b_box(b, v3(g->c.x, deck - 0.3f, g->c.z), v3(Xw, 0.5f, 5.0f), g->yaw, night ? RGB(110, 112, 122) : RGB(150, 152, 158));
    b_box(b, v3(g->c.x, deck + 0.05f, g->c.z), v3(Xw, 0.12f, 4.4f), g->yaw, RGB(70, 72, 78));
    for (int s = -1; s <= 1; s += 2) {   /* piles */
        V3 base = vadd(g->c, vmul(g->n, s * (Xw - 1.2f)));
        float gy = hw_terrain(g, s, Xw - 1.2f - (s < 0 ? g->wl : g->wr) > 0 ? Xw - 1.2f - (s < 0 ? g->wl : g->wr) : 0);
        float hh = (deck - 0.8f - gy) * 0.5f;
        b_box(b, v3(base.x, gy + hh, base.z), v3(0.7f, hh, 1.4f), g->yaw, RGB(140, 142, 148));
        /* rampe d'accès */
        V3 e0 = vadd(g->c, vmul(g->n, s * Xw)), e1 = vadd(g->c, vmul(g->n, s * (Xw + 70.0f)));
        V3 tt = vmul(g->t, 4.2f);
        b_quad(b, v3(e0.x - tt.x, deck - 0.5f, e0.z - tt.z), v3(e0.x + tt.x, deck - 0.5f, e0.z + tt.z), v3(e1.x + tt.x, 0.05f, e1.z + tt.z), v3(e1.x - tt.x, 0.05f, e1.z - tt.z), RGB(76, 78, 84));
    }
}

static void hw_cushion(Builder *b, const Seg *g, int side)
{
    V3 p = vadd(g->c, vmul(g->n, side * (g->w + 0.2f)));
    p.y += 0.45f;
    b_box(b, vadd(p, vmul(g->t, 1.5f)), v3(0.55f, 0.45f, 1.5f), g->yaw, RGB(250, 205, 40));
    b_box(b, vadd(p, vmul(g->t, 4.0f)), v3(0.35f, 0.35f, 1.0f), g->yaw, RGB(40, 40, 46));
}

static void hw_props(Builder *b, const HwCtx *X, int i)
{
    const Track *T = X->T;
    const Seg *g = &T->seg[i];
    const HwZone *Z = &hw_zone[g->zone];
    const HwFork *f = &X->N->fork;
    const int sd = g->gid * 2 + ((g->flags & SF_ALT) ? 1 : 0);
    if (g->tun) return;
    int night = Z->night;
    if ((g->flags & SF_SIGN) && f->active) hw_gantry(b, g, night, 1, f->side, 3);
    else if ((g->flags & SF_SIGN2) && f->active) hw_gantry(b, g, night, 1, f->side, 2);
    else if ((g->flags & SF_G) && f->active) { hw_cushion(b, g, f->side); hw_gantry(b, g, night, 1, f->side, 1); }
    else if (!(g->flags & (SF_OPENL | SF_OPENR)) && !f->active && g->gid % 150 == 70) hw_gantry(b, g, night, 0, 1, 0);
    int near_fork = f->active && g->gid > f->F - 14 && g->gid < f->G + 45;
    if (!near_fork && !(g->flags & (SF_OPENL | SF_OPENR)) && g->gid % 233 == 120 && !T->seg[(i + 6) % T->n].tun && !T->seg[(i + T->n - 6) % T->n].tun) hw_overpass(b, g, night);
    if (night && g->gid % 6 == 0) {
        for (int side = -1; side <= 1; side += 2) {
            if (g->flags & (side < 0 ? SF_OPENL : SF_OPENR)) continue;
            V3 p = at(T, i, side * ((side < 0 ? g->w + g->xl : g->w + g->xr) + 0.5f), 0);
            b_prism(b, p, 0.12f, 8.5f, 3, RGB(110, 112, 125));
            V3 head = vadd(p, vadd(vmul(g->n, -side * 1.6f), v3(0, 8.5f, 0)));
            b_box(b, head, v3(1.6f, 0.07f, 0.12f), g->yaw, RGB(110, 112, 125));
            b_box(b, vadd(head, v3(0, -0.12f, 0)), v3(0.5f, 0.2f, 0.06f), g->yaw, RGB(255, 190, 90));
        }
    }
    for (int side = -1; side <= 1; side += 2) {
        if (g->flags & (side < 0 ? SF_OPENL : SF_OPENR)) continue;
        float r = hashf(sd, side + 11), r2 = hashf(sd, side + 23), r3 = hashf(sd, side + 37);
        float extra = 3.0f + r2 * r2 * 40.0f;
        V3 p = hw_spot(T, i, side, extra);
        float S = side < 0 ? g->sl : g->sr;
        switch (g->zone) {
        case Z_PLAIN:
            if (r < 0.19f && hw_free(X, p.x, p.z, 2.5f)) { if (r < 0.14f) round_tree(b, p, 1.0f + r3 * 0.6f); else pine(b, p, 1.0f + r3 * 0.5f, 0); }
            else if (r > 0.992f) {
                V3 q = hw_spot(T, i, side, 40 + r3 * 60);
                if (!hw_free(X, q.x, q.z, 6)) break;
                b_prism(b, q, 0.5f, 42, 5, RGB(235, 238, 242));
                V3 hub = vadd(q, v3(0, 42, 0));
                for (int k = 0; k < 3; k++) {
                    float a = k * 2 * PI_F / 3 + r * 6;
                    V3 tip = vadd(hub, vadd(vmul(g->n, cosf(a) * 22), v3(0, sinf(a) * 22, 0)));
                    b_tri(b, vadd(hub, vmul(g->t, 0.5f)), vsub(hub, vmul(g->t, 0.5f)), tip, RGB(240, 242, 246));
                }
            }
            break;
        case Z_FOREST:
            if (r < 0.62f && hw_free(X, p.x, p.z, 2.0f)) pine(b, p, 1.1f + r3 * 0.7f, 0);
            if (r2 < 0.30f) { V3 q = hw_spot(T, i, side, 14 + r3 * 26); if (hw_free(X, q.x, q.z, 2.0f)) pine(b, q, 1.2f + r * 0.6f, 0); }
            break;
        case Z_DESERT:
            if (r < 0.07f && hw_free(X, p.x, p.z, 2.5f)) cactus(b, p, 1.0f + r3 * 0.6f, r * 20);
            else if (r < 0.13f && hw_free(X, p.x, p.z, 2.5f)) rock(b, p, 1.2f + r3 * 2.0f, RGB(176, 120, 84), sd);
            else if (r > 0.994f) { V3 q = hw_spot(T, i, side, 60 + r3 * 70); if (hw_free(X, q.x, q.z, 14)) mesa(b, q, 18 + r2 * 16, 20 + r3 * 18, sd); }
            break;
        case Z_COAST:
            if (S > 1.0f && extra < S && r < 0.20f && hw_free(X, p.x, p.z, 2.5f)) palm(b, p, 1.0f + r3 * 0.4f, r * 6);
            break;
        case Z_ALPINE:
            if (r < 0.24f && hw_free(X, p.x, p.z, 2.5f)) pine(b, p, 1.0f + r3 * 0.8f, 1);
            else if (r < 0.30f && hw_free(X, p.x, p.z, 2.5f)) rock(b, p, 1.4f + r3 * 2.4f, RGB(128, 130, 136), sd);
            break;
               case Z_CITY: case Z_SUBURB: {
            if (near_fork || (g->flags & (SF_OPENL | SF_OPENR))) break;
            if (g->gid % 3 != (side < 0 ? 0 : 1)) break;
            float wx = g->zone == Z_CITY ? 3.0f + r * 4.5f : 2.6f + r * 2.4f;
            V3 q = hw_spot(T, i, side, 16.0f + wx * 2.0f + r2 * 22.0f);
            if (!hw_free(X, q.x, q.z, wx * 2.6f + 8.0f)) break;
            q.y = 0.0f;
            building(b, q, wx, g->zone == Z_CITY ? 10 + r3 * r3 * 46 : 6 + r3 * 12, g->yaw, sd * 7 + side + 3, 0);
            break; }
        default:   /* baia : alguns predios distantes */
            if (near_fork || (g->flags & (SF_OPENL | SF_OPENR))) break;
            if (g->gid % 11 == 3 && r < 0.5f) {
                V3 q = hw_spot(T, i, side, 55 + r2 * 60);
                if (hw_free(X, q.x, q.z, 26)) { q.y = 0.0f; building(b, q, 4 + r * 4, 12 + r3 * 30, g->yaw, sd * 7 + side, 0); }
            }
            break;
        }
    }
    /* champs et maisons de la plaine */
    if (g->zone == Z_PLAIN && g->gid % 7 == 3) {
        int side = (g->gid / 7) & 1 ? 1 : -1;
        float r = hashf(sd, 301), r2 = hashf(sd, 302);
        V3 p = hw_spot(T, i, side, 22 + r * 50);
        if (hw_free(X, p.x, p.z, 26) && !(g->flags & (side < 0 ? SF_OPENL : SF_OPENR))) {
            static const uint32_t crops[5] = { RGB(214, 190, 70), RGB(150, 110, 60), RGB(90, 160, 60), RGB(205, 170, 50), RGB(120, 150, 70) };
            p.y = 0.04f;
            V3 ff = vmul(g->t, 18 + r2 * 10), nn = vmul(g->n, 14 + r * 10);
            b_quad(b, vsub(vsub(p, ff), nn), vadd(vsub(p, nn), ff), vadd(vadd(p, ff), nn), vadd(vsub(p, ff), nn), crops[(int)(r2 * 4.99f)]);
        }
    }
}

/* ------------------------------------------------------------------------------------------ blocs de maillage */
static int chunk_alloc(HwNet *N)
{
    for (int c = 0; c < HW_NCHUNK; c++)
        if (!N->chunk[c].used) { memset(&N->chunk[c], 0, sizeof N->chunk[c]); N->chunk[c].used = 1; return c; }
    return -1;
}

static void chunk_unref(HwNet *N, int c)
{
    if (c < 0 || c >= HW_NCHUNK) return;
    HwChunk *k = &N->chunk[c];
    if (!k->used) return;
    if (--k->refs <= 0) {
        if (k->road) p_mesh_free(k->road);
        if (k->props) p_mesh_free(k->props);
        memset(k, 0, sizeof *k);
    }
}

static int floor_div(int a, int b) { int q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }

/* ------------------------------------------------------------------------------------------ génération */
static void hw_set_side(Seg *s, int side, float S, int open)
{
    if (side < 0) { s->sl = S; if (open) { s->flags |= SF_OPENL; s->wl = s->w + s->xl + 30.0f; } }
    else { s->sr = S; if (open) { s->flags |= SF_OPENR; s->wr = s->w + s->xr + 30.0f; } }
}

/* règle les côtés qui se font face entre l'anneau (gid G+k-1) et la branche (indice k) */
static void hw_fix(Track *t, HwNet *N, int k)
{
    HwFork *f = &N->fork;
    Seg *m = &t->seg[slot_of(f->G + k - 1)], *a = &N->alt[k];
    float dx = m->c.x - a->c.x, dz = m->c.z - a->c.z;
    float gap = sqrtf(dx * dx + dz * dz) - (m->w + a->w);
    if (gap < 0) gap = 0;
    int ms = f->side;
    float Sm = ms > 0 ? m->sr : m->sl, Sa = ms > 0 ? a->sl : a->sr;
    if (gap < 8.0f) { hw_set_side(m, ms, gap * 0.5f, 1); hw_set_side(a, -ms, gap * 0.5f, 1); }
    else {
        float sf = (gap - 7.4f) * 0.5f;
        hw_set_side(m, ms, sf < Sm ? sf : Sm, 0);
        hw_set_side(a, -ms, sf < Sa ? sf : Sa, 0);
    }
}

static void hw_alt_step(Track *t, HwNet *N)
{
    HwFork *f = &N->fork;
    int k = ++f->alt_len;
    Seg *s = &N->alt[k];
    hw_gen_step(&N->agen, s);
    hw_edges(s);
    hw_fix(t, N, k);
}

static void hw_alt_begin(Track *t, HwNet *N)
{
    HwFork *f = &N->fork;
    HwGen *g = &N->gen, *a = &N->agen;
    const Seg *sg = &t->seg[slot_of(f->G)];
    N->alt[0] = t->seg[slot_of(f->G - 1)];
    N->alt[0].chunk = -1;
    memset(a, 0, sizeof *a);
    a->net = N->net; a->rng = g->rng ^ 0x9E3779B9u; a->zone = sg->zone; a->zone_left = g->zone_left;
    a->lanes = f->lanes_alt; a->w = hw_halfwidth(a->lanes);
    V3 pos = vadd(sg->c, vmul(sg->n, f->side * (sg->w + a->w)));
    a->x = pos.x; a->z = pos.z; a->y = sg->c.y; a->yaw = sg->yaw; a->ref_yaw = g->ref_yaw;
    a->gid = f->G; a->rib = 1;
    a->force_dir = -f->side; a->force_left = 75; a->ramp = 1;
    a->tun_cool = 1 << 20; a->fork_cool = 1 << 20;
      f->alt_len = 0;
    N->anext = 1;
    for (int i = 0; i < 36; i++) hw_alt_step(t, N);
}

/* génère le segment suivant de l'anneau */
static void hw_head_step(Track *t, HwNet *N)
{
    HwGen *g = &N->gen;
    HwFork *f = &N->fork;
    int gid = g->gid;
    if (!f->active && g->tun_left <= 0 && g->tun_cool <= 0 && g->fork_cool > 230) {
        float p = N->net ? 0.0040f : (g->zone == Z_ALPINE ? 0.0045f : 0.0f);
        if (hw_rnd(g) < p) { g->tun_left = (int)hw_range(g, 30, 110); g->tun_cool = g->tun_left + (N->net ? 60 : 220); }
    }
    if (!f->active && g->fork_cool <= 0 && g->tun_left <= 0 && g->hl <= 0 && g->tun_cool <= 0) {
        memset(f, 0, sizeof *f);
        f->active = 1;
        f->side = hw_rnd(g) < 0.5f ? -1 : 1;
        f->G = gid + HW_PLAN_AHEAD; f->F = f->G - HW_AUX_LEN;
        f->lanes_main = g->lanes;
        float r = hw_rnd(g);
        f->lanes_alt = r < 0.42f ? 2 : (r < 0.68f ? 3 : 4);
        int nd = N->net ? HW_NDEST_NIGHT : HW_NDEST_DAY;
        int a = (int)(hw_rnd(g) * nd) % nd, b = (a + 1 + (int)(hw_rnd(g) * (nd - 1))) % nd;
        snprintf(f->name_main, sizeof f->name_main, "%s", N->net ? hw_dest_night[a] : hw_dest_day[a]);
        snprintf(f->name_alt, sizeof f->name_alt, "%s", N->net ? hw_dest_night[b] : hw_dest_day[b]);
        g->straight_left = HW_PLAN_AHEAD + 4;
        N->anext = 1;
    }
    Seg *s = &t->seg[slot_of(gid)];
    hw_gen_step(g, s);
    if (f->active && gid >= f->F && gid <= f->G) {
        if (gid < f->G) {
            float wid = 2.0f * hw_halfwidth(f->lanes_alt);
            float x = wid * smooth01((gid - f->F + 1) / (float)HW_AUX_TAPER);
            if (f->side > 0) s->xr = x; else s->xl = x;
            if (gid >= f->G - 20) s->flags |= SF_GORE;
        }
        if (f->side > 0) s->flags |= SF_RIGHT;
        if (gid == f->G - HW_SIGN_A) s->flags |= SF_SIGN;
        if (gid == f->G - HW_SIGN_B) s->flags |= SF_SIGN2;
        if (gid == f->G) s->flags |= SF_G;
    } else if (f->active && gid < f->F) {
        if (gid == f->G - HW_SIGN_A) s->flags |= SF_SIGN;
        if (gid == f->G - HW_SIGN_B) s->flags |= SF_SIGN2;
        if (f->side > 0) s->flags |= SF_RIGHT;
    }
    hw_edges(s);
    N->head = g->gid;
    if (f->active && gid == f->G) {
        hw_alt_begin(t, N);
        g->force_dir = f->side; g->force_left = 90;
        g->fork_cool = HW_FORK_LEN + (int)hw_range(g, 160, 520);
        g->tun_cool = 300;
    } else if (f->active && gid > f->G && f->alt_len < HW_FORK_LEN + 1) hw_alt_step(t, N);
}

/* ------------------------------------------------------------------------------------------ construction par tranches */
static void hw_job_finish(Track *t, HwNet *N)
{
    HwChunk *k = &N->chunk[N->jc];
    k->road = b_mesh(&N->rb);
    k->nroad = N->rb.count;
    k->props = b_mesh(&N->pb);
    k->nprop = N->pb.count;
    N->rb.count = N->pb.count = 0;
    N->jon = 0;
    chunk_unref(N, N->jc);          /* retire la référence du constructeur */
    (void)t;
}

static void hw_job_start(Track *t, HwNet *N)
{
    HwFork *f = &N->fork;
    int a0 = N->rnext;
    int lo = floor_div(N->tail + HW_K - 1, HW_K) * HW_K;
    if (a0 < lo) a0 = lo;
    N->rnext = a0;
    int alt = 0, cur, end;
    if (N->head >= a0 + HW_K + HW_MARGIN) { cur = a0; end = a0 + HW_K; }
    else if (f->active && !f->swapped && N->anext + HW_K - 1 + HW_MARGIN <= f->alt_len) { alt = 1; cur = N->anext; end = cur + HW_K; }
    else return;
    int c = chunk_alloc(N);
    if (c < 0) return;
    N->chunk[c].refs = 1;
    N->jon = 1; N->jalt = alt; N->jcur = cur; N->jend = end; N->jc = c;
    Track At;
    const Track *T = t;
    if (alt) { At = *t; At.seg = N->alt; At.n = HW_ALT_N + 1; T = &At; }
    /* le sol de tout le bloc d'abord : il se dessine en une seule fois */
    N->rb.count = N->pb.count = 0;
    for (int q = cur; q < end; q++) {
        int idx = alt ? q : slot_of(q);
        if (T->seg[idx].chunk < 0) hw_ground(&N->rb, T, idx);
    }
    N->chunk[c].ng = N->rb.count;
}

static void hw_job_step(Track *t, HwNet *N, int budget)
{
    if (!N->jon) { hw_job_start(t, N); if (!N->jon) return; }
    Track At;
    const Track *T = t;
    Seg *arr = t->seg;
    if (N->jalt) { At = *t; At.seg = N->alt; At.n = HW_ALT_N + 1; T = &At; arr = N->alt; }
    HwCtx X = { t, T, N };
    HwChunk *k = &N->chunk[N->jc];
    while (budget-- > 0 && N->jcur < N->jend) {
        int idx = N->jalt ? N->jcur : slot_of(N->jcur);
        Seg *s = &arr[idx];
        if (s->chunk < 0) {
            s->road_first = N->rb.count;
            hw_road(&N->rb, &X, idx);
            s->road_count = N->rb.count - s->road_first;
            s->prop_first = N->pb.count;
            hw_props(&N->pb, &X, idx);
            s->prop_count = N->pb.count - s->prop_first;
            s->chunk = (short)N->jc;
            k->refs++;
        }
        N->jcur++;
    }
    if (N->jcur >= N->jend) {
        if (N->jalt) N->anext = N->jend; else N->rnext = N->jend;
        hw_job_finish(t, N);
    }
}

/* ------------------------------------------------------------------------------------------ mise à jour */
static void hw_do_swap(Track *t, HwNet *N)
{
    HwFork *f = &N->fork;
    for (int k = 1; k <= f->alt_len; k++) {
        Seg *r = &t->seg[slot_of(f->G + k - 1)], *a = &N->alt[k];
        Seg tmp = *r; *r = *a; *a = tmp;
    }
    HwGen tg = N->gen; N->gen = N->agen; N->agen = tg;
    N->gen.rib = 0; N->agen.rib = 1;
    N->gen.fork_cool = (int)hw_range(&N->gen, 200, 450);
    N->gen.tun_cool = 200;
    f->swapped ^= 1;
    N->swaps++;
    N->swap_cool = 40;
}

static void hw_drop_ghost(Track *t, HwNet *N)
{
    HwFork *f = &N->fork;
    for (int k = 1; k <= f->alt_len; k++) { chunk_unref(N, N->alt[k].chunk); N->alt[k].chunk = -1; }
    memset(f, 0, sizeof *f);
    (void)t;
}

static uint32_t hw_mix(uint32_t a, uint32_t b, float t) { return t <= 0 ? a : col_mix(a, b, t); }

static void hw_zone_update(Track *t, HwNet *N, int car)
{
    int z0 = t->seg[slot_of(car)].zone, zb = z0, d = 0;
    for (d = 1; d <= 60; d++) {
        if (car + d >= N->head) break;
        int z = t->seg[slot_of(car + d)].zone;
        if (z != z0) { zb = z; break; }
    }
    float mix = zb == z0 ? 0.0f : clampf(1.0f - (d - 1) / 60.0f, 0, 1);
    const HwZone *A = &hw_zone[z0], *B = &hw_zone[zb];
    TrackDef *D = &N->def;
    D->sky_top = hw_mix(A->sky_top, B->sky_top, mix);
    D->sky_hor = hw_mix(A->sky_hor, B->sky_hor, mix);
    D->far_ground = hw_mix(A->skirt, B->skirt, mix);
    D->grass = hw_mix(A->grass, B->grass, mix);
    D->grass2 = hw_mix(A->grass2, B->grass2, mix);
    D->road = hw_mix(A->road, B->road, mix);
    D->wall = hw_mix(A->wall, B->wall, mix);
    D->base = hw_mix(A->base, B->base, mix);
    D->fog_start = lerpf(A->fog_s, B->fog_s, mix);
    D->fog_end = lerpf(A->fog_e, B->fog_e, mix);
    N->cur_zone = z0; N->next_zone = zb; N->zone_mix = mix;
}

static void hw_prime(Track *t, HwNet *N)
{
    while (N->head < HW_LOOK + 1) hw_head_step(t, N);
    int guard = 0;
    for (;;) {
        if (!N->jon) { hw_job_start(t, N); if (!N->jon) break; }
        hw_job_step(t, N, 64);
        if (++guard > 400) break;
    }
}

void track_update(Track *t, V3 pos, float s, float lat, float dt)
{
    HwNet *N = t->hw;
    if (!N) return;
    HwFork *f = &N->fork;
    int ci = (int)(track_wrap(t, s) / t->ds) % HW_N;
    int car = ci + HW_N * floor_div(N->head - 1 - ci, HW_N);
    N->car_gid = car;
    if (N->swap_cool > 0) N->swap_cool--;
    /* choix de la branche : la plus proche de la voiture devient la route */
    if (f->active && !f->decided && car >= f->G && f->alt_len > 2) {
        int k = car - f->G + 1;
        if (k > f->alt_len - 1) k = f->alt_len - 1;
        const Seg *a = &N->alt[k], *r = &t->seg[slot_of(f->G + k - 1)];
        float da = (pos.x - a->c.x) * a->n.x + (pos.z - a->c.z) * a->n.z;
        float dr = (pos.x - r->c.x) * r->n.x + (pos.z - r->c.z) * r->n.z;
        if (fabsf(da) + 1.0f < fabsf(dr) && N->swap_cool <= 0 && !N->jon) hw_do_swap(t, N);
        if (car >= f->G + 30) f->decided = 1;
    }
    if (f->active && f->decided && car >= f->G + 68) hw_drop_ghost(t, N);
    /* libère derrière */
    while (N->tail < car - HW_BEHIND) {
        Seg *g = &t->seg[slot_of(N->tail)];
        chunk_unref(N, g->chunk);
        g->chunk = -1;
        N->tail++;
    }
    /* génère devant */
    for (int steps = 0; steps < 40 && N->head < car + HW_LOOK + 1; steps++) {
        if (f->active && !f->decided && N->head > f->G + HW_FORK_LEN) break;
        if (N->head - N->tail >= HW_N - 2) break;
        hw_head_step(t, N);
    }
    hw_job_step(t, N, HW_BUILD_SEGS);
    hw_zone_update(t, N, car);
    /* aide à la conduite : maintien de voie (la ligne suit la voie occupée) */
    {
        const Seg *g = &t->seg[slot_of(car)];
        float e = g->lanes * HW_LANE_W * 0.5f, target = lat;
        if (fabsf(lat) <= e) {
            int idx = (int)floorf((lat + e) / HW_LANE_W);
            if (idx < 0) idx = 0;
            if (idx >= g->lanes) idx = g->lanes - 1;
            target = (idx + 0.5f) * HW_LANE_W - e;
        }
        N->assist_lat += (target - N->assist_lat) * clampf(dt * 3.0f, 0, 1);
        for (int q = -3; q <= 16; q++) if (car + q >= N->tail && car + q < N->head) t->seg[slot_of(car + q)].line = N->assist_lat;
    }
}

int track_dynamic(const Track *t) { return t->hw != NULL; }
int track_swaps(const Track *t) { return t->hw ? t->hw->swaps : 0; }
static unsigned hw_seed_extra;
void track_set_seed(unsigned seed) { hw_seed_extra = seed; }
float track_hw_ahead(const Track *t) { return t->hw ? (t->hw->head - t->hw->car_gid - 1) * t->ds : 1e9f; }

const char *track_zone_name(const Track *t, float s)
{
    (void)s;
    return t->hw ? hw_zone[t->hw->cur_zone].name : "";
}

int track_fork_info(const Track *t, float s, ForkInfo *fi)
{
    const HwNet *N = t->hw;
    (void)s;
    if (!N || !N->fork.active || N->fork.decided) return 0;
    const HwFork *f = &N->fork;
    float d = (f->G - N->car_gid) * t->ds;
    if (d > 900 || d < -120) return 0;
    fi->dist = d; fi->side = f->side; fi->lanes_main = f->lanes_main; fi->lanes_alt = f->lanes_alt;
    snprintf(fi->name_main, sizeof fi->name_main, "%s", f->name_main);
    snprintf(fi->name_alt, sizeof fi->name_alt, "%s", f->name_alt);
    return 1;
}

void track_hw_profile(const Track *t, const CarSpec *car, float grip_scale, float *out)
{
    const HwNet *N = t->hw;
    float A = car->grip * grip_scale * PACE_GRIP * 9.81f, df = car->downforce;
    for (int i = 0; i < t->n; i++) out[i] = car->vmax;
    if (!N) return;
    int lo = N->car_gid - 4, hi = N->head - 1;
    for (int g = lo; g <= hi; g++) {
        float k = fabsf(t->seg[slot_of(g)].line_curv), v = car->vmax;
        if (k > A * df + 1e-5f) v = sqrtf(A * 0.97f / (k - A * df * 0.9f));
        out[slot_of(g)] = v < car->vmax ? v : car->vmax;
    }
    for (int g = hi - 1; g >= lo; g--) {
        float vn = out[slot_of(g + 1)];
        float ab = car->brake * A * 0.80f * (1 + df * vn * vn);
        float v = sqrtf(vn * vn + 2 * ab * t->ds);
        if (v < out[slot_of(g)]) out[slot_of(g)] = v;
    }
}

int track_hw_map(const Track *t, float s, float back, float ahead, V3 *mp, int maxm, V3 *ap, int maxa, int *nalt)
{
    const HwNet *N = t->hw;
    (void)s;
    *nalt = 0;
    if (!N) return 0;
    int n = 0, c = N->car_gid;
    for (int g = c - (int)(back / t->ds); g <= c + (int)(ahead / t->ds) && g < N->head && n < maxm; g++) {
        if (g < N->tail) continue;
        mp[n++] = t->seg[slot_of(g)].c;
    }
    if (N->fork.active && !N->fork.decided)
        for (int k = 0; k <= N->fork.alt_len && *nalt < maxa; k++) {
            if (N->fork.G + k - 1 > c + (int)(ahead / t->ds)) break;
            ap[(*nalt)++] = N->alt[k].c;
        }
    return n;
}

/* ------------------------------------------------------------------------------------------ chargement, libération, dessin */
static void hw_free_net(Track *t)
{
    HwNet *N = t->hw;
    if (!N) return;
    for (int c = 0; c < HW_NCHUNK; c++) if (N->chunk[c].used) {
        if (N->chunk[c].road) p_mesh_free(N->chunk[c].road);
        if (N->chunk[c].props) p_mesh_free(N->chunk[c].props);
    }
    for (int z = 0; z < HW_NZONES; z++) {
        if (N->hz[z]) p_mesh_free(N->hz[z]);
        if (N->cl[z]) p_mesh_free(N->cl[z]);
    }
    b_free(&N->rb); b_free(&N->pb);
    free(N);
    t->hw = NULL;
}

static void hw_init(Track *t, int id)
{
    HwNet *N = calloc(1, sizeof *N);
    t->hw = N;
    N->net = (id - NCIRCUITS) % 2;
    N->seed = 1234u + (unsigned)N->net * 77u + hw_seed_extra * 2654435761u;
    N->def = track_defs[id];
    t->def = &N->def;
    t->n = HW_N; t->ds = 5.0f; t->length = HW_N * 5.0f;
    t->seg = calloc(HW_N, sizeof(Seg));
    for (int i = 0; i < HW_N; i++) t->seg[i].chunk = -1;
    t->base_y = 0; t->lanes = 4;
    t->minx = t->minz = -1e5f; t->maxx = t->maxz = 1e5f;
    t->sky_top = N->def.sky_top; t->sky_hor = N->def.sky_hor; t->tint = 0xFFFFFFFF; t->fog_mul = 1.0f; t->cam_seg = 0;
    b_init(&N->rb); b_init(&N->pb);
    hw_gen_init(&N->gen, N->net, N->seed);
    N->gen.gid = -HW_BEHIND;
    N->head = N->tail = N->rnext = -HW_BEHIND;
    N->anext = 1;
    for (int k = 0; k < 5; k++) {
        int z = hw_net_zones[N->net][k];
        if (z < 0) continue;
        TrackDef d = N->def;
        d.sky_hor = hw_zone[z].sky_hor; d.sky_top = hw_zone[z].sky_top;
        Builder b, c;
        b_init(&b); b_init(&c);
        build_horizon_th(&b, &c, &d, hw_zone[z].th);
        N->hz[z] = b_mesh(&b); N->nhz[z] = b.count;
        N->cl[z] = b_mesh(&c); N->ncl[z] = c.count;
        b_free(&b); b_free(&c);
    }
    hw_prime(t, N);
    hw_zone_update(t, N, 0);
    t->sky_top = N->def.sky_top; t->sky_hor = N->def.sky_hor;
}

typedef struct { const HwNet *N; const Mat34 *view; uint32_t tint; int c, first, count, pass; } HwRun;

static void run_flush(HwRun *R)
{
    if (R->count > 0 && R->c >= 0) {
        const HwChunk *k = &R->N->chunk[R->c];
        const Mesh *m = R->pass == 2 ? k->props : k->road;
        if (m) p_draw_mesh(m, R->first, R->count, R->view, R->tint);
    }
    R->count = 0; R->c = -1;
}

static void run_add(HwRun *R, const Seg *s)
{
    if (s->chunk < 0) { run_flush(R); return; }
    int first = R->pass == 2 ? s->prop_first : s->road_first;
    int n = R->pass == 2 ? s->prop_count : s->road_count;
    if (n <= 0) return;
    if (R->c == s->chunk && R->count > 0 && first == R->first + R->count) { R->count += n; return; }
    run_flush(R);
    R->c = s->chunk; R->first = first; R->count = n;
}

static int hw_seg_visible(const Seg *g, V3 eye, V3 fwd, float dist)
{
    float dx = g->c.x - eye.x, dz = g->c.z - eye.z;
    float d2 = dx * dx + dz * dz;
    if (d2 >= dist * dist) return 0;
    float f = dx * fwd.x + dz * fwd.z;
    float side = fabsf(dx * fwd.z - dz * fwd.x);
    return (d2 < 120 * 120) || (f > -60 && side < f * 2.0f + 120);
}

static void hw_draw_pass(const Track *t, const Mat34 *view, V3 eye, V3 fwd, float dist, int pass)
{
    const HwNet *N = t->hw;
    HwRun R = { N, view, t->tint, -1, 0, 0, pass };
    int seen[HW_NCHUNK];
    memset(seen, 0, sizeof seen);
    int lo = N->car_gid - 40, hi = N->car_gid + 160;
    if (lo < N->tail) lo = N->tail;
    if (hi > N->head - 1) hi = N->head - 1;
    for (int g = lo; g <= hi; g++) {
        const Seg *s = &t->seg[slot_of(g)];
        if (pass == 0) {
            if (s->chunk >= 0 && !seen[s->chunk] && hw_seg_visible(s, eye, fwd, dist)) {
                seen[s->chunk] = 1;
                const HwChunk *k = &N->chunk[s->chunk];
                if (k->road && k->ng > 0) p_draw_mesh(k->road, 0, k->ng, view, t->tint);
            }
        } else if (hw_seg_visible(s, eye, fwd, dist)) run_add(&R, s);
        else run_flush(&R);
    }
    run_flush(&R);
    if (N->fork.active && N->fork.alt_len > 0) {
        for (int k = 1; k <= N->fork.alt_len; k++) {
            const Seg *s = &N->alt[k];
            if (pass == 0) {
                if (s->chunk >= 0 && !seen[s->chunk] && hw_seg_visible(s, eye, fwd, dist * 0.8f)) {
                    seen[s->chunk] = 1;
                    const HwChunk *c = &N->chunk[s->chunk];
                    if (c->road && c->ng > 0) p_draw_mesh(c->road, 0, c->ng, view, t->tint);
                }
            } else if (hw_seg_visible(s, eye, fwd, dist * 0.8f)) run_add(&R, s);
            else run_flush(&R);
        }
        run_flush(&R);
    }
}

static void hw_draw(Track *t, const Mat34 *view, V3 eye, V3 fwd)
{
    HwNet *N = t->hw;
    const TrackDef *d = t->def;
    fwd.y = 0; fwd = vnorm(fwd);
    float s0, lat0;
    track_project(t, &t->cam_seg, eye, &s0, &lat0);
    int tun = t->seg[t->cam_seg].tun;
    uint32_t fogc = tun ? RGB(20, 13, 8) : t->sky_hor;
    float fs = d->fog_start * t->fog_mul, fe = d->fog_end * t->fog_mul;
    if (tun) { fs = 30; fe = 240; }
    p_fog(5000, 6000, t->sky_hor);
    p_depth(false, false);
    Mat34 tr = m_translate(eye.x, eye.y - 6 - eye.y * 0.35f, eye.z), mv = m_mul(view, &tr);
    Mat34 tr2 = m_translate(eye.x, eye.y, eye.z), mv2 = m_mul(view, &tr2);
    int z = N->cur_zone;
    if (N->cl[z]) p_draw_mesh(N->cl[z], 0, N->ncl[z], &mv2, 0xFFFFFFFF);
    if (N->hz[z]) p_draw_mesh(N->hz[z], 0, N->nhz[z], &mv, t->tint);
    p_fog(fs, fe, fogc);
    p_depth(false, false);
    hw_draw_pass(t, view, eye, fwd, fe + 80, 0);
    p_depth(true, true);
    hw_draw_pass(t, view, eye, fwd, fe, 1);
    hw_draw_pass(t, view, eye, fwd, fe * 0.66f, 2);
}
