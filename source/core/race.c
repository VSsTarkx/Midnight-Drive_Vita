#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "race.h"

const LicenceDef licences[NLICENCES] = {
    { "B-1  Arrancada e frenagem", "Acelere e pare dentro da zona verde", 0, 0, 1, 10, 255, 32, 1.30f, 2000 },
    { "B-2  Primeiras curvas", "Chegue ao final sem sair da pista", 0, 0, 0, 200, 460, 0, 1.20f, 2000 },
    { "A-1  Sequencia de curvas", "Atravesse a floresta antes do tempo acabar", 1, 1, 0, 40, 780, 0, 1.15f, 5000 },
    { "A-2  Frenagem forte", "Velocidade maxima e parada na zona verde", 3, 3, 1, 20, 400, 24, 1.20f, 5000 },
    { "S-1  Passo do Lince", "Subida na neve: seja preciso", 4, 3, 0, 20, 950, 0, 1.12f, 10000 },
    { "S-2  Volta perfeita", "Uma volta completa em Neon City", 5, 6, 0, 0, -1, 0, 1.12f, 10000 },
};

static float hashr(int a)
{
    unsigned h = (unsigned)a * 2654435761u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    return (h & 0xFFFF) / 65535.0f;
}

void ghost_path(char *buf, int len, int track) { snprintf(buf, len, "%sfantome_%d.bin", p_save_dir(), track); }

int ghost_load(Ghost *g, int track)
{
    char path[256];
    ghost_path(path, sizeof path, track);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    int ok = fread(g, 1, sizeof *g, f) == sizeof *g && g->magic == GHOST_MAGIC && g->nframes > 0 && g->nframes <= GHOST_MAX && g->nsplits > 0 && g->nsplits <= MAX_SEG
             && g->model >= 0 && g->model < NCARS && g->paint >= 0 && g->paint < NLOOKS;
    fclose(f);
    return ok;
}

void ghost_save(const Ghost *g, int track)
{
    char path[256];
    ghost_path(path, sizeof path, track);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fwrite(g, 1, sizeof *g, f);
    fclose(f);
}

static void message(Race *r, const char *s, uint32_t col, float dur)
{
    snprintf(r->msg, sizeof r->msg, "%s", s);
    r->msg_col = col;
    r->msg_time = dur;
}

/* ------------------------------------------------------------ pilote auto */
static void ai_accelerate(const CarSpec *sp, float *speed, float target, float grip, float power, float dt)
{
    float v = *speed;
    float A = sp->grip * grip * PACE_GRIP * 9.81f * (1 + sp->downforce * v * v);
    if (v < target) {
        float a = car_engine_force(sp, v, car_best_gear(sp, v)) * power / sp->mass;
        float frac = sp->drive == DRIVE_FWD ? 0.62f : sp->drive == DRIVE_RWD ? 0.70f : 0.95f;
        if (a > A * frac) a = A * frac;
        a -= (sp->cd * v * v + sp->crr * sp->mass * 9.81f) / sp->mass;
        v += a * dt;
        if (v > target) v = target;
    } else {
        v -= sp->brake * A * 0.95f * dt;
        if (v < target) v = target;
    }
    *speed = v < 0 ? 0 : v;
}

static const float diff_grip[4] = { 0.76f, 0.85f, 0.93f, 1.00f };
static const float diff_power[4] = { 0.82f, 0.91f, 0.99f, 1.04f };

static float ideal_time(const Track *t, const CarSpec *sp, const float *prof, float s0, float len, int stop, float zone)
{
    float d = 0, v = 0, time = 0, dt = 1.0f / 60;
    float end = stop ? len + zone * 0.4f : len;
    while (d < end && time < 400) {
        float target = prof[(track_index(t, s0 + d) + 1) % t->n];
        if (stop) {
            float rest = end - d;
            float vs = sqrtf(2 * sp->brake * sp->grip * PACE_GRIP * 9.81f * 0.78f * (rest > 0 ? rest : 0)) + 0.6f;
            if (vs < target) target = vs;
        }
        ai_accelerate(sp, &v, target, 0.95f, 1.0f, dt);
        d += v * dt;
        time += dt;
        if (stop && end - d < 0.5f) break;
    }
    return time + (stop ? 0.5f : 0);
}

float race_ideal_lap(const Track *t, const CarSpec *sp)
{
    float *prof = malloc(t->n * sizeof(float));
    track_speed_profile(t, sp, 0.95f, prof);
    float d = 0, v = prof[0], time = 0, dt = 1.0f / 30, mark = 0;
    while (d < 2 * t->length && time < 900) {
        ai_accelerate(sp, &v, prof[(track_index(t, d) + 1) % t->n], 0.95f, 1.0f, dt);
        d += v * dt;
        time += dt;
        if (!mark && d >= t->length) mark = time;
    }
    free(prof);
    return time - mark;
}

float licence_time_limit(int id, const Track *t)
{
    const LicenceDef *l = &licences[id];
    CarSpec sp;
    car_spec(l->car, NULL, &sp);
    float *prof = malloc(t->n * sizeof(float));
    track_speed_profile(t, &sp, 0.95f, prof);
    float len = l->len < 0 ? t->length : l->len;
    float time = ideal_time(t, &sp, prof, l->s0, len, l->stop, l->zone) * l->margin;
    free(prof);
    return floorf(time * 10 + 1) / 10.0f;
}

/* ------------------------------------------------------------ départ */
static void setup_racer(Racer *c, const Entrant *e, const Track *t, float grip)
{
    c->model = e->model; c->paint = e->paint; c->name = e->name;
    car_spec(e->model, e->up, &c->spec);
    car_gfx_build(&c->gfx, e->model, e->paint);
    c->profile = malloc(t->n * sizeof(float));
    track_speed_profile(t, &c->spec, grip, c->profile);
}

static void place_racer(Race *r, Racer *c)
{
    const Track *t = r->track;
    float s = track_wrap(t, (r->set.mode == RM_LICENCE ? licences[r->set.licence].s0 : 0) + c->dist);
    c->pos = track_point(t, s, c->lat);
    float slope = (track_point(t, s + 2.5f, 0).y - track_point(t, s - 2.5f, 0).y) / 5.0f;
    c->pitch = atanf(slope);
    float v = c->speed > 6 ? c->speed : 6;
    c->yaw = track_yaw(t, s) - atanf(c->lat_vel / v);
}

void race_free(Race *r)
{
    for (int i = 0; i < MAX_CARS; i++) {
        car_gfx_free(&r->car[i].gfx);
        free(r->car[i].profile);
    }
    for (int i = 0; i < NTMODELS; i++) car_gfx_free(&r->tgfx[i]);
    free(r->player_profile);
    free(r->ghost_best);
    free(r->ghost_rec);
    memset(r, 0, sizeof *r);
}

static void traffic_init(Race *r);

