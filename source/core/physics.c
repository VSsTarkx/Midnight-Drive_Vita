#include <string.h>
#include <math.h>
#include "physics.h"

void car_reset(Car *c, const Track *t, float s, float lat)
{
    memset(c, 0, sizeof *c);
    c->pos = track_point(t, s, lat);
    c->yaw = track_yaw(t, s);
    c->seg = track_index(t, s);
    c->s = track_wrap(t, s);
    c->lat = lat;
    c->rpm = 0.2f;
}

float car_engine_force(const CarSpec *sp, float v, int gear)
{
    if (gear < 0) gear = 0;
    float vt = sp->gear_top[gear];
    v = fabsf(v);
    float x = v / vt;
    if (x > 1.02f) return 0;
    if (sp->electric) {
        float lo = sp->vmax * 0.27f;
        return sp->power / (v > lo ? v : lo);
    }
    float xx = x < 0.62f ? 0.62f : x;
    float curve = 1.0f - (xx - 0.84f) * (xx - 0.84f) * 1.6f;
    return sp->power * curve / (xx * vt);
}

int car_best_gear(const CarSpec *sp, float v)
{
    int g = 0;
    while (g < sp->gears - 1 && v / sp->gear_top[g] > 0.975f) g++;
    return g;
}

static void auto_gearbox(Car *c, const CarSpec *sp)
{
    if (c->gear < 0 || c->shift_timer > 0) return;
    if (c->gear < sp->gears - 1 && c->vf / sp->gear_top[c->gear] > 0.975f && !c->spinning) { c->gear++; c->shift_timer = 0.14f; }
    else if (c->gear > 0 && c->vf / sp->gear_top[c->gear - 1] < 0.83f) { c->gear--; c->shift_timer = 0.06f; }
}

