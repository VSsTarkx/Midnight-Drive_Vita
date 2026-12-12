#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include "save.h"

#define SAVE_MAGIC 0x47543344u
#define SAVE_VERSION 2u

const ChampDef champs[NCHAMPS] = {
    { "Coupe Découverte", "Pour débuter avec une petite voiture", 215, 0, 3, { 0, 1, 3 }, { 2, 2, 2 }, { 2500, 1600, 1100, 700, 500, 300 }, 6000 },
    { "Trophée Compactes", "Compactes sportives", 300, 1, 3, { 1, 0, 2 }, { 2, 3, 2 }, { 5500, 3600, 2400, 1600, 1000, 700 }, 12000 },
    { "Challenge GT", "Coupés et rallye", 400, 1, 4, { 2, 3, 4, 0 }, { 2, 2, 2, 3 }, { 11000, 7000, 4800, 3200, 2200, 1500 }, 28000 },
    { "Masters Supercars", "Les grosses cylindrées", 560, 2, 4, { 3, 4, 5, 2 }, { 3, 3, 3, 3 }, { 26000, 17000, 11000, 7500, 5000, 3500 }, 80000 },
    { "Grand Prix des Étoiles", "Toutes catégories, tous les circuits", 9999, 3, 6, { 0, 1, 2, 3, 4, 5 }, { 3, 3, 3, 3, 3, 3 }, { 45000, 30000, 20000, 14000, 10000, 7000 }, 150000 },
    { "Tour des Légendes", "Six circuits inspirés des plus célèbres", 9999, 3, 6, { 6, 7, 8, 9, 10, 11 }, { 3, 3, 3, 3, 3, 3 }, { 60000, 40000, 27000, 18000, 13000, 9000 }, 200000 },
};

const char *driver_names[10] = { "L. Moreau", "K. Tanaka", "M. Rossi", "J. Dubois", "S. Novak", "A. Silva", "P. Keller", "N. Ortiz", "C. Martin", "H. Berg" };

void save_default(Save *s)
{
    memset(s, 0, sizeof *s);
    s->magic = SAVE_MAGIC;
    s->version = SAVE_VERSION;
    s->credits = 6000;
    s->owned[0] = 1;
    for (int i = 0; i < NCARS; i++) s->paint[i] = (uint8_t)car_models[i].paint;
    s->champ = -1;
    s->aids.abs = 1; s->aids.tcs = 1; s->aids.esp = 1; s->aids.line = 1; s->aids.auto_gear = 1;
    s->aids.brake_aid = 1; s->aids.steer_aid = 0;
    s->camera = 0; s->laps = 3; s->difficulty = 1; s->opponents = 5; s->sound = 1; s->ghost = 1;
    s->quick_car = 3; s->quick_paint = car_models[3].paint; s->quick_track = 0;
    s->radio = 1; s->music = 1; s->volume = 8;
}