void race_start(Race *r, const RaceSetup *set, Track *t)
{
    int cam = r->cam;
    race_free(r);
    r->cam = cam;
    r->set = *set;
    r->track = t;
    r->ncars = set->ncars < 1 ? 1 : (set->ncars > MAX_CARS ? MAX_CARS : set->ncars);
    r->laps = set->laps;
    int d = set->difficulty & 3;
    r->countdown = (set->mode == RM_DEMO || set->mode == RM_HIGHWAY) ? 0.01f : 3.99f;
    int hw_wx = set->weather;
    if (set->mode == RM_HIGHWAY && set->track - NCIRCUITS >= 2)
    hw_wx = (set->track - NCIRCUITS == 3) ? 3 : 2;
    weather_init(&r->weather, set->weather, 7919u * (unsigned)(set->track + 3) + 17u);
    if (set->mode == RM_HIGHWAY) { r->ncars = 1; r->laps = 9999; }
    r->lap_valid = 1;
    r->fov = 62;

    for (int i = 0; i < r->ncars; i++) {
        Racer *c = &r->car[i];
        const Entrant *e = i == 0 ? &set->player : &set->opp[i - 1];
        float grip = i == 0 ? 0.95f : diff_grip[d];
        if (set->mode == RM_DEMO) grip = 0.9f;
        setup_racer(c, e, t, grip);
    }
    r->player_profile = malloc(t->n * sizeof(float));
    track_speed_profile(t, &r->car[0].spec, 0.90f, r->player_profile);

    /* grille : le joueur occupe la case choisie, les autres remplissent le reste */
    int slot = set->grid_slot;
    if (slot < 0 || slot >= r->ncars) slot = r->ncars - 1;
    int k = 0;
    for (int i = 0; i < r->ncars; i++) {
        int pos;
        if (i == 0) pos = slot;
        else { if (k == slot) k++; pos = k++; }
        Racer *c = &r->car[i];
        c->dist = -(7.0f + pos * 6.5f);
        c->lat = (pos & 1) ? -2.8f : 2.8f;
        c->lane = (hashr(i * 77 + set->track) - 0.5f) * 1.2f;
        c->delay = 0.05f + hashr(i * 31 + 5) * 0.35f;
    }
    if (set->mode == RM_TIME) { r->car[0].dist = -110; r->car[0].lat = 0; }
    if (set->mode == RM_HIGHWAY) { r->car[0].dist = 0; r->car[0].lat = hw_lane_lat(2); }
    if (set->mode == RM_LICENCE) {
        r->car[0].dist = 0; r->car[0].lat = 0;
        r->lic_limit = licence_time_limit(set->licence, t);
    }
    if (set->mode == RM_DEMO)
        for (int i = 0; i < r->ncars; i++) r->car[i].dist = 200 - i * 14.0f;

    for (int i = 0; i < r->ncars; i++) place_racer(r, &r->car[i]);
    float s0 = (set->mode == RM_LICENCE ? licences[set->licence].s0 : 0) + r->car[0].dist;
    car_reset(&r->phys, t, track_wrap(t, s0), r->car[0].lat);
    r->cam_yaw = r->phys.yaw;
    r->next_line = r->car[0].dist < 0 ? 0 : 1;
    if (set->mode == RM_HIGHWAY) {
        Car *p = &r->phys;
        float v0 = 28.0f;
        p->vx = sinf(p->yaw) * v0; p->vz = cosf(p->yaw) * v0; p->vf = v0;
        p->gear = car_best_gear(&r->car[0].spec, v0);
        p->rpm = 0.5f;
        r->car[0].speed = v0;
        r->hw_swaps = track_swaps(t);
        traffic_init(r);
    }

    if (set->mode == RM_TIME) {
        r->ghost_best = calloc(1, sizeof(Ghost));
        r->ghost_rec = calloc(1, sizeof(Ghost));
        if (r->ghost_best && ghost_load(r->ghost_best, set->track) && r->ghost_best->nsplits == t->n) {
            r->has_ghost = 1;
            car_gfx_build(&r->car[1].gfx, r->ghost_best->model, r->ghost_best->paint);
        }
    }
    race_camera(r, 1.0f);
}

void race_reset_player(Race *r)
{
    Car *p = &r->phys;
    float s = p->s;
    car_reset(p, r->track, s, 0);
    r->cam_yaw = p->yaw;
    r->lap_valid = 0;
}

int race_player_rank(const Race *r)
{
    const Racer *me = &r->car[0];
    int rank = 1;
    for (int i = 1; i < r->ncars; i++) {
        const Racer *c = &r->car[i];
        if (me->finished) { if (c->finished && c->finish_time < me->finish_time) rank++; }
        else if (c->finished || c->dist > me->dist) rank++;
    }
    return rank;
}

/* ------------------------------------------------------------ simulation */
static float rel_s(const Track *t, float a, float b)
{
    float d = fmodf(a - b, t->length);
    if (d > t->length / 2) d -= t->length;
    if (d < -t->length / 2) d += t->length;
    return d;
}

static void ai_step(Race *r, int i, float dt)
{
    const Track *t = r->track;
    Racer *c = &r->car[i];
    float s = track_wrap(t, c->dist);
    const Seg *g = &t->seg[track_index(t, s)];
    int d = r->set.difficulty & 3;
    float target = c->profile[(track_index(t, s) + 1) % t->n];
    float power = diff_power[d];
    if (r->set.mode == RM_DEMO) power = 0.9f;
    /* léger élastique pour garder la course vivante aux niveaux faciles */
    if (r->set.mode != RM_DEMO && !r->car[0].finished) {
        float gap = c->dist - r->car[0].dist;
        if (d < 2 && gap > 90) { target *= d == 0 ? 0.90f : 0.95f; power *= 0.92f; }
        else if (gap < -120) power *= 1.05f;
    }
    if (c->finished) target *= 0.6f;

    float want = track_line(t, s + 7) * 0.93f + c->lane * 0.6f;
    float lim = g->w - 1.15f;
    for (int j = 0; j < r->ncars; j++) {
        if (j == i) continue;
        const Racer *o = &r->car[j];
        float ahead = rel_s(t, o->dist, c->dist);
        if (ahead > -2 && ahead < 7 + c->speed * 0.35f && fabsf(o->lat - c->lat) < 2.5f && o->speed < c->speed + 2) {
            float a = o->lat - 2.9f, b = o->lat + 2.9f;
            int oa = a > -lim, ob = b < lim;
            if (oa && ob) want = fabsf(a - want) < fabsf(b - want) ? a : b;
            else if (oa) want = a;
            else if (ob) want = b;
            if (ahead > 0 && ahead < 8 && fabsf(o->lat - c->lat) < 1.9f && target > o->speed + 0.5f) target = o->speed + (ahead - 5.0f) * 1.2f;
        }
    }
    want = clampf(want, -lim, lim);

    if (r->started && r->time >= c->delay) {
        ai_accelerate(&c->spec, &c->speed, target, diff_grip[d], power, dt);
        float rate = 1.2f + c->speed * 0.075f;
        float desired_vel = clampf((want - c->lat) * 2.2f, -rate, rate);
        c->lat_vel += (desired_vel - c->lat_vel) * clampf(dt * 8.0f, 0.0f, 1.0f);
        float nl = clampf(c->lat + c->lat_vel * dt, -(g->w - 0.9f), g->w - 0.9f);
        c->lat = nl;


        c->dist += c->speed * dt;
    }
    c->wheel_angle = fmodf(c->wheel_angle + c->speed * dt / 0.33f, 2 * PI_F);
    c->steer_vis = clampf(g->curv * 25 + c->lat_vel * 0.08f, -1, 1);
    c->roll = clampf(-g->curv * c->speed * c->speed * 0.0016f, -0.045f, 0.045f);
    place_racer(r, c);
}

