#pragma once
#include "physics.h"
#include "weather.h"

#define MAX_CARS 6
#define GHOST_MAX 2400
#define GHOST_HZ 10.0f
#define GHOST_MAGIC 0x47483031u
#define NLICENCES 6
#define NPARTS 48
#define MAX_TRAFFIC 16
#define NTMODELS 12  /* modèles (voiture + couleur) différents dans la circulation */

typedef enum { RM_QUICK, RM_TIME, RM_CHAMP, RM_LICENCE, RM_DEMO, RM_HIGHWAY } RaceMode;

typedef struct {
    int model, paint;
    uint8_t up[UP_COUNT];
    const char *name;
} Entrant;

typedef struct {
    RaceMode mode;
    int track, laps, ncars, difficulty, licence;
    Entrant player, opp[MAX_CARS - 1];
    int grid_slot;
    int weather;                         /* 0 = soleil, 1 = pluie (n'agit que sur l'image) */
} RaceSetup;

typedef struct {
    int model, paint;
    const char *name;
    CarSpec spec;
    CarGfx gfx;
    float *profile;
    float dist, speed, lat, lane, delay, lat_vel;
    int laps_done, finished, rank;
    float finish_time, best_lap, lap_start;
    V3 pos;
    float yaw, pitch, roll, wheel_angle, steer_vis;
} Racer;

typedef struct { float x, y, z, yaw; } GFrame;
typedef struct {
    uint32_t magic, ms;
    int32_t model, paint, nframes, nsplits;
    GFrame f[GHOST_MAX];
    float split[MAX_SEG];
} Ghost;

typedef struct { const char *name, *goal; int track, car, stop; float s0, len, zone, margin; int reward; } LicenceDef;
extern const LicenceDef licences[NLICENCES];

typedef struct { V3 p, v; float life, max, size; uint32_t col; } Particle;

/* véhicule de la circulation (autoroute) */
typedef struct {
    int active, tm, lane, home;
    float s, lat, lat_target, lat_vel, speed, cruise, timer, hit, cool, spin;
    float gap_min;
    int in_win;
    V3 pos;
    float yaw, pitch, wheel_angle;
} Vehicle;

typedef struct {
    RaceSetup set;
    Track *track;
    Racer car[MAX_CARS];                 /* car[0] : joueur */
    Car phys;
    float *player_profile;
    int ncars, laps;
    float countdown, time, finish_clock;
    int started, over;
    int next_line;
    float lap_start, offtime, offtotal;
    int lap_valid;
    float lap_times[64];
    int nlap_times;
    float best_lap, last_lap, last_lap_flash;
    int new_record;
    char msg[64];
    float msg_time;
    uint32_t msg_col;
    float wrong_t;
    Ghost *ghost_best, *ghost_rec;
    int has_ghost, show_ghost;
    float delta, delta_time;
    int next_split;
    /* permis */
    int lic_result;                      /* 0 en cours, 1 réussi, 2 raté */
    const char *lic_reason;
    float lic_limit, lic_time;
    /* caméra */
    int cam, rear_view, tv;
    float cam_yaw, fov;
    V3 eye, target;
    int tv_slot, tv_car;
    float tv_timer;
    Particle part[NPARTS];
    int next_part;
    float shake;
    int gear_events;
    /* météo */
    Weather weather;
    /* autoroute : circulation et score */
    Vehicle traffic[MAX_TRAFFIC];
    CarGfx tgfx[NTMODELS];
    int ntraffic;
    unsigned rng;
    int hw_score, hw_near, hw_combo, hw_combo_max, hw_crashes, hw_near_pts;
    float hw_dist, hw_time, hw_top, hw_combo_t, hw_speed_pts;
    int hw_swaps;                    /* nombre de changements de branche déjà traités (autoroute procédurale) */
    uint16_t trophy_mask;
} Race;

void race_start(Race *r, const RaceSetup *set, Track *track);
void race_free(Race *r);
void race_step(Race *r, const Controls *in, const Aids *aids, float dt);
void race_camera(Race *r, float dt);
void race_render3d(Race *r, const Aids *aids, float eye_off);
void race_reset_player(Race *r);
int race_player_rank(const Race *r);
float licence_time_limit(int id, const Track *t);
/* temps au tour théorique d'une voiture (sert aux médailles) */
float race_ideal_lap(const Track *t, const CarSpec *sp);
/* voies d'autoroute : décalage latéral du centre de la voie 0 (gauche) à 3 (droite) */
float hw_lane_lat(int lane);
void ghost_path(char *buf, int len, int track);
int ghost_load(Ghost *g, int track);
void ghost_save(const Ghost *g, int track);
void draw_car(const CarGfx *g, const Mat34 *view, V3 pos, float yaw, float pitch, float roll, float steer, float spin, uint32_t tint, int wheels_only_front);