void car_step(Car *c, const CarSpec *sp, const Track *t, const Controls *in, const Aids *aids, const float *profile, float dt)
{
    const TrackDef *d = t->def;
    float throttle = in->throttle, brake = in->brake;
    float fx = sinf(c->yaw), fz = cosf(c->yaw), rx = -fz, rz = fx;
    float vf = c->vx * fx + c->vz * fz, vl = c->vx * rx + c->vz * rz;
    float v = sqrtf(c->vx * c->vx + c->vz * c->vz);
    const Seg *g = &t->seg[c->seg];

    c->spinning = c->abs_on = c->tcs_on = c->esp_on = c->aid_brake_on = c->offroad = c->kerb = 0;
    c->wall_hit = 0;

    float grip_s = 1.0f, drag_s = 0;
    float al = fabsf(c->lat);
    float edge = c->lat >= 0 ? g->w + g->xr : g->w + g->xl;   /* xl, xr : voie de sortie accolée à la route */
    if (al > edge + 1.15f) { grip_s = d->off_grip; drag_s = d->off_drag; c->offroad = 1; }
    else if (al > edge) { grip_s = 0.95f; c->kerb = 1; }
    float A = sp->grip * ARCADE_GRIP * 9.81f * grip_s * (1 + sp->downforce * v * v);

    /* aide au freinage */
    if (aids->brake_aid && profile && vf > 9 && c->gear >= 0) {
        int j = (c->seg + 1 + (int)(vf * 0.22f / t->ds)) % t->n;
        float target = profile[j] * (c->offroad ? 0.8f : 0.95f);
        if (vf > target * 1.015f) {
            float bk = clampf((vf - target) / 3.5f, 0.15f, 1.0f);
            if (bk > brake) { brake = bk; c->aid_brake_on = 1; }
            if (vf > target * 1.03f) throttle = 0;
        }
    }

        /* marcha a re */
    if (c->gear >= 0 && in->brake > 0.4f && vf < 0.25f && in->throttle < 0.1f) {
        if (vf > 0.0f) vf = 0.0f;
        c->gear = -1;
    }
    else if (c->gear < 0 && in->throttle > 0.1f && vf > -1.0f) c->gear = 0;
    float rev = 0;
    if (c->gear < 0) { rev = in->brake; brake = in->throttle; throttle = 0; }

    if (c->shift_timer > 0) c->shift_timer -= dt;
    if (c->gear >= 0) {
        if (aids->auto_gear || sp->gears == 1) auto_gearbox(c, sp);
        else {
            if (in->shift_up && c->gear < sp->gears - 1) { c->gear++; c->shift_timer = 0.12f; }
            if (in->shift_down && c->gear > 0 && vf / sp->gear_top[c->gear - 1] < 1.08f) { c->gear--; c->shift_timer = 0.08f; }
        }
    }

    /* direcao */
    float rate = (fabsf(in->steer) < 0.05f ? 14.0f : 11.5f) * dt;
    c->steer_vis += clampf(in->steer - c->steer_vis, -rate, rate);
    float steer = c->steer_vis;
    float av = fabsf(vf);
    float eff_v = av > 38.0f ? 38.0f + (av - 38.0f) * 0.35f : (av > 4.0f ? av : 4.0f);
    float rmax = av * 0.32f, rgrip = A * 1.32f / eff_v;
    if (rgrip < rmax) rmax = rgrip;
    float r_dem = steer * rmax * (vf >= 0 ? 1 : -1);
    if (aids->steer_aid && vf > 3) {
        /* mira um ponto da trajetoria a frente do carro; sem acao do jogador,
           a ajuda guia sozinha e vai cedendo conforme ele vira */
        float Ld = 6 + 0.30f * vf;
        V3 tp = track_point(t, c->s + Ld, track_line(t, c->s + Ld) * 0.80f);
        float dx = tp.x - c->pos.x, dz = tp.z - c->pos.z;
        float ang = atan2f(dx * rx + dz * rz, dx * fx + dz * fz);
        if (fabsf(ang) < 1.6f) {
            float rl = 2.15f * vf * sinf(ang) / Ld;
            rl = clampf(rl, -rgrip, rgrip);
            float w = 1.0f - 0.65f * fabsf(steer);
            r_dem = lerpf(r_dem, rl, w);
        }
    }

    /* longitudinal */
    float a_eng = 0, a_br = 0;
    int locked = 0;
    if (c->gear >= 0 && c->shift_timer <= 0 && throttle > 0) {
        a_eng = car_engine_force(sp, vf, c->gear) * throttle / sp->mass;
        float frac = sp->drive == DRIVE_FWD ? 0.64f : sp->drive == DRIVE_RWD ? 0.72f : 0.97f;
        float amax = A * frac;
        if (a_eng > amax) {
            if (aids->tcs) { a_eng = amax; c->tcs_on = 1; }
            else { a_eng = amax * 0.80f; c->spinning = 1; }
        }
    }
    if (brake > 0) {
        a_br = brake * sp->brake * A * 0.95f;
        if (brake > 0.75f && v > 8) {
            if (aids->abs) { if (fabsf(steer) > 0.25f) c->abs_on = 1; }
            else { a_br *= 0.84f; locked = 1; }
        }
    }
    float resist = (sp->cd * v * v + sp->crr * sp->mass * 9.81f) / sp->mass + drag_s * clampf(v / 12.0f, 0, 1) + (c->offroad ? 0.035f * v : 0);
    if (c->gear >= 0 && throttle < 0.05f && v > 3) resist += 0.7f; /* freio motor */
    vf += a_eng * dt;
    if (rev > 0.1f && vf > -9 && !in->handbrake) vf -= 4.5f * rev * dt;
    float dec = (a_br + resist) * dt;
    if (fabsf(vf) <= dec) { if (a_eng * dt < dec && rev < 0.1f) vf = 0; else vf -= (vf > 0 ? 1 : -1) * dec * 0.5f; }
    else vf -= (vf > 0 ? 1 : -1) * dec;

    /* inclinacao */
    float ya = track_point(t, c->s + 3, 0).y, yb = track_point(t, c->s - 3, 0).y;
    float slope = (ya - yb) / 6.0f * (fx * g->t.x + fz * g->t.z);
    if ((v > 0.5f || throttle > 0) && !in->handbrake) vf -= 9.81f * slope * 0.55f * dt;

    /* lateral */
    float bu = clampf(a_br / (A + 0.1f), 0, 1);
    float lat_av = A * sqrtf(1 - 0.5f * bu * bu);
    float rear = 1.0f, boost = 0;
    if (locked) { lat_av *= 0.5f; r_dem *= 0.42f; }
    if (in->handbrake) {
        if (v > 5) { rear = 0.36f; r_dem *= 1.55f; vf -= (vf > 0 ? 1 : -1) * 9.0f * dt; }
        else { vf -= (vf > 0 ? 1 : -1) * 14.0f * dt; if (fabsf(vf) < 0.6f) { vf = 0; vl = 0; } }
    }
    if (c->spinning && v > 2) {
        if (sp->drive == DRIVE_RWD) { rear = rear < 0.62f ? rear : 0.62f; boost = steer * 0.75f; }
        else if (sp->drive == DRIVE_FWD) r_dem *= 0.68f;
    }
    if (!aids->tcs && sp->drive == DRIVE_RWD && throttle > 0.8f && fabsf(steer) > 0.55f && vf > 4 && vf < 34) {
        float k = clampf(sp->power / sp->mass / 260.0f, 0, 1.2f);
        boost += steer * 0.26f * k;
        rear *= 1 - 0.16f * k;
    }
    float beta = atan2f(vl, fabsf(vf) + 0.5f);
    float r_t = r_dem + boost;
    if (aids->esp) {
        if (fabsf(beta) > 0.06f && v > 5) {
            r_t = r_dem + beta * 3.2f;
            lat_av *= 1.12f;
            if (rear < 0.9f && !in->handbrake) rear = 0.9f;
            c->esp_on = 1;
        }
    } else if (fabsf(beta) > 0.10f && v > 6) {
        r_t += beta * (throttle > 0.6f && sp->drive == DRIVE_RWD ? -0.55f : 0.9f);
    }
    r_t = clampf(r_t, -3.1f, 3.1f);
    c->yaw_rate += (r_t - c->yaw_rate) * clampf(dt * 16.5f, 0, 1);
    if (v < 0.4f) c->yaw_rate = 0;

    float wx = fx * vf + rx * vl, wz = fz * vf + rz * vl;
    c->yaw = wrap_angle(c->yaw - c->yaw_rate * dt);
    fx = sinf(c->yaw); fz = cosf(c->yaw); rx = -fz; rz = fx;
    vf = wx * fx + wz * fz; vl = wx * rx + wz * rz;
    float sp2 = vf * vf + vl * vl;
    float dv = lat_av * 1.18f * rear * dt;
    vl -= clampf(vl, -dv, dv);

    float rec = sp2 - vl * vl;
    if (rec > vf * vf) {
        float nv = sqrtf(rec) * (vf >= 0 ? 1 : -1);
        vf = lerpf(vf, nv, 0.86f);
    }
    if (fabsf(vf) < 0.8f) vl *= 0.8f;
    c->vx = fx * vf + rx * vl;
    c->vz = fz * vf + rz * vl;
    c->pos.x += c->vx * dt;
    c->pos.z += c->vz * dt;

    /* position sur la piste et murs */
    track_project(t, &c->seg, c->pos, &c->s, &c->lat);
    g = &t->seg[c->seg];
    float margin = 1.05f;
    float lim = 0;
    int side = 0;
    if (c->lat > g->wr - margin) { side = 1; lim = g->wr - margin; }
    else if (c->lat < -(g->wl - margin)) { side = -1; lim = -(g->wl - margin); }
    if (side) {
        float push = c->lat - lim;
        c->pos.x -= g->n.x * push; c->pos.z -= g->n.z * push;
        c->lat = lim;
        float vn = (c->vx * g->n.x + c->vz * g->n.z) * side;
        if (vn > 0) {
            c->vx -= g->n.x * side * vn * 1.25f;
            c->vz -= g->n.z * side * vn * 1.25f;
            float loss = clampf(vn * 0.012f, 0.003f, 0.22f);
            c->vx *= 1 - loss; c->vz *= 1 - loss;
            c->wall_hit = vn;
            float ty = track_yaw(t, c->s);
            float diff = wrap_angle(ty - c->yaw);
            if (fabsf(diff) > PI_F / 2) diff = wrap_angle(diff + PI_F);
            c->yaw = wrap_angle(c->yaw + diff * clampf(0.10f + vn * 0.035f, 0, 0.8f));
            c->yaw_rate *= 0.4f;
        }
    }
    V3 cp = track_point(t, c->s, 0);
    c->pos.y = cp.y;
    c->pitch = atanf((track_point(t, c->s + 2.5f, 0).y - track_point(t, c->s - 2.5f, 0).y) / 5.0f) * (fx * g->t.x + fz * g->t.z);

    c->vf = c->vx * fx + c->vz * fz;
    c->vl = c->vx * rx + c->vz * rz;
    v = sqrtf(c->vx * c->vx + c->vz * c->vz);
    c->slip = v > 5 ? fabsf(atan2f(c->vl, fabsf(c->vf) + 0.5f)) : 0;
    if (locked) c->slip += 0.15f;
    if (c->spinning) c->slip += 0.10f;
    if (v > 10 && fabsf(c->yaw_rate) * v > A * 0.98f) c->slip += 0.05f;

    float rpm;
    if (sp->electric) rpm = 0.08f + fabsf(c->vf) / sp->vmax * 0.92f;
    else {
        rpm = c->gear >= 0 ? fabsf(c->vf) / sp->gear_top[c->gear] : fabsf(c->vf) / 12.0f;
        if (c->gear == 0 && rpm < 0.2f + 0.55f * throttle) rpm = 0.2f + 0.55f * throttle;
        if (c->spinning) rpm += 0.22f;
    }
    c->rpm += (clampf(rpm, 0.18f, 1.02f) - c->rpm) * clampf(dt * 14, 0, 1);
    c->wheel_angle = fmodf(c->wheel_angle + c->vf * dt / 0.33f, 2 * PI_F);
    c->roll += (clampf(-c->yaw_rate * c->vf * 0.0022f, -0.05f, 0.05f) - c->roll) * clampf(dt * 6, 0, 1);
    c->throttle_vis = throttle;
    c->brake_vis = brake;
}