static void collide(Race *r)
{
    const Track *t = r->track;
    Car *p = &r->phys;
    Racer *me = &r->car[0];
    for (int i = 1; i < r->ncars; i++) {
        Racer *a = &r->car[i];
        float rs = rel_s(t, a->dist, me->dist), dl = a->lat - p->lat;
        float ns = (car_models[a->model].len + car_models[me->model].len) * 0.49f;
        float nl = car_models[a->model].half_w + car_models[me->model].half_w + 0.08f;
        if (fabsf(rs) >= ns || fabsf(dl) >= nl) continue;
        float os = ns - fabsf(rs), ol = nl - fabsf(dl);
        const Seg *g = &t->seg[p->seg];
        float vt = p->vx * g->t.x + p->vz * g->t.z, vn = p->vx * g->n.x + p->vz * g->n.z;
        if (ol < os * 0.9f) {
            float sg = dl >= 0 ? 1.0f : -1.0f;
            float sep = ol * 0.35f;
            a->lat += sg * sep;
            a->lat_vel = sg * 1.2f;
            p->pos.x -= g->n.x * sg * sep; p->pos.z -= g->n.z * sg * sep;
            p->lat -= sg * sep;
            if (vn * sg > 0) { p->vx -= g->n.x * vn * 0.65f; p->vz -= g->n.z * vn * 0.65f; }
            if (fabsf(vn) > 2.5f) r->shake = 0.12f;
        } else if (rs > 0) {
            float diff = vt - a->speed;
            if (diff > 0) {
                p->vx -= g->t.x * diff * 0.55f; p->vz -= g->t.z * diff * 0.55f;
                a->speed += diff * 0.35f;
                if (diff > 4.0f) r->shake = 0.20f;
            }
            float push = os * 0.35f;
            p->pos.x -= g->t.x * push; p->pos.z -= g->t.z * push;
            p->s = track_wrap(t, p->s - push);
            me->dist -= push;
            a->dist += os * 0.25f;
        } else {
            float diff = a->speed - vt;
            if (diff > 0) {
                a->speed -= diff * 0.65f;
                p->vx += g->t.x * diff * 0.25f; p->vz += g->t.z * diff * 0.25f;
            }
            a->dist -= os * 0.5f;
        }
    }
    for (int i = 1; i < r->ncars; i++)
        for (int j = i + 1; j < r->ncars; j++) {
            Racer *a = &r->car[i], *b = &r->car[j];
            float rs = rel_s(t, a->dist, b->dist), dl = a->lat - b->lat;
            if (fabsf(rs) < 4.2f && fabsf(dl) < 1.9f) {
                float push = (1.9f - fabsf(dl)) * 0.08f * (dl >= 0 ? 1 : -1);
                a->lat += push; b->lat -= push;
                if (fabsf(dl) < 1.2f) { Racer *back = rs < 0 ? a : b; back->speed *= 0.995f; }
            }
        }
}

static void spawn(Race *r, V3 p, uint32_t col, float size)
{
    Particle *q = &r->part[r->next_part++ % NPARTS];
    int k = r->next_part * 7;
    q->p = p;
    q->v = v3((hashr(k) - 0.5f) * 1.6f, 0.8f + hashr(k + 1), (hashr(k + 2) - 0.5f) * 1.6f);
    q->life = q->max = 0.55f + hashr(k + 3) * 0.3f;
    q->size = size;
    q->col = col;
}

static void player_effects(Race *r, float dt)
{
    Car *p = &r->phys;
    const Track *t = r->track;
    float v = fabsf(p->vf);
    int smoke = p->slip > 0.17f || (p->spinning && v < 25);
    int dust = p->offroad && v > 6;
    if ((smoke || dust) && ((int)(r->time * 60) % 2 == 0)) {
        float fx = sinf(p->yaw), fz = cosf(p->yaw);
        float side = ((int)(r->time * 30) & 1) ? 0.75f : -0.75f;
        V3 q = v3(p->pos.x - fx * 1.5f - fz * side, p->pos.y + 0.25f, p->pos.z - fz * 1.5f + fx * side);
        uint32_t col = dust ? col_mix(t->def->far_ground, WHITE, 0.2f) : RGB(215, 215, 220);
        spawn(r, q, col, dust ? 0.55f : 0.45f);
    }
    for (int i = 0; i < NPARTS; i++) {
        Particle *q = &r->part[i];
        if (q->life <= 0) continue;
        q->life -= dt;
        q->p = vadd(q->p, vmul(q->v, dt));
        q->size += dt * 1.8f;
    }
    if (p->wall_hit > 3) r->shake = clampf(p->wall_hit * 0.03f, 0.1f, 0.4f);
    if (p->kerb && v > 10) r->shake = r->shake > 0.045f ? r->shake : 0.045f;
    if (p->offroad && v > 10) r->shake = r->shake > 0.07f ? r->shake : 0.07f;
    r->shake *= 1 - clampf(dt * 5, 0, 1);
}

static void finish_lap(Race *r)
{
    const Track *t = r->track;
    Racer *me = &r->car[0];
    float lap = r->time - r->lap_start;
    r->lap_start = r->time;
    r->last_lap = lap;
    r->last_lap_flash = 4;
    if (r->nlap_times < 64) r->lap_times[r->nlap_times++] = lap;
    me->laps_done++;
    int valid = r->lap_valid;
    int best = valid && (r->best_lap <= 0 || lap < r->best_lap);
       if (r->set.mode == RM_TIME) {
        Ghost *rec = r->ghost_rec;
        if (!valid) message(r, "Volta invalida", ACCENT, 2.5f);
        else if (best) message(r, "Melhor volta!", GOLD, 2.5f);
        if (valid && rec && rec->nframes > 0) {
            uint32_t ms = (uint32_t)(lap * 1000 + 0.5f);
            if (!r->has_ghost || ms < r->ghost_best->ms) {
                rec->magic = GHOST_MAGIC; rec->ms = ms; rec->model = me->model; rec->paint = me->paint; rec->nsplits = t->n;
                for (int i = r->next_split; i < t->n; i++) rec->split[i] = lap;
                *r->ghost_best = *rec;
                r->has_ghost = 1;
                car_gfx_build(&r->car[1].gfx, rec->model, rec->paint);
                ghost_save(r->ghost_best, r->set.track);
                r->new_record = 1;
                message(r, "NOVO RECORDE!", GOLD, 3.0f);
            }
        }
        if (rec) rec->nframes = 0;
        r->next_split = 0;
    }
    if (best) r->best_lap = lap;
        if (r->new_record) r->trophy_mask |= (1u << 13);
    if (r->set.mode != RM_TIME && r->set.mode != RM_DEMO && me->laps_done >= r->laps && race_player_rank(r) == 1)
        r->trophy_mask |= (1u << 6);
    if (r->set.mode != RM_TIME && r->set.mode != RM_DEMO) {
        if (me->laps_done >= r->laps) {
            me->finished = 1;
            me->finish_time = r->time;
            r->over = 1;
            r->tv = 1;
            message(r, "CHEGADA!", GOLD, 3.0f);
            p_audio_beep(1320, 0.5f, 0.5f);
        } else if (me->laps_done == r->laps - 1) { message(r, "Ultima volta!", GOLD, 2.2f); p_audio_beep(990, 0.2f, 0.4f); }
        else if (best && me->laps_done > 1) message(r, "Melhor volta!", CYAN, 2.0f);
    }

    r->lap_valid = 1;
    r->offtime = 0;
}

static void ghost_record(Race *r)
{
    const Track *t = r->track;
    Car *p = &r->phys;
    Ghost *rec = r->ghost_rec;
    if (!rec || r->next_line < 1) return;
    float lt = r->time - r->lap_start;
    while (rec->nframes < GHOST_MAX && rec->nframes <= (int)(lt * GHOST_HZ)) {
        GFrame *f = &rec->f[rec->nframes++];
        f->x = p->pos.x; f->y = p->pos.y; f->z = p->pos.z; f->yaw = p->yaw;
    }
    float into = r->car[0].dist - (r->next_line - 1) * t->length;
    while (r->next_split < t->n && into >= r->next_split * t->ds) {
        rec->split[r->next_split] = lt;
        if (r->has_ghost && r->next_split > 3 && r->next_split % 12 == 0) {
            r->delta = lt - r->ghost_best->split[r->next_split];
            r->delta_time = 2.5f;
        }
        r->next_split++;
    }
}

