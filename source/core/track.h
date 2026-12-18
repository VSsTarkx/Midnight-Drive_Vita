#pragma once
#include "draw.h"
#include "cars.h"

/* 0..5 : circuits d'origine ; 6..11 : circuits inspirés de circuits célèbres ; 12..13 : autoroutes infinies */
#define NCIRCUITS 12
#define NHIGHWAYS 4
#define NTRACKS (NCIRCUITS + NHIGHWAYS)
#define MAX_SEG 1500

/* thème du décor */
enum { TH_PARK, TH_FOREST, TH_COAST, TH_DESERT, TH_ALPINE, TH_NIGHT, TH_AUTOBAHN, TH_TUNNEL, TH_CITY };
/* genre : circuit fermé ordinaire, ou autoroute en boucle (mode « Autoroute infinie ») */
enum { TK_CIRCUIT, TK_HIGHWAY };

typedef struct { float x, z, y, w; } CtrlPt;

typedef struct {
    const char *name, *place, *level;
    const CtrlPt *pts;
    int npts;
    float runoff, skirt;
    uint32_t road, grass, grass2, wall, wall2, far_ground, base, sky_top, sky_hor;
    float fog_start, fog_end;
    float off_grip, off_drag;
    float base_drop;
    int theme, kind;
} TrackDef;

typedef struct {
    V3 c, t, n;            /* centre, tangente, normale (droite) */
    float yaw, w, wl, wr;  /* demi-largeur, distance des murs */
    float sl, sr;          /* largeur du talus extérieur */
    float curv;            /* courbure, positive = virage à droite */
    float line;            /* trajectoire idéale (décalage latéral) */
    float line_curv;
    int road_first, road_count, prop_first, prop_count;
    unsigned char tun;     /* 1 = segment couvert (tunnel) */
    /* autoroutes procédurales (sinon 0) */
    unsigned char lanes;   /* nombre de voies de la chaussée */
    unsigned char zone;    /* style du décor (HwZone) */
    unsigned char gcount;  /* sommets de sol au début de la plage road_* */
    unsigned short flags;  /* SF_* */
    short chunk;           /* bloc de maillage qui porte ce segment (-1 = pas encore construit) */
    float xl, xr;          /* largeur roulable ajoutée à gauche / à droite de w (voie de sortie) */
    int gid;               /* numéro absolu du segment depuis le départ */
} Seg;

/* drapeaux de segment (autoroutes) */
enum {
    SF_OPENL = 1, SF_OPENR = 2,   /* pas de glissière de ce côté (zone d'embranchement) */
    SF_MEDL = 4, SF_MEDR = 8,     /* îlot herbeux au même niveau que la route entre deux branches */
    SF_GORE = 16,                 /* voie de sortie accolée : hachures */
    SF_G = 32,                    /* ligne de décision : début de la séparation */
    SF_ALT = 64,                  /* segment d'une branche secondaire */
    SF_SIGN = 128,                /* portique d'annonce de sortie */
    SF_SIGN2 = 256,
    SF_RIGHT = 512                /* côté de la sortie : 1 = droite */
};

typedef struct {
    const TrackDef *def;
    int id, n;
    float length, ds;
    Seg *seg;
    Mesh *road, *props, *horizon, *ground, *clouds;
    int nhorizon, nground;
    int lanes;             /* autoroute : nombre de voies (0 sur un circuit) */
    struct HwNet *hw;      /* autoroute procédurale : réseau en cours de génération (NULL sur un circuit) */
    float base_y, minx, maxx, minz, maxz;
    /* réglages d'affichage modifiables à chaque image (météo) */
    uint32_t sky_top, sky_hor, tint;
    float fog_mul;
    int cam_seg;
} Track;

extern const TrackDef track_defs[NTRACKS];

void track_load(Track *t, int id);
/* tracé simplifié (paires x,z) pour dessiner la carte */
int track_outline(int id, float *xz, int max);
void track_free(Track *t);
/* position monde à la distance s et au décalage latéral lat */
V3 track_point(const Track *t, float s, float lat);
float track_yaw(const Track *t, float s);
float track_line(const Track *t, float s);
int track_index(const Track *t, float s);
/* retrouve s et lat à partir d'une position, en partant d'un segment connu */
void track_project(const Track *t, int *seg, V3 pos, float *s, float *lat);
float track_wrap(const Track *t, float s);
/* vitesse conseillée (m/s) pour chaque segment */
void track_speed_profile(const Track *t, const CarSpec *car, float grip_scale, float *out);
void track_draw(Track *t, const Mat34 *view, V3 eye, V3 fwd);

/* ---- autoroutes procédurales : un réseau sans fin généré pendant la conduite ----
   Le circuit est un anneau de segments qui se renouvelle : s, track_point, track_project... marchent comme
   d'habitude (s est pris modulo la longueur de l'anneau). Appeler track_update à chaque image. */
int track_dynamic(const Track *t);
/* pos, s, lat : position de la voiture ; dt en secondes. Génère la route devant, libère derrière,
   décide du choix à chaque embranchement (la branche la plus proche de la voiture devient la route). */
void track_update(Track *t, V3 pos, float s, float lat, float dt);
/* nombre de changements de branche depuis le chargement (le trafic se régénère quand il change) */
int track_swaps(const Track *t);
/* mètres de route déjà générée devant la voiture (1e9 sur un circuit fixe) */
float track_hw_ahead(const Track *t);
/* graine du prochain réseau d'autoroutes (0 = réseau par défaut) */
void track_set_seed(unsigned seed);
typedef struct {
    float dist;            /* mètres jusqu'à la séparation (négatif : dépassée) */
    int side;              /* +1 : la sortie est à droite, -1 : à gauche */
    int lanes_main, lanes_alt;
    char name_main[28], name_alt[28];
} ForkInfo;
/* prochain embranchement visible devant s (moins de ~900 m) ; renvoie 0 s'il n'y en a pas */
int track_fork_info(const Track *t, float s, ForkInfo *fi);
/* nom de la zone traversée (« Forêt », « Ville de nuit »...) */
const char *track_zone_name(const Track *t, float s);
/* vitesses conseillées recalculées devant la voiture (le profil des circuits fixes ne vaut pas ici) */
void track_hw_profile(const Track *t, const CarSpec *car, float grip_scale, float *out);
/* carte locale : renvoie les points (x,z) de la route et de la branche (n1, n2 points) pour s-back..s+ahead */
int track_hw_map(const Track *t, float s, float back, float ahead, V3 *main_pts, int max_main, V3 *alt_pts, int max_alt, int *nalt);
/* largeur utile à gauche / à droite du segment (route + voie de sortie) */
static inline float seg_edge_l(const Seg *g) { return g->w + g->xl; }
static inline float seg_edge_r(const Seg *g) { return g->w + g->xr; }
void track_draw_sky(const Track *t, float horizon_y);