static uint32_t checksum(const Save *s)
{
    const uint8_t *p = (const uint8_t *)s;
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < offsetof(Save, checksum); i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

static void path_of(char *buf, int len, const char *name) { snprintf(buf, len, "%s%s", p_save_dir(), name); }

/* disposition de la version 1 (6 circuits, 8 voitures, 5 championnats) : sert à reprendre une ancienne sauvegarde */
typedef struct {
    uint32_t magic, version;
    int32_t credits;
    uint8_t owned[8];
    uint8_t up[8][UP_COUNT];
    uint8_t paint[8];
    uint8_t car;
    uint8_t licences;
    int8_t champ;
    uint8_t champ_race, champ_car;
    uint16_t champ_pts[MAX_CARS];
    uint8_t trophy[5];
    uint32_t record_ms[6];
    uint8_t record_car[6];
    Aids aids;
    uint8_t camera, laps, difficulty, opponents, sound, ghost, quick_car, quick_paint, quick_track;
    uint32_t races, wins;
    uint32_t checksum;
} SaveV1;

static uint32_t checksum1(const SaveV1 *s)
{
    const uint8_t *p = (const uint8_t *)s;
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < offsetof(SaveV1, checksum); i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

static void migrate_v1(Save *s, const SaveV1 *o)
{
    save_default(s);
    s->credits = o->credits;
    for (int i = 0; i < 8; i++) {
        s->owned[i] = o->owned[i];
        memcpy(s->up[i], o->up[i], UP_COUNT);
        s->paint[i] = o->paint[i];
    }
    s->car = o->car; s->licences = o->licences; s->champ = o->champ; s->champ_race = o->champ_race; s->champ_car = o->champ_car;
    memcpy(s->champ_pts, o->champ_pts, sizeof s->champ_pts);
    memcpy(s->trophy, o->trophy, 5);
    memcpy(s->record_ms, o->record_ms, sizeof o->record_ms);
    memcpy(s->record_car, o->record_car, sizeof o->record_car);
    s->aids = o->aids;
    s->aids.brake_aid = 1;                 /* la conduite est devenue plus facile : l'aide au freinage aide toujours */
    s->camera = o->camera; s->laps = o->laps; s->difficulty = o->difficulty; s->opponents = o->opponents;
    s->sound = o->sound; s->ghost = o->ghost; s->quick_car = o->quick_car; s->quick_paint = o->quick_paint; s->quick_track = o->quick_track;
    s->races = o->races; s->wins = o->wins;
}

static int read_file(Save *s, const char *name)
{
    char path[256];
    path_of(path, sizeof path, name);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    int ok = 0;
    if (size == (long)sizeof(Save)) {
        Save t;
        ok = fread(&t, 1, sizeof t, f) == sizeof t && t.magic == SAVE_MAGIC && t.version == SAVE_VERSION && t.checksum == checksum(&t);
        if (ok) *s = t;
    } else if (size == (long)sizeof(SaveV1)) {
        SaveV1 o;
        ok = fread(&o, 1, sizeof o, f) == sizeof o && o.magic == SAVE_MAGIC && o.version == 1 && o.checksum == checksum1(&o);
        if (ok) migrate_v1(s, &o);
    }
    fclose(f);
    return ok;
}

void save_load(Save *s)
{
    if (!read_file(s, "sauvegarde.bin") && !read_file(s, "sauvegarde.bak")) save_default(s);
    if (s->car >= NCARS) s->car = 0;
    if (s->quick_car >= NCARS) s->quick_car = 0;
    if (s->quick_track >= NCIRCUITS) s->quick_track = 0;
    if (s->radio > 4) s->radio = 1;
    if (s->volume > 10) s->volume = 8;
    if (s->hw_track >= NHIGHWAYS) s->hw_track = 0;
    if (s->weather > 1) s->weather = 0;
    if (s->laps < 1 || s->laps > 10) s->laps = 3;
    if (s->champ >= NCHAMPS) s->champ = -1;
}

static int write_file(const Save *s, const char *name)
{
    char path[256];
    path_of(path, sizeof path, name);
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    int ok = fwrite(s, 1, sizeof *s, f) == sizeof *s;
    if (fclose(f) != 0) ok = 0;
    return ok;
}

/* deux copies écrites l'une après l'autre : il en reste toujours une valide */
int save_write(Save *s)
{
    s->checksum = checksum(s);
    int a = write_file(s, "sauvegarde.bak");
    int b = write_file(s, "sauvegarde.bin");
    return a || b;
}

int licence_level(const Save *s)
{
    if ((s->licences & 0x03) != 0x03) return 0;
    if ((s->licences & 0x0C) != 0x0C) return 1;
    if ((s->licences & 0x30) != 0x30) return 2;
    return 3;
}

const char *licence_name(int level)
{
    static const char *n[4] = { "Aucun", "Permis B", "Permis A", "Permis S" };
    return n[level & 3];
}

void make_opponent(Entrant *e, int index, int pp_target, int pp_max, int seed)
{
    int cand[NCARS], n = 0;
    for (int m = 0; m < NCARS; m++) {
        int pp = car_base_pp(m);
        if (pp <= pp_max && pp <= pp_target + 25 && pp >= pp_target - 125) cand[n++] = m;
    }
    if (!n) {
        int best = 0, bd = 1 << 30;
        for (int m = 0; m < NCARS; m++) {
            int pp = car_base_pp(m), d = abs(pp - pp_target);
            if (pp <= pp_max && d < bd) { bd = d; best = m; }
        }
        cand[n++] = best;
    }
    int m = cand[(index + seed) % n];
    memset(e, 0, sizeof *e);
    e->model = m;
    e->paint = (index * 3 + seed + 1) % NLOOKS;
    e->name = driver_names[(index + seed * 3) % 10];
    static const int order[] = { UP_ENGINE, UP_TIRES, UP_WEIGHT, UP_ENGINE, UP_BRAKES, UP_TIRES, UP_WEIGHT, UP_AERO, UP_ENGINE, UP_TIRES, UP_WEIGHT, UP_BRAKES, UP_AERO };
    int goal = pp_target + ((index * 7) % 17) - 8;
    if (goal > pp_max) goal = pp_max;
    for (int k = 0; k < (int)(sizeof order / sizeof *order); k++) {
        CarSpec sp;
        e->up[order[k]]++;
        car_spec(m, e->up, &sp);
        if (car_pp(&sp) > goal) { e->up[order[k]]--; break; }
    }
}