static void licence_check(Race *r, float dt)
{
    const LicenceDef *l = &licences[r->set.licence];
    Car *p = &r->phys;
    if (r->lic_result) return;
    float d = r->car[0].dist, len = l->len < 0 ? r->track->length : l->len;
    float v = sqrtf(p->vx * p->vx + p->vz * p->vz);
       if (p->offroad) r->offtotal += dt;
    if (r->offtotal > 1.0f) { r->lic_result = 2; r->lic_reason = "Saiu da pista"; }
    else if (p->wall_hit > 5) { r->lic_result = 2; r->lic_reason = "Batida na barreira"; }
    else if (r->time > r->lic_limit) { r->lic_result = 2; r->lic_reason = "Tempo esgotado"; }
    else if (l->stop) {
        if (d > len + l->zone + 1) { r->lic_result = 2; r->lic_reason = "Passou da zona"; }
        else if (d >= len && v < 0.7f) r->lic_result = 1;
    } else if (d >= len) r->lic_result = 1;
    if (r->lic_result) {
        if (r->lic_result == 1 && r->set.licence == 5) r->trophy_mask |= (1u << 14);
        r->lic_time = r->time;
        r->over = 1;
        message(r, r->lic_result == 1 ? "APROVADO!" : "REPROVADO", r->lic_result == 1 ? GREEN : ACCENT, 5);
        p_audio_beep(r->lic_result == 1 ? 1320 : 220, 0.4f, 0.5f);
    }
}


/* ------------------------------------------------------------ circulation d'autoroute */
static const struct { int model, paint; } tm_tab[NTMODELS] = {
    { 0, 0 }, { 0, 2 }, { 1, 7 }, { 1, 6 }, { 4, 3 }, { 4, 6 }, { 5, 1 }, { 5, 7 }, { 8, 4 }, { 9, 5 }, { 10, 7 }, { 11, 7 }
};
static const int lane_pick[4][8] = {
    { 2, 3, 6, 7, 5, 9, 4, 6 }, { 2, 7, 6, 4, 0, 9, 8, 3 }, { 0, 1, 8, 2, 3, 10, 4, 7 }, { 11, 11, 10, 0, 1, 8, 10, 5 }
};
static const float lane_lo[4] = { 46, 37, 29, 22 }, lane_hi[4] = { 55, 43, 35, 27 };

float hw_lane_lat(int lane) { return (lane - 1.5f) * 3.8f; }

/* l'autoroute procédurale a 2, 3 ou 4 voies selon la branche */
static int lanes_at(const Track *t, float s)
{
    int l = t->seg[track_index(t, s)].lanes;
    return l < 2 ? 4 : (l > 4 ? 4 : l);
}
static float lane_lat_n(int nl, int lane) { return (lane - (nl - 1) * 0.5f) * 3.8f; }
/* classe de vitesse (0 = voie de gauche, rapide ... 3 = voie de droite, lente) */
static int lane_class(int nl, int lane)
{
    static const signed char c[5][4] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 1, 3, 0, 0 }, { 0, 2, 3, 0 }, { 0, 1, 2, 3 } };
    return c[nl][lane];
}

static float trnd(Race *r)
{
    r->rng = r->rng * 1664525u + 1013904223u;
    return ((r->rng >> 8) & 0xFFFF) / 65535.0f;
}

static int lane_clear(const Race *r, const Vehicle *self, int lane, float s, float ahead, float behind)
{
    const Track *t = r->track;
    float ll = lane_lat_n(lanes_at(t, s), lane);
    for (int i = 0; i < MAX_TRAFFIC; i++) {
        const Vehicle *o = &r->traffic[i];
        if (!o->active || o == self) continue;
        if (fabsf(o->lat - ll) > 2.6f && fabsf(o->lat_target - ll) > 2.6f) continue;
        float d = rel_s(t, o->s, s);
        if (d > -behind && d < ahead) return 0;
    }
    if (fabsf(r->phys.lat - ll) < 2.6f) {
        float d = rel_s(t, r->phys.s, s);
        if (d > -behind && d < ahead) return 0;
    }
    return 1;
}

static void place_vehicle(const Race *r, Vehicle *v)
{
    const Track *t = r->track;
    v->pos = track_point(t, v->s, v->lat);
    float slope = (track_point(t, v->s + 2.5f, 0).y - track_point(t, v->s - 2.5f, 0).y) / 5.0f;
    v->pitch = atanf(slope);
    v->yaw = track_yaw(t, v->s) - atanf(v->lat_vel / (v->speed > 8 ? v->speed : 8)) + v->spin;
}

static void traffic_spawn(Race *r, Vehicle *v, int init)
{
    const Track *t = r->track;
    float ps = r->phys.s, pv = r->phys.vf > 15 ? r->phys.vf : 15;
    float valid = track_hw_ahead(t);       /* route déjà générée devant la voiture */
    v->active = 0;
    for (int attempt = 0; attempt < 10; attempt++) {
        float lr = trnd(r), lr2 = trnd(r), lr3 = trnd(r), lr4 = trnd(r), lr5 = trnd(r), lr6 = trnd(r);
        float off;
        if (init == 2) off = 40 + 460 * lr2;           /* après un changement de branche : devant seulement */
        else if (init) off = -70 + 560 * lr2;
        else off = 430 + 110 * lr2;
        int nl = lanes_at(t, ps + off);
        int lane = (int)(lr * nl); if (lane >= nl) lane = nl - 1;
        int cls = lane_class(nl, lane);
        int tm = lane_pick[cls][(int)(lr3 * 7.99f)];
        if (tm == 11 && cls < 2) { lane = nl - 1; cls = lane_class(nl, lane); }
        float cruise = lane_lo[cls] + (lane_hi[cls] - lane_lo[cls]) * lr4;
        if (tm == 11 && cruise > 25) cruise = 25;
        if (tm == 10 && cruise > 33) cruise = 33;
        if (!init && cruise > pv + 4 && lr5 < 0.4f) {
            off = -(92 + 15 * lr6);
            nl = lanes_at(t, ps + off);
            if (lane >= nl) lane = nl - 1;
        }
        if (off > valid - 25) continue;
        float s = ps + off;
        if (!lane_clear(r, v, lane, s, 50, 50)) continue;
        memset(v, 0, sizeof *v);
        v->active = 1; v->tm = tm; v->lane = v->home = lane;
        v->s = track_wrap(t, s); v->lat = v->lat_target = lane_lat_n(lanes_at(t, v->s), lane);
        v->cruise = cruise; v->speed = cruise * 0.97f; v->timer = 3 + 8 * trnd(r);
        place_vehicle(r, v);
        return;
    }
}

static void traffic_init(Race *r)
{
    for (int k = 0; k < NTMODELS; k++) car_gfx_build(&r->tgfx[k], tm_tab[k].model, tm_tab[k].paint);
    r->rng = 0x9E3779B9u ^ (unsigned)(r->set.track * 7919);
    for (int i = 0; i < MAX_TRAFFIC; i++) traffic_spawn(r, &r->traffic[i], 1);
}

