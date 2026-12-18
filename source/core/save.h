#pragma once
#include "race.h"

#define NCHAMPS 6
#define HW_INDEX(track) ((track) - NCIRCUITS)   /* numéro d'autoroute (0 ou 1) */

typedef struct {
    const char *name, *desc;
    int pp_max, licence, n;
    int tracks[6], laps[6];
    int prize[MAX_CARS];
    int bonus;
} ChampDef;

typedef struct {
    uint32_t magic, version;
    int32_t credits;
    uint8_t owned[NCARS];
    uint8_t up[NCARS][UP_COUNT];
    uint8_t paint[NCARS];
    uint8_t car;
    uint8_t licences;                    /* un bit par épreuve */
    int8_t champ;                        /* championnat en cours, -1 sinon */
    uint8_t champ_race, champ_car;
    uint16_t champ_pts[MAX_CARS];
    uint8_t trophy[NCHAMPS];             /* 0 rien, 1 or, 2 argent, 3 bronze */
    uint32_t record_ms[NTRACKS];
    uint8_t record_car[NTRACKS];
    Aids aids;
    uint8_t camera, laps, difficulty, opponents, sound, ghost, quick_car, quick_paint, quick_track;
    uint32_t races, wins;
    /* ajouts de la version 2 */
    uint8_t weather;                     /* 0 soleil, 1 pluie */
    uint8_t radio;                       /* station de radio (0 = coupée) */
    uint8_t music;                       /* musique du menu : 1 = oui */
    uint8_t volume;                      /* 0..10 */
    uint8_t hw_track;                    /* dernière autoroute choisie (0 ou 1) */
    uint8_t perf_mode;                   /* 0 = 60 FPS (720x408), 1 = 30 FPS (960x544) */
    uint16_t trophies;                   /* 1 bit por trofeu (bits 0..15) */
    uint32_t hw_dist[NHIGHWAYS];         /* meilleure distance (m) */
    uint16_t hw_near[NHIGHWAYS];         /* plus de frôlements en une partie */
    uint32_t checksum;
} Save;

extern const ChampDef champs[NCHAMPS];
extern const char *driver_names[10];

void save_default(Save *s);
void save_load(Save *s);
int save_write(Save *s);
int licence_level(const Save *s);
const char *licence_name(int level);
/* construit un adversaire dont la puissance approche pp_target sans dépasser pp_max */
void make_opponent(Entrant *e, int index, int pp_target, int pp_max, int seed);