static void traffic_step(Race *r, float dt)
{
    const Track *t = r->track;
    const Car *p = &r->phys;
    float ps = p->s;
    if (r->hw_swaps != track_swaps(t)) {
        /* la voiture a changé de branche : la route devant elle n'est plus la même, on refait la circulation */
        r->hw_swaps = track_swaps(t);
        for (int i = 0; i < MAX_TRAFFIC; i++) {
            Vehicle *v = &r->traffic[i];
            if (v->active && rel_s(t, v->s, ps) > -170) { v->active = 0; traffic_spawn(r, v, 2); }
        }
    }
    for (int i = 0; i < MAX_TRAFFIC; i++) {
        Vehicle *v = &r->traffic[i];
        if (!v->active) { traffic_spawn(r, v, 0); continue; }
        float rs = rel_s(t, v->s, ps);
        if (v->hit > 0) {                       /* véhicule percuté : il glisse, tourne puis disparaît */
            v->hit -= dt;
            v->speed = v->speed > 14 * dt ? v->speed - 14 * dt : 0;
            v->lat += v->lat_vel * dt;
            v->spin += (v->lat_vel >= 0 ? 2.4f : -2.4f) * dt;
            v->s = track_wrap(t, v->s + v->speed * dt);
            place_vehicle(r, v);
            if (v->hit <= 0) v->active = 0;
            continue;
        }
        if (rs < -110 || rs > 570) { traffic_spawn(r, v, 0); if (!v->active) continue; }
        const CarModel *m = &car_models[tm_tab[v->tm].model];
        float target = v->cruise, bestgap = 1e9f, leadv = 0;
        for (int j = 0; j < MAX_TRAFFIC; j++) {
            if (j == i || !r->traffic[j].active) continue;
            const Vehicle *o = &r->traffic[j];
            float d = rel_s(t, o->s, v->s);
            if (d <= 0 || d > 90 || fabsf(o->lat - v->lat) > 2.3f) continue;
            float gap = d - (m->len + car_models[tm_tab[o->tm].model].len) * 0.5f;
            if (gap < bestgap) { bestgap = gap; leadv = o->speed; }
        }
        {
            float d = rel_s(t, ps, v->s);
            if (d > 0 && d < 90 && fabsf(p->lat - v->lat) < 2.3f) {
                float gap = d - (m->len + car_models[r->car[0].model].len) * 0.5f;
                if (gap < bestgap) { bestgap = gap; leadv = p->vf > 0 ? p->vf : 0; }
            }
        }
        if (bestgap < 1e8f) {
            float safe = 5.0f + v->speed * 0.8f;
            if (bestgap < safe) {
                float k = clampf((bestgap - 3.0f) / (safe - 3.0f), 0, 1);
                target = target < leadv * (0.6f + 0.4f * k) ? target : leadv * (0.6f + 0.4f * k);
            }
        }
        float dv = target - v->speed;
        v->speed += clampf(dv, -9.0f * dt, 2.5f * dt);
        int nlanes = lanes_at(t, v->s);
        if (v->lane >= nlanes) v->lane = nlanes - 1;
        if (v->home >= nlanes) v->home = nlanes - 1;
        /* changement de voie : pour doubler un véhicule lent, puis retour vers sa voie d'origine */
        v->timer -= dt;
        if (v->timer <= 0) {
            v->timer = 3 + 6 * trnd(r);
            int blocked = bestgap < 60 && leadv < v->cruise - 2.5f;
            if (fabsf(v->lat - v->lat_target) < 0.3f) {
                int dir = 0;
                if (blocked) dir = trnd(r) < 0.75f ? -1 : 1;
                else if (v->lane != v->home) dir = v->home > v->lane ? 1 : -1;
                for (int k = 0; k < 2 && dir; k++) {
                    int nl = v->lane + dir;
                    if (nl >= 0 && nl < nlanes && lane_clear(r, v, nl, v->s, 45, 30)) { v->lane = nl; break; }
                    dir = blocked ? -dir : 0;
                }
            }
        }
        v->lat_target = lane_lat_n(nlanes, v->lane);
        float mv = clampf(v->lat_target - v->lat, -2.0f * dt, 2.0f * dt);
        v->lat += mv;
        v->lat_vel = mv / dt;
        v->s = track_wrap(t, v->s + v->speed * dt);
        v->wheel_angle = fmodf(v->wheel_angle + v->speed * dt / m->wheel_r, 2 * PI_F);
        place_vehicle(r, v);
    }
}

static void near_miss(Race *r)
{
    r->hw_combo = r->hw_combo_t > 0 ? (r->hw_combo < 10 ? r->hw_combo + 1 : 10) : 1;
    r->hw_combo_t = 3.5f;
    int pts = 50 * r->hw_combo;
    r->hw_near_pts += pts;
    r->hw_near++;
    r->trophy_mask |= (1u << 2);
    if (r->hw_combo >= 5) r->trophy_mask |= (1u << 3);
    if (r->hw_combo >= 10) r->trophy_mask |= (1u << 8);
    if (r->hw_combo > r->hw_combo_max) r->hw_combo_max = r->hw_combo;
    char b[48];
    snprintf(b, sizeof b, "FINA x%d   +%d", r->hw_combo, pts);
    message(r, b, r->hw_combo >= 4 ? GOLD : GREEN, 1.3f);
    p_audio_beep(880 + 110.0f * r->hw_combo, 0.08f, 0.35f);
}

static void collide_traffic(Race *r, float dt)
{
    const Track *t = r->track;
    Car *p = &r->phys;
    Racer *me = &r->car[0];
    float pv = p->vf;
    for (int i = 0; i < MAX_TRAFFIC; i++) {
        Vehicle *a = &r->traffic[i];
        if (!a->active) continue;
        if (a->cool > 0) a->cool -= dt;
        const CarModel *am = &car_models[tm_tab[a->tm].model];
        float rs = rel_s(t, a->s, me->dist), dl = a->lat - p->lat;
        float ns = (am->len + car_models[me->model].len) * 0.49f;
        float nl = am->half_w + car_models[me->model].half_w + 0.08f;
        if (fabsf(rs) < ns + 2.0f) {            /* frôlement : on mesure l'écart minimal pendant le dépassement */
            float gap = fabsf(dl) - nl;
            if (!a->in_win) { a->in_win = 1; a->gap_min = gap; }
            else if (gap < a->gap_min) a->gap_min = gap;
        } else if (a->in_win) {
            a->in_win = 0;
            if (a->gap_min > 0 && a->gap_min < 1.5f && a->hit <= 0 && a->cool <= 0 && fabsf(pv - a->speed) > 6 && pv > 22) near_miss(r);
        }
        if (a->hit > 0 || fabsf(rs) >= ns || fabsf(dl) >= nl) continue;
        float os = ns - fabsf(rs), ol = nl - fabsf(dl);
        const Seg *g = &t->seg[p->seg];
        float vt = p->vx * g->t.x + p->vz * g->t.z, vn = p->vx * g->n.x + p->vz * g->n.z;
        int fresh = a->cool <= 0;
        if (ol < os * 0.9f) {
            float sg = dl >= 0 ? 1.0f : -1.0f;
            a->lat += sg * ol * 0.55f;
            p->pos.x -= g->n.x * sg * ol * 0.45f; p->pos.z -= g->n.z * sg * ol * 0.45f;
            p->lat -= sg * ol * 0.45f;
            if (vn * sg > 0) { p->vx -= g->n.x * vn * 0.9f; p->vz -= g->n.z * vn * 0.9f; }
            if (fresh) p->yaw_rate += -sg * 0.35f;
            r->shake = 0.2f;
        } else if (rs > 0) {
            float diff = vt - a->speed;
            if (diff > 0) {
                p->vx -= g->t.x * diff * 0.72f; p->vz -= g->t.z * diff * 0.72f;
                a->speed += diff * 0.45f;
                r->shake = diff > 3 ? 0.35f : 0.15f;
                if (fresh) p->yaw_rate += clampf(-dl * 0.4f, -0.7f, 0.7f) * clampf(diff / 8, 0, 1);
                if (diff > 12) { a->hit = 2.2f; a->lat_vel = (dl >= 0 ? 1.0f : -1.0f) * (2.0f + diff * 0.1f); }
            }
            p->pos.x -= g->t.x * os * 0.6f; p->pos.z -= g->t.z * os * 0.6f;
            a->s = track_wrap(t, a->s + os * 0.4f);
        } else {
            float diff = a->speed - vt;
            if (diff > 0) {
                a->speed -= diff * 0.9f;
                p->vx += g->t.x * diff * 0.3f; p->vz += g->t.z * diff * 0.3f;
            }
            a->s = track_wrap(t, a->s - os);
            r->shake = 0.15f;
        }
            if (fresh) {
            r->hw_crashes++;
            r->hw_combo = 0; r->hw_combo_t = 0;
            message(r, "BATIDA!", ACCENT, 1.5f);
        }
        a->cool = 1.2f;
    }
}

static void highway_score(Race *r, float dt)
{
    const Car *p = &r->phys;
    r->hw_dist = r->car[0].dist > 0 ? r->car[0].dist : 0;
    r->hw_time += dt;
    float v = p->vf;
    if (v > r->hw_top) r->hw_top = v;
    if (v > 55.5f) r->hw_speed_pts += (v - 55.5f) * 0.9f * dt;
    if (r->hw_combo_t > 0) { r->hw_combo_t -= dt; if (r->hw_combo_t <= 0) r->hw_combo = 0; }
    r->hw_score = (int)(r->hw_dist * 0.1f) + r->hw_near_pts + (int)r->hw_speed_pts;
    if (r->hw_dist >= 5000.0f) r->trophy_mask |= (1u << 4);
    if (r->hw_dist >= 15000.0f) r->trophy_mask |= (1u << 9);
    if (r->set.track == NCIRCUITS + 2 && r->hw_dist >= 3000.0f) r->trophy_mask |= (1u << 5);
    if (r->set.track == NCIRCUITS + 3 && r->hw_dist >= 5000.0f) r->trophy_mask |= (1u << 10);
    if (r->hw_score >= 10000 && r->hw_crashes == 0) r->trophy_mask |= (1u << 11);
    if (r->hw_score >= 25000) r->trophy_mask |= (1u << 12);
}

void race_step(Race *r, const Controls *in, const Aids *aids, float dt)
{
    const Track *t = r->track;
    Racer *me = &r->car[0];
    Car *p = &r->phys;
    Controls ctl = *in;
    if (r->msg_time > 0) r->msg_time -= dt;
    if (r->last_lap_flash > 0) r->last_lap_flash -= dt;
    if (r->delta_time > 0) r->delta_time -= dt;
    weather_update(&r->weather, dt, p->vf, in->steer, r->cam);
    if (track_dynamic(t)) {
        /* autoroute procédurale : génère la route devant, choisit la branche, recalcule les vitesses conseillées */
        track_update(r->track, p->pos, p->s, p->lat, dt);
        track_hw_profile(t, &r->car[0].spec, 0.90f, r->player_profile);
    }

    if (!r->started) {
        int before = (int)r->countdown;
        r->countdown -= dt;
        if ((int)r->countdown != before && r->countdown > 0 && before <= 3) p_audio_beep(660, 0.15f, 0.5f);
                if (r->countdown <= 0) {
            r->started = 1;
            if (r->set.mode != RM_DEMO) { p_audio_beep(1320, 0.45f, 0.55f); message(r, "VAI!", GREEN, 1.2f); }
        } else {
            if (before == 3 && (int)r->countdown == 3) p_audio_beep(660, 0.15f, 0.5f);
            float rev = p->rpm + ((0.15f + 0.8f * in->throttle) - p->rpm) * clampf(dt * 7, 0, 1);
            p->rpm = rev;
            p->wheel_angle = 0;
            p->steer_vis = in->steer;
            me->steer_vis = in->steer;
            for (int i = 1; i < r->ncars; i++) ai_step(r, i, dt);
            race_camera(r, dt);
            return;
        }
    }
    r->time += dt;

    float prev_s = p->s;
    if (me->finished || r->set.mode == RM_DEMO) {
        /* le pilote automatique prend le volant */
        ai_step(r, 0, dt);
        V3 old = p->pos;
        p->pos = me->pos; p->yaw = me->yaw; p->pitch = me->pitch;
        p->vx = (p->pos.x - old.x) / dt; p->vz = (p->pos.z - old.z) / dt;
        p->vf = me->speed; p->vl = 0; p->slip = 0; p->offroad = 0; p->spinning = 0; p->kerb = 0; p->wall_hit = 0;
        p->s = track_wrap(t, me->dist); p->lat = me->lat; p->seg = track_index(t, p->s);
        p->wheel_angle = me->wheel_angle; p->steer_vis = me->steer_vis; p->roll = me->roll;
        p->gear = car_best_gear(&me->spec, me->speed);
        p->rpm = me->speed / me->spec.gear_top[p->gear];
        p->throttle_vis = 0.5f; p->brake_vis = 0;
    } else {
        if (r->set.mode == RM_LICENCE && r->lic_result) { ctl.throttle = 0; ctl.brake = 0.7f; ctl.steer = 0; if (fabsf(p->vf) < 1) ctl.brake = 0; }
        car_step(p, &me->spec, t, &ctl, aids, r->player_profile, dt);
        float sp_abs = fabsf(p->vf);
        if (sp_abs >= 69.44f) r->trophy_mask |= (1u << 0);
        if (sp_abs >= 83.33f) r->trophy_mask |= (1u << 1);
        if (sp_abs >= 94.44f) r->trophy_mask |= (1u << 7);
        me->dist += rel_s(t, p->s, prev_s);
        me->speed = p->vf > 0 ? p->vf : 0;
        me->lat = p->lat;
        me->pos = p->pos; me->yaw = p->yaw; me->pitch = p->pitch; me->roll = p->roll;
        me->wheel_angle = p->wheel_angle; me->steer_vis = p->steer_vis;
    }

    for (int i = 1; i < r->ncars; i++) {
        ai_step(r, i, dt);
        Racer *c = &r->car[i];
        if (r->set.mode != RM_DEMO && !c->finished && c->dist >= r->laps * t->length) {
            c->finished = 1;
            c->finish_time = r->time;
        }
    }
    if (!me->finished && r->set.mode != RM_DEMO && r->set.mode != RM_HIGHWAY) collide(r);
    if (r->set.mode == RM_HIGHWAY) { traffic_step(r, dt); collide_traffic(r, dt); highway_score(r, dt); }

    /* franchissement de la ligne */
    if (r->set.mode != RM_LICENCE && r->set.mode != RM_DEMO && r->set.mode != RM_HIGHWAY && !me->finished) {
        if (me->dist >= r->next_line * t->length) {
            if (r->next_line == 0) {
                if (r->set.mode == RM_TIME) { r->lap_start = r->time; r->lap_valid = 1; r->offtime = 0; r->next_split = 0; if (r->ghost_rec) r->ghost_rec->nframes = 0; }
            } else finish_lap(r);
            r->next_line++;
        }
        const Seg *g = &t->seg[p->seg];
        if (fabsf(p->lat) > g->w + 2.3f) {
            r->offtime += dt;
                       if (r->offtime > 0.35f && r->lap_valid && r->set.mode == RM_TIME && r->next_line > 0) {
                r->lap_valid = 0;
                message(r, "Volta invalida (fora da pista)", ACCENT, 2.0f);
            }
        }
        float along = p->vx * g->t.x + p->vz * g->t.z;
        if (along < -4) r->wrong_t += dt; else r->wrong_t = 0;
    }
    if (r->set.mode == RM_TIME) ghost_record(r);
    if (r->set.mode == RM_LICENCE) licence_check(r, dt);
    if (r->over) r->finish_clock += dt;
    if (r->set.mode != RM_DEMO) player_effects(r, dt);
    race_camera(r, dt);
}

/* ------------------------------------------------------------ caméra */
void race_camera(Race *r, float dt)
{
    const Track *t = r->track;
    const Car *p = &r->phys;
    int tv = r->tv || r->set.mode == RM_DEMO;
    if (tv) {
        int who = 0;
        if (r->set.mode == RM_DEMO) {
            r->tv_timer += dt;
            if (r->tv_timer > 11) { r->tv_timer = 0; r->tv_car = (r->tv_car + 1) % r->ncars; r->tv_slot = -1; }
            who = r->tv_car;
        }
        const Racer *c = &r->car[who];
        float s = track_wrap(t, c->dist);
        int slot = (int)((s + 45) / 150);
        float cs = slot * 150.0f;
        const Seg *g = &t->seg[track_index(t, cs)];
        int kind = (slot + t->id) % 3;
        if (kind == 2) {
            /* vue aérienne qui suit la voiture */
            float fx = sinf(c->yaw), fz = cosf(c->yaw);
            r->eye = v3(c->pos.x - fx * 9 + fz * 5, c->pos.y + 4.5f, c->pos.z - fz * 9 - fx * 5);
            r->fov = 55;
        } else {
            float side = kind ? 1.0f : -1.0f;
            float off = side * (g->w + 0.9f);
            r->eye = track_point(t, cs, off);
            r->eye.y += kind ? 4.5f : 1.8f;
            float dist = vlen(vsub(r->eye, c->pos));
            r->fov = clampf(900.0f / (dist + 5), 22, 60);
        }
        r->target = vadd(c->pos, v3(0, 0.6f, 0));
        return;
    }
    const CarModel *m = &car_models[r->car[0].model];
    float v = sqrtf(p->vx * p->vx + p->vz * p->vz);
    float want = p->yaw;
    if (v > 6 && p->vf > 0) want = p->yaw - atan2f(p->vl, p->vf) * 0.45f;
    r->cam_yaw = wrap_angle(r->cam_yaw + wrap_angle(want - r->cam_yaw) * clampf(dt * 6.5f, 0, 1));
    float yaw = r->cam <= 1 ? r->cam_yaw : p->yaw;
    float fx = sinf(yaw), fz = cosf(yaw);
    if (r->rear_view) { fx = -fx; fz = -fz; }
    float shk = r->shake * sinf(r->time * 83.0f) * 0.35f;
    float spd_k = clampf((v - 25.0f) / 65.0f, 0.0f, 1.0f);
    r->fov = 58.0f + spd_k * 18.0f;
    if (r->cam <= 1) {
        float dist = (r->cam ? 8.8f : 6.0f) + (m->len - 4.0f) * 0.5f, h = r->cam ? 3.3f : 2.15f;
        V3 eye = v3(p->pos.x - fx * dist, p->pos.y + h, p->pos.z - fz * dist);
        float gy = track_point(t, p->s + (r->rear_view ? dist : -dist), 0).y + h * 0.75f;
        if (eye.y < gy) eye.y = gy;
        eye.y += shk * 0.4f;
        r->eye = eye;
        r->target = v3(p->pos.x + fx * 3.5f, p->pos.y + 0.95f + shk * 0.2f, p->pos.z + fz * 3.5f);
    } else {
        float fwd = r->cam == 2 ? 0.55f : -0.15f;
        float h = r->cam == 2 ? m->belt_h + 0.28f : m->roof_h - 0.10f;
        if (r->rear_view) fwd = -fwd - m->len * 0.45f;
        r->eye = v3(p->pos.x + fx * fwd, p->pos.y + h + shk * 0.25f, p->pos.z + fz * fwd);
        float pit = r->rear_view ? -p->pitch : p->pitch;
        r->target = v3(r->eye.x + fx * 12, r->eye.y + sinf(pit) * 12 - 0.65f, r->eye.z + fz * 12);
        r->fov += 3;
    }
}

/* ------------------------------------------------------------ rendu 3D */
void draw_car(const CarGfx *g, const Mat34 *view, V3 pos, float yaw, float pitch, float roll, float steer, float spin, uint32_t tint, int wheels_only_front)
{
    Mat34 t = m_translate(pos.x, pos.y, pos.z), ry = m_rot_y(yaw), rx = m_rot_x(-pitch), rz = m_rot_z(roll);
    Mat34 a = m_mul(&t, &ry), model = m_mul(&a, &rx);
    Mat34 body = m_mul(&model, &rz);
    Mat34 mv = m_mul(view, &body);
    p_draw_mesh(g->body, 0, g->nbody, &mv, tint);
    for (int s = -1; s <= 1; s += 2)
        for (int f = -1; f <= 1; f += 2) {
            if (wheels_only_front && f < 0) continue;
            Mat34 wt = m_translate(s * g->wx, g->wr, f * g->wz), st = m_rot_y(f > 0 ? -steer * 0.42f : 0), sp = m_rot_x(spin), fl = m_rot_y(s < 0 ? PI_F : 0);
            Mat34 q = m_mul(&model, &wt), q2 = m_mul(&q, &st), q3 = m_mul(&q2, &sp), q4 = m_mul(&q3, &fl);
            Mat34 wmv = m_mul(view, &q4);
            p_draw_mesh(g->wheel, 0, g->nwheel, &wmv, tint);
        }
}

static void draw_racing_line(Race *r, const Mat34 *view)
{
    const Track *t = r->track;
    const Car *p = &r->phys;
    Vertex buf[6 * 40];
    int n = 0;
    float v = p->vf;
    float base = floorf(p->s / 4.0f) * 4.0f;
    for (int k = 2; k < 34 && n + 6 <= 6 * 40; k++) {
        float s = base + k * 4.0f;
        float req = r->player_profile[track_index(t, s)];
        uint32_t col = v > req + 7 ? RGBA(255, 45, 40, 205) : v > req + 0.5f ? RGBA(255, 200, 30, 185) : RGBA(40, 220, 120, 140);
        if (k > 26) col = (col & 0x00FFFFFF) | RGBA(0, 0, 0, 80);
        V3 a = track_point(t, s, track_line(t, s) - 0.28f), b = track_point(t, s, track_line(t, s) + 0.28f);
        V3 c = track_point(t, s + 2.0f, track_line(t, s + 2.0f) + 0.28f), d = track_point(t, s + 2.0f, track_line(t, s + 2.0f) - 0.28f);
        V3 q[6] = { a, b, c, a, c, d };
        for (int i = 0; i < 6; i++) {
            Vertex *o = &buf[n++];
            o->x = q[i].x; o->y = q[i].y + 0.045f; o->z = q[i].z; o->u = o->v = 0;
            o->r = col & 255; o->g = (col >> 8) & 255; o->b = (col >> 16) & 255; o->a = col >> 24;
        }
    }
    p_depth(true, false);
    p_draw_stream(buf, n, view, 0xFFFFFFFF);
    p_depth(true, true);
}

static void draw_zone(Race *r, const Mat34 *view)
{
    const LicenceDef *l = &licences[r->set.licence];
    const Track *t = r->track;
    float len = l->len < 0 ? t->length : l->len;
    Builder b;
    b_init(&b);
    float s0 = l->s0 + len, s1 = s0 + (l->stop ? l->zone : 1.5f);
    for (float s = s0; s < s1 - 0.1f; s += 2.0f) {
        float e = s + 2.0f > s1 ? s1 : s + 2.0f;
        float w = t->seg[track_index(t, s)].w;
        V3 a = track_point(t, s, -w), c = track_point(t, e, w), bb = track_point(t, s, w), d = track_point(t, e, -w);
        a.y += 0.05f; bb.y += 0.05f; c.y += 0.05f; d.y += 0.05f;
        b_quad(&b, a, bb, c, d, l->stop ? RGBA(40, 230, 100, 120) : RGBA(255, 210, 40, 200));
    }
    float w = t->seg[track_index(t, s0)].w + 0.6f;
    for (int e = 0; e <= l->stop; e++)
        for (int side = -1; side <= 1; side += 2) {
            V3 q = track_point(t, e ? s1 : s0, side * w);
            b_box(&b, vadd(q, v3(0, 1.3f, 0)), v3(0.14f, 1.3f, 0.14f), 0, e ? ACCENT : GREEN);
        }
    p_depth(true, false);
    p_draw_stream(b.v, b.count, view, 0xFFFFFFFF);
    p_depth(true, true);
    b_free(&b);
}

static void draw_particles(Race *r, const Mat34 *view)
{
    Vertex buf[NPARTS * 6];
    int n = 0;
    V3 f = vnorm(vsub(r->target, r->eye));
    V3 rt = vnorm(vcross(f, v3(0, 1, 0))), up = vcross(rt, f);
    for (int i = 0; i < NPARTS; i++) {
        const Particle *q = &r->part[i];
        if (q->life <= 0) continue;
        float a = clampf(q->life / q->max, 0, 1) * 110;
        V3 x = vmul(rt, q->size * 0.5f), y = vmul(up, q->size * 0.5f);
        V3 c[6] = { vsub(q->p, x), vadd(q->p, y), vadd(q->p, x), vsub(q->p, x), vadd(q->p, x), vsub(q->p, y) };
        for (int k = 0; k < 6; k++) {
            Vertex *o = &buf[n++];
            o->x = c[k].x; o->y = c[k].y; o->z = c[k].z; o->u = o->v = 0;
            o->r = q->col & 255; o->g = (q->col >> 8) & 255; o->b = (q->col >> 16) & 255; o->a = (uint8_t)a;
        }
    }
    if (!n) return;
    p_depth(true, false);
    p_draw_stream(buf, n, view, 0xFFFFFFFF);
    p_depth(true, true);
}

static void render_world(Race *r, const Aids *aids, V3 eye, V3 target, float fov, float eye_off, int is_mirror)
{
    Track *t = r->track;
    const Weather *wx = &r->weather;
    uint32_t tint = col_scale(0xFFFFFFFFu, weather_light(wx));
    V3 dir = vsub(target, eye);
    float pitch = atan2f(dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z));
    float focal = 120.0f / tanf(fov * PI_F / 360.0f);

    p_mode2d();
    p_depth(false, false);
    d2_begin();
    if (is_mirror) {
        /* Faixa compacta de ceu e asfalto dentro do viewport estreito do retrovisor */
        d2_rect(0, 0, 400, 110, t->sky_hor);
        d2_rect(0, 110, 400, 130, RGB(52, 54, 62));
    } else {
        track_draw_sky(t, 120 + tanf(pitch) * focal);
    }
    d2_flush();

    /* No retrovisor, corta zfar em 160m (em vez de 750m) para manter 60 FPS no Vita */
    p_mode3d(fov, 1.5f, is_mirror ? 160.0f : 750.0f, eye_off);
    Mat34 view = m_lookat(eye, target);
    track_draw(t, &view, eye, dir);

    if (!is_mirror && r->set.mode == RM_LICENCE) draw_zone(r, &view);
    int tv = r->tv || r->set.mode == RM_DEMO;
    if (!is_mirror && aids->line && !tv && !r->rear_view) draw_racing_line(r, &view);

    float max_d2 = is_mirror ? (145.0f * 145.0f) : (190.0f * 190.0f);
    for (int i = 1; i < r->ncars; i++) {
        const Racer *c = &r->car[i];
        float dx = c->pos.x - eye.x, dz = c->pos.z - eye.z;
        if (dx * dx + dz * dz > max_d2) continue;
        draw_car(&c->gfx, &view, c->pos, c->yaw, c->pitch, c->roll, c->steer_vis, c->wheel_angle, tint, 0);
    }
    if (r->set.mode == RM_HIGHWAY) {
        float hw_d2 = is_mirror ? (160.0f * 160.0f) : (340.0f * 340.0f);
        for (int i = 0; i < MAX_TRAFFIC; i++) {
            const Vehicle *v = &r->traffic[i];
            if (!v->active) continue;
            float dx = v->pos.x - eye.x, dz = v->pos.z - eye.z;
            if (dx * dx + dz * dz > hw_d2) continue;
            draw_car(&r->tgfx[v->tm], &view, v->pos, v->yaw, v->pitch, 0, 0, v->wheel_angle, tint, 0);
        }
    }
    if (!is_mirror) {
        const Car *p = &r->phys;
        if (r->cam <= 1 || tv || r->rear_view == 2)
            draw_car(&r->car[0].gfx, &view, p->pos, p->yaw, p->pitch, p->roll, p->steer_vis, p->wheel_angle, tint, 0);
        else if (r->cam == 2 && !r->rear_view) {
            draw_car(&r->car[0].gfx, &view, p->pos, p->yaw, p->pitch, 0, p->steer_vis, p->wheel_angle, tint, 1);
        }
        if (r->set.mode == RM_TIME && r->has_ghost && r->show_ghost && r->next_line > 0 && r->started) {
            const Ghost *gh = r->ghost_best;
            float ft = (r->time - r->lap_start) * GHOST_HZ;
            int i = (int)ft;
            if (i + 1 < gh->nframes) {
                float f = ft - i;
                const GFrame *a = &gh->f[i], *b = &gh->f[i + 1];
                V3 q = v3(lerpf(a->x, b->x, f), lerpf(a->y, b->y, f), lerpf(a->z, b->z, f));
                float yaw = a->yaw + wrap_angle(b->yaw - a->yaw) * f;
                if (vlen(vsub(q, p->pos)) > 2.5f || r->cam > 1) {
                    p_depth(true, false);
                    draw_car(&r->car[1].gfx, &view, q, yaw, 0, 0, 0, 0, RGBA(150, 220, 255, 105), 0);
                    p_depth(true, true);
                }
            }
        }
        draw_particles(r, &view);
    }
}

void race_render3d(Race *r, const Aids *aids, float eye_off)
{
    Track *t = r->track;
    const Weather *wx = &r->weather;
    t->sky_top = weather_dim(wx, t->def->sky_top);
    t->sky_hor = weather_dim(wx, t->def->sky_hor);
    t->fog_mul = weather_fog_mul(wx);

    /* 1. Renderiza a visao principal da corrida */
    render_world(r, aids, r->eye, r->target, r->fov, eye_off, 0);

       /* 2. Renderiza a visao real do retrovisor superior (sem pesar no FPS) */
    int tv = r->tv || r->set.mode == RM_DEMO;
    if (!tv && !r->rear_view) {
        const Car *p = &r->phys;
        const CarModel *m = &car_models[r->car[0].model];
        float fx = sinf(p->yaw), fz = cosf(p->yaw);
        
        /* Posiciona atras do carro olhando bem para o asfalto (-1.8f) */
        V3 m_eye = v3(p->pos.x - fx * (m->len * 0.52f), p->pos.y + m->roof_h + 0.45f, p->pos.z - fz * (m->len * 0.52f));
        V3 m_target = v3(m_eye.x - fx * 14.0f, m_eye.y + sinf(p->pitch) * 14.0f - 1.85f, m_eye.z - fz * 14.0f);

        p_mirror_begin(146, 5, 108, 26);
        
        /* Fundo 2D rapido do retrovisor: ceu em cima, asfalto cinza embaixo */
        p_mode2d();
        p_depth(false, false);
        d2_begin();
        d2_rect(0, 0, 400, 95, t->sky_hor);
        d2_rect(0, 95, 400, 145, RGB(58, 60, 68));
        d2_rect(196, 95, 8, 145, RGB(210, 210, 210)); /* faixa central */
        d2_flush();

        /* Desenha APENAS os carros e trafego vindo atras em 3D (60 FPS garantido!) */
        p_mode3d(52.0f, 1.5f, 160.0f, 0.0f);
        p_depth(true, true);
        Mat34 view = m_lookat(m_eye, m_target);
        uint32_t tint = col_scale(0xFFFFFFFFu, weather_light(wx));

        for (int i = 1; i < r->ncars; i++) {
            const Racer *c = &r->car[i];
            float dx = c->pos.x - m_eye.x, dz = c->pos.z - m_eye.z;
            if (dx * dx + dz * dz > 150.0f * 150.0f) continue;
            draw_car(&c->gfx, &view, c->pos, c->yaw, c->pitch, c->roll, c->steer_vis, c->wheel_angle, tint, 0);
        }
        if (r->set.mode == RM_HIGHWAY) {
            for (int i = 0; i < MAX_TRAFFIC; i++) {
                const Vehicle *v = &r->traffic[i];
                if (!v->active) continue;
                float dx = v->pos.x - m_eye.x, dz = v->pos.z - m_eye.z;
                if (dx * dx + dz * dz > 160.0f * 160.0f) continue;
                draw_car(&r->tgfx[v->tm], &view, v->pos, v->yaw, v->pitch, 0, 0, v->wheel_angle, tint, 0);
            }
        }
               p_mirror_end();
    }

    /* 3. Efeitos climaticos 2D por cima da tela inteira */
    if (wx->rain) {
        p_mode2d();
        p_depth(false, false);
        d2_begin();
        weather_draw(wx, eye_off < 0 ? -1.0f : eye_off > 0 ? 1.0f : 0.0f);
        d2_flush();
    }
}
