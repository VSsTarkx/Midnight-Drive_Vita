#include <stdio.h>
#include <string.h>
#include "hud.h"

HudRadio hud_radio = { 0, "Radio coupée", "" };

void format_time(char *buf, int len, float s)
{
    if (s <= 0) { snprintf(buf, len, "-:--.---"); return; }
    int ms = (int)(s * 1000 + 0.5f);
    snprintf(buf, len, "%d:%02d.%03d", ms / 60000, (ms / 1000) % 60, ms % 1000);
}

static void fit(float minx, float maxx, float minz, float maxz, float x, float y, float w, float h, float *k, float *ox, float *oy)
{
    float sx = w / (maxx - minx + 1), sz = h / (maxz - minz + 1);
    *k = sx < sz ? sx : sz;
    *ox = x + w / 2 + (minx + maxx) / 2 * *k;
    *oy = y + h / 2 + (minz + maxz) / 2 * *k;
}

/* schéma décoratif d'un réseau d'autoroutes sans fin (le vrai réseau se crée pendant la conduite) */
static void hud_network_sketch(float x, float y, float w, float h, uint32_t col)
{
    static const float trunk[][2] = { { 0.28f, 1.0f }, { 0.28f, 0.74f }, { 0.38f, 0.56f }, { 0.38f, 0.36f }, { 0.52f, 0.20f }, { 0.52f, 0.0f } };
    static const float br1[][2] = { { 0.28f, 0.80f }, { 0.58f, 0.66f }, { 0.82f, 0.52f }, { 0.90f, 0.26f }, { 0.90f, 0.0f } };
    static const float br2[][2] = { { 0.38f, 0.42f }, { 0.16f, 0.30f }, { 0.10f, 0.0f } };
    static const float br3[][2] = { { 0.52f, 0.22f }, { 0.70f, 0.14f }, { 0.72f, 0.0f } };
    const float (*lines[4])[2] = { trunk, br1, br2, br3 };
    static const int cnt[4] = { 6, 5, 3, 3 };
    for (int pass = 0; pass < 2; pass++)
        for (int l = 0; l < 4; l++)
            for (int i = 0; i + 1 < cnt[l]; i++)
                d2_line(x + lines[l][i][0] * w, y + lines[l][i][1] * h, x + lines[l][i + 1][0] * w, y + lines[l][i + 1][1] * h,
                        pass ? (l ? 2.5f : 3.5f) : 6.0f, pass ? (l ? RGB(255, 190, 70) : col) : RGBA(0, 0, 0, 190));
    d2_circle(x + 0.28f * w, y + 0.98f * h, 4.5f, ACCENT);
}

void hud_outline(int id, float x, float y, float w, float h, uint32_t col)
{
    if (track_defs[id].kind == TK_HIGHWAY) { hud_network_sketch(x, y, w, h, col); return; }
    static float pts[600];
    static int n, cached = -1;
    static float mnx, mxx, mnz, mxz;
    if (cached != id) {
        n = track_outline(id, pts, 300);
        mnx = mnz = 1e9f; mxx = mxz = -1e9f;
        for (int i = 0; i < n; i++) {
            float a = pts[i * 2], b = pts[i * 2 + 1];
            if (a < mnx) mnx = a; if (a > mxx) mxx = a; if (b < mnz) mnz = b; if (b > mxz) mxz = b;
        }
        cached = id;
    }
    float k, ox, oy;
    fit(mnx, mxx, mnz, mxz, x, y, w, h, &k, &ox, &oy);
    /* x monde vers la gauche : la carte est vue de dessus */
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n;
            d2_line(ox - pts[i * 2] * k, oy - pts[i * 2 + 1] * k, ox - pts[j * 2] * k, oy - pts[j * 2 + 1] * k, pass ? 3.0f : 6.5f, pass ? col : RGBA(0, 0, 0, 190));
        }
    float ax = ox - pts[0] * k, ay = oy - pts[1] * k;
    d2_circle(ax, ay, 4.5f, ACCENT);
}

/* carte locale de l'autoroute procédurale : la voiture est en bas, la route monte vers le haut de l'écran */
static void hud_map_hw(const Track *t, const Race *r, float x, float y, float w, float h)
{
    static V3 mp[220], ap[220];
    int nalt = 0;
    const Car *c = &r->phys;
    int n = track_hw_map(t, c->s, 260, 900, mp, 220, ap, 220, &nalt);
    float k = 0.17f, cx = x + w / 2, cy = y + h * 0.78f;
    float fx = sinf(c->yaw), fz = cosf(c->yaw), rx = -cosf(c->yaw), rz = sinf(c->yaw);
#define HX(p) (cx + (((p).x - c->pos.x) * rx + ((p).z - c->pos.z) * rz) * k)
#define HY(p) (cy - (((p).x - c->pos.x) * fx + ((p).z - c->pos.z) * fz) * k)
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i + 1 < n; i++) {
            float x0 = HX(mp[i]), y0 = HY(mp[i]), x1 = HX(mp[i + 1]), y1 = HY(mp[i + 1]);
            if (y0 < y - 4 && y1 < y - 4) continue;
            if (y0 > y + h + 4 && y1 > y + h + 4) continue;
            if (x0 < x - 8 || x0 > x + w + 8) continue;
            d2_line(x0, y0, x1, y1, pass ? 3.0f : 6.0f, pass ? RGB(205, 210, 225) : RGB(55, 62, 85));
        }
        for (int i = 0; i + 1 < nalt; i++) {
            float x0 = HX(ap[i]), y0 = HY(ap[i]), x1 = HX(ap[i + 1]), y1 = HY(ap[i + 1]);
            if (y0 < y - 4 && y1 < y - 4) continue;
            if (y0 > y + h + 4 && y1 > y + h + 4) continue;
            if (x0 < x - 8 || x0 > x + w + 8) continue;
            d2_line(x0, y0, x1, y1, pass ? 3.0f : 6.0f, pass ? RGB(255, 190, 70) : RGB(70, 55, 30));
        }
    }
    for (int i = 0; i < MAX_TRAFFIC; i++) {
        const Vehicle *v = &r->traffic[i];
        if (!v->active) continue;
        float px = HX(v->pos), py = HY(v->pos);
        if (px < x + 2 || px > x + w - 2 || py < y + 2 || py > y + h - 2) continue;
        d2_circle(px, py, 2.0f, v->lane < 2 ? RGB(255, 190, 70) : RGB(120, 200, 255));
    }
    d2_circle(cx, cy, 5.5f, WHITE); d2_circle(cx, cy, 4, ACCENT);
    d2_tri(cx, cy - 11, cx - 4, cy - 5, cx + 4, cy - 5, WHITE);
#undef HX
#undef HY
}

void hud_map(const Track *t, const Race *r, float x, float y, float w, float h)
{
    if (t->hw && r) { hud_map_hw(t, r, x, y, w, h); return; }
    float k, ox, oy;
    fit(t->minx, t->maxx, t->minz, t->maxz, x + 6, y + 6, w - 12, h - 12, &k, &ox, &oy);
#define MX(p) (ox - (p).x * k)
#define MY(p) (oy - (p).z * k)
    int step = t->n > 700 ? 8 : 3;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < t->n; i += step) {
            V3 a = t->seg[i].c, b = t->seg[(i + step) % t->n].c;
            d2_line(MX(a), MY(a), MX(b), MY(b), pass ? 3.0f : 6.0f, pass ? RGB(205, 210, 225) : RGB(55, 62, 85));
        }
    V3 s = t->seg[0].c, n = t->seg[0].n;
    V3 a = vadd(s, vmul(n, 6 / k)), b = vsub(s, vmul(n, 6 / k));
    d2_line(MX(a), MY(a), MX(b), MY(b), 3, ACCENT);
    if (!r) return;
    if (r->set.mode == RM_HIGHWAY)
        for (int i = 0; i < MAX_TRAFFIC; i++) {
            const Vehicle *v = &r->traffic[i];
            if (!v->active) continue;
            float dx = v->pos.x - r->phys.pos.x, dz = v->pos.z - r->phys.pos.z;
            if (dx * dx + dz * dz < 350 * 350) d2_circle(MX(v->pos), MY(v->pos), 2.2f, v->lane < 2 ? RGB(255, 190, 70) : RGB(120, 200, 255));
        }
    for (int i = r->ncars - 1; i >= 0; i--) {
        V3 p = r->car[i].pos;
        if (i == 0) { d2_circle(MX(p), MY(p), 5.5f, WHITE); d2_circle(MX(p), MY(p), 4, ACCENT); }
        else d2_circle(MX(p), MY(p), 3.5f, look_color(r->car[i].paint));
    }
#undef MX
#undef MY
}

static const char *aid_short[6] = { "ABS", "TCS", "ESP", "LIGNE", "FREIN", "DIR." };

static int aid_value(const Aids *a, int i)
{
    switch (i) {
    case 0: return a->abs;
    case 1: return a->tcs;
    case 2: return a->esp;
    case 3: return a->line;
    case 4: return a->brake_aid;
    default: return a->steer_aid;
    }
}

static void panel(float x, float y, float w, float h) { d2_rect(x, y, w, h, PANEL); d2_rect(x, y, 3, h, ACCENT); }

static void cockpit(const Race *r)
{
    const Car *p = &r->phys;
    uint32_t dash = RGB(16, 17, 22), edge = RGB(55, 58, 70), paint = look_color(r->car[0].paint);
    /* montants */
    d2_quad4(0, 0, 16, 0, 62, 168, 24, 176, dash);
    d2_quad4(400, 0, 384, 0, 338, 168, 376, 176, dash);
    d2_rect(0, 0, 400, 7, dash);
    d2_rect(176, 6, 48, 11, edge); d2_rect(179, 8, 42, 7, RGB(90, 110, 140));
    /* capot et planche de bord */
    d2_quad4(55, 178, 345, 178, 400, 192, 0, 192, col_scale(paint, 0.55f));
    d2_quad4(0, 188, 400, 188, 400, 240, 0, 240, dash);
    d2_quad4(88, 180, 312, 180, 335, 196, 65, 196, dash);
    d2_rect(0, 188, 65, 2, edge); d2_rect(335, 188, 65, 2, edge);
    /* volant */
    float cx = 200, cy = 256, R = 66, a = p->steer_vis * 1.35f;
    d2_arc(cx, cy, R - 10, R, PI_F, 2 * PI_F, RGB(40, 40, 48));
    d2_arc(cx, cy, R - 8, R - 6, PI_F, 2 * PI_F, RGB(75, 75, 88));
    d2_arc(cx, cy, R - 11, R + 1, -PI_F / 2 + a - 0.07f, -PI_F / 2 + a + 0.07f, ACCENT);
    for (int k = -1; k <= 1; k += 2) {
        float b = -PI_F / 2 + a + k * 1.25f;
        d2_line(cx, cy, cx + cosf(b) * (R - 8), cy + sinf(b) * (R - 8), 10, RGB(40, 40, 48));
    }
    d2_circle(cx, cy, 24, RGB(55, 56, 66));
}

void hud_race_top(const Race *r, const Save *s, const float *medals)
{
    const Car *p = &r->phys;
    const Racer *me = &r->car[0];
    char buf[64], t1[24];
    if (r->set.mode == RM_DEMO) return;
    int tv = r->tv;
    if (!tv && r->cam == 3 && !r->rear_view) cockpit(r);

    if (r->set.mode == RM_LICENCE) {
        const LicenceDef *l = &licences[r->set.licence];
        panel(6, 6, 132, 52);
        d2_text(13, 8, FS, GREY, "TEMPS RESTANT");
        float left = r->lic_limit - (r->lic_result ? r->lic_time : r->time);
        snprintf(buf, sizeof buf, "%.1f", left > 0 ? left : 0);
        d2_text(13, 20, FB, left < 5 ? ACCENT : WHITE, buf);
        float len = l->len < 0 ? r->track->length : l->len;
        float d = len - me->dist;
        panel(262, 6, 132, 38);
        d2_text(269, 8, FS, GREY, l->stop ? "ZONE D'ARRÊT" : "ARRIVÉE");
        snprintf(buf, sizeof buf, "%d m", (int)(d > 0 ? d : 0));
        d2_text(269, 22, FM, l->stop && d < 130 ? GOLD : WHITE, buf);
        if (l->stop && d < 150 && d > -l->zone && !r->lic_result)
            d2_textc(200, 52, FM, GREEN, d > 0 ? "Préparez-vous à freiner" : "Arrêtez-vous !");
    } else if (r->set.mode == RM_HIGHWAY) {
        panel(6, 6, 122, 62);
        d2_text(13, 8, FS, GREY, "DISTANCE");
        snprintf(buf, sizeof buf, "%.2f km", r->hw_dist / 1000.0f);
        d2_text(13, 19, FM, WHITE, buf);
        d2_text(13, 38, FS, GREY, "SCORE");
        snprintf(buf, sizeof buf, "%d", r->hw_score);
        d2_text(13, 48, FM, GOLD, buf);
        panel(272, 6, 122, 62);
        d2_text(279, 8, FS, GREY, "FRÔLEMENTS");
        snprintf(buf, sizeof buf, "%d", r->hw_near);
        d2_textr(388, 7, FM, WHITE, buf);
        d2_text(279, 26, FS, GREY, "COMBO");
        if (r->hw_combo > 0) {
            snprintf(buf, sizeof buf, "x%d", r->hw_combo);
            d2_textr(388, 24, FM, r->hw_combo >= 4 ? GOLD : GREEN, buf);
            d2_rect(279, 40, 109, 4, RGB(40, 44, 60));
            d2_rect(279, 40, 109 * clampf(r->hw_combo_t / 3.5f, 0, 1), 4, r->hw_combo >= 4 ? GOLD : GREEN);
        } else d2_textr(388, 26, FS, GREY, "-");
        d2_text(279, 49, FS, GREY, "MAX");
        snprintf(buf, sizeof buf, "%d km/h", (int)(r->hw_top * 3.6f + 0.5f));
        d2_textr(388, 49, FS, WHITE, buf);
        if (hud_radio.station > 0 && hud_radio.name) {
            d2_rect(134, 6, 132, 20, PANEL);
            d2_textc(200, 9, FS, CYAN, hud_radio.name);
        }
        ForkInfo fi;
        if (track_dynamic(r->track) && track_fork_info(r->track, r->phys.s, &fi) && fi.dist < 850) {
            int dist = fi.dist > 0 ? (int)(fi.dist / 10) * 10 : 0;
            int blink = fi.dist < 260 && fi.dist > -40 && ((int)(r->time * 3) & 1);
            d2_rect(134, 30, 132, 42, PANEL);
            d2_rect(134, 30, 132, 3, blink ? GOLD : GREEN);
            snprintf(buf, sizeof buf, "%d m", dist);
            d2_textr(262, 35, FS, fi.dist < 260 ? GOLD : GREY, buf);
            d2_text(139, 35, FS, GREY, fi.side > 0 ? "SORTIE À DROITE" : "SORTIE À GAUCHE");
            d2_tri(142, 49, 138, 55, 146, 55, WHITE);
            d2_text(151, 47, FS, WHITE, fi.name_main);
            if (fi.side > 0) d2_tri(138, 60, 138, 66, 146, 63, GOLD);
            else d2_tri(146, 60, 146, 66, 138, 63, GOLD);
            d2_text(151, 58, FS, GOLD, fi.name_alt);
        }
    } else if (!tv) {
        if (r->set.mode == RM_TIME) {
            panel(6, 6, 108, 34);
            d2_text(13, 8, FS, GREY, "CONTRE-LA-MONTRE");
            if (r->next_line == 0) d2_text(13, 21, FM, GOLD, "Lancement");
            else { snprintf(buf, sizeof buf, "Tour %d", r->next_line); d2_text(13, 21, FM, WHITE, buf); }
        } else {
            panel(6, 6, 92, 56);
            d2_text(13, 8, FS, GREY, "POSITION");
            snprintf(buf, sizeof buf, "%d", race_player_rank(r));
            d2_text(13, 18, FB, GOLD, buf);
            float w = d2_text_width(FB, buf);
            snprintf(buf, sizeof buf, "/%d", r->ncars);
            d2_text(15 + w, 30, FM, WHITE, buf);
            int lap = me->laps_done + 1; if (lap > r->laps) lap = r->laps;
            snprintf(buf, sizeof buf, "Tour %d/%d", lap, r->laps);
            d2_text(13, 48, FS, WHITE, buf);
        }
        /* chronos */
        panel(272, 6, 122, 48);
        float cur = r->set.mode == RM_TIME ? (r->next_line ? r->time - r->lap_start : 0) : (r->started ? r->time - r->lap_start : 0);
        if (r->last_lap_flash > 1.5f) cur = r->last_lap;
        format_time(t1, sizeof t1, cur);
        d2_textr(388, 7, FM, r->lap_valid ? WHITE : ACCENT, cur > 0 ? t1 : "0:00.000");
        d2_text(279, 25, FS, GREY, "Meilleur");
        format_time(t1, sizeof t1, r->best_lap);
        d2_textr(388, 25, FS, CYAN, t1);
        d2_text(279, 38, FS, GREY, r->set.mode == RM_TIME ? "Record" : "Total");
        if (r->set.mode == RM_TIME) format_time(t1, sizeof t1, r->has_ghost ? r->ghost_best->ms / 1000.0f : 0);
        else format_time(t1, sizeof t1, r->time);
        d2_textr(388, 38, FS, WHITE, t1);
        if (r->delta_time > 0) {
            snprintf(buf, sizeof buf, "%+.2f", r->delta);
            d2_rect(332, 57, 62, 18, r->delta <= 0 ? RGBA(30, 140, 70, 220) : RGBA(170, 40, 40, 220));
            d2_textc(363, 58, FM, WHITE, buf);
        }
        if (r->set.mode == RM_TIME && medals) {
            static const uint32_t mc[3] = { GOLD, RGB(205, 215, 230), RGB(210, 135, 80) };
            for (int i = 0; i < 3; i++) {
                float y = 45 + i * 13;
                d2_rect(6, y, 76, 12, PANEL);
                d2_circle(13, y + 6, 3.5f, mc[i]);
                format_time(t1, sizeof t1, medals[i]);
                d2_text(20, y - 1, FS, WHITE, t1);
            }
        }
    }

    /* compteur */
    if (!tv) {
        int cockpit_cam = r->cam == 3 && !r->rear_view;
        float bx = cockpit_cam ? 272 : 278;
        if (!cockpit_cam) panel(bx, 184, 116, 50);
        snprintf(buf, sizeof buf, "%d", (int)(fabsf(p->vf) * 3.6f + 0.5f));
        d2_textr(356, 187, FB, WHITE, buf);
        d2_text(329, 215, FS, GREY, "km/h");
        d2_rect(364, 190, 24, 30, RGB(40, 44, 60));
        if (p->gear < 0) snprintf(buf, sizeof buf, "R");
        else if (me->spec.gears == 1) snprintf(buf, sizeof buf, "D");
        else snprintf(buf, sizeof buf, "%d", p->gear + 1);
        d2_textc(376, 189, FB, p->rpm > 0.95f ? ACCENT : GOLD, buf);
        for (int i = 0; i < 18; i++) {
            float f = (i + 1) / 18.0f;
            uint32_t on = f > 0.9f ? ACCENT : f > 0.72f ? GOLD : GREEN;
            d2_rect(283 + i * 6, 228, 4, 4, p->rpm >= f - 0.03f ? on : RGB(50, 54, 70));
        }
        /* voyants des aides */
        struct { const char *n; int on, lit; } v[4] = {
            { "ABS", s->aids.abs, p->abs_on }, { "TCS", s->aids.tcs, p->tcs_on }, { "ESP", s->aids.esp, p->esp_on }, { "FREIN", s->aids.brake_aid, p->aid_brake_on } };
        float x = 6, y = cockpit_cam ? 218 : 218;
        for (int i = 0; i < 4; i++) {
            if (!v[i].on) continue;
            float w = d2_text_width(FS, v[i].n) + 8;
            d2_rect(x, y, w, 15, v[i].lit ? GOLD : PANEL);
            d2_text(x + 4, y + 1, FS, v[i].lit ? BLACK : GREY, v[i].n);
            x += w + 3;
        }
        if (!s->aids.auto_gear && me->spec.gears > 1 && p->rpm > 0.97f && p->gear < me->spec.gears - 1)
            d2_textc(336, 168, FM, ACCENT, "Passez (R) !");
    } else if (r->set.mode != RM_LICENCE) {
        d2_rect(8, 8, 74, 19, PANEL);
        d2_circle(18, 17, 4, ((int)(r->time * 2) & 1) ? ACCENT : RGB(100, 20, 20));
        d2_text(27, 9, FM, WHITE, "REPLAY");
    }

    if (!r->started) {
        int n = (int)r->countdown + 1;
        if (n > 3) n = 3;
        if (r->countdown < 3.0f) {
            snprintf(buf, sizeof buf, "%d", (int)r->countdown + 1);
            float f = r->countdown - (int)r->countdown;
            d2_text_big(200, 62 - f * 8, FB, 2.2f + f * 0.5f, GOLD, buf);
        } else d2_text_big(200, 80, FB, 1.0f, WHITE, "Prêt ?");
        for (int i = 0; i < 3; i++) d2_circle(176 + i * 24, 140, 8, r->countdown < 3 - i ? ACCENT : RGB(60, 25, 28));
    }
    if (r->msg_time > 0 && r->msg[0]) {
        float w = d2_text_width(FB, r->msg);
        float k = w > 370 ? 370 / w : 1.0f;
        d2_rect(200 - w * k / 2 - 10, 70, w * k + 20, 34 * k + 2, PANEL);
        d2_text_big(200, 70, FB, k, r->msg_col, r->msg);
    }
    if (r->wrong_t > 0.8f && ((int)(r->time * 3) & 1)) d2_text_big(200, 108, FB, 1.0f, ACCENT, "SENS INTERDIT !");
}

void hud_race_bottom(const Race *r, const Save *s)
{
    const Car *p = &r->phys;
    const Racer *me = &r->car[0];
    char buf[48], t1[24];
    d2_grad(0, 0, 320, 240, RGB(20, 26, 44), RGB(8, 10, 18));
    d2_rect(4, 4, 196, 168, RGBA(0, 0, 0, 120));
    hud_map(r->track, r, 4, 4, 196, 168);
    if (r->set.mode == RM_HIGHWAY && track_dynamic(r->track)) {
        snprintf(buf, sizeof buf, "%s · %s", r->track->def->name, track_zone_name(r->track, r->phys.s));
        d2_text(9, 6, FS, GREY, buf);
    } else d2_text(9, 6, FS, GREY, r->track->def->name);

    /* compte-tours */
    float cx = 260, cy = 54;
    d2_circle(cx, cy, 48, RGB(10, 12, 20));
    float a0 = PI_F * 0.75f, span = PI_F * 1.5f;
    d2_arc(cx, cy, 37, 45, a0, a0 + span, RGB(45, 50, 70));
    d2_arc(cx, cy, 37, 45, a0 + span * 0.88f, a0 + span, RGB(120, 30, 35));
    float rp = clampf(p->rpm, 0, 1);
    d2_arc(cx, cy, 37, 45, a0, a0 + span * rp, rp > 0.9f ? ACCENT : CYAN);
    float an = a0 + span * rp;
    d2_line(cx + cosf(an) * 18, cy + sinf(an) * 18, cx + cosf(an) * 44, cy + sinf(an) * 44, 3, WHITE);
    snprintf(buf, sizeof buf, "%d", (int)(fabsf(p->vf) * 3.6f + 0.5f));
    d2_textc(cx, cy - 13, FM, WHITE, buf);
    d2_textc(cx, cy + 3, FS, GREY, "km/h");
    d2_textc(cx, cy + 25, FS, GOLD, car_models[me->model].name);

    /* pédales */
    d2_rect(205, 8, 5, 46, RGB(40, 44, 60)); d2_rect(205, 54 - 46 * clampf(p->brake_vis, 0, 1), 5, 46 * clampf(p->brake_vis, 0, 1), ACCENT);
    d2_rect(310, 8, 5, 46, RGB(40, 44, 60)); d2_rect(310, 54 - 46 * clampf(p->throttle_vis, 0, 1), 5, 46 * clampf(p->throttle_vis, 0, 1), GREEN);

    if (r->set.mode == RM_HIGHWAY) {
        d2_rect(205, 100, 111, 72, PANEL);
        d2_text(210, 102, FS, GREY, "RADIO");
        d2_text(210, 114, FM, hud_radio.station > 0 ? GOLD : GREY, hud_radio.name ? hud_radio.name : "");
        if (hud_radio.station > 0 && hud_radio.title) {
            char tt[40];
            snprintf(tt, sizeof tt, "%s", hud_radio.title);
            while (strlen(tt) > 3 && d2_text_width(FS, tt) > 100) tt[strlen(tt) - 1] = 0;
            d2_text(210, 131, FS, CYAN, tt);
        }
        static const char *rb[3] = { "<", ">", "Suivant" };
        static const float rx[4] = { 208, 244, 280, 314 };
        for (int i = 0; i < 3; i++) {
            d2_rect(rx[i], 148, rx[i + 1] - rx[i] - 3, 21, RGB(38, 50, 90));
            d2_textc((rx[i] + rx[i + 1] - 3) / 2, 152, FS, WHITE, rb[i]);
        }
    } else {
    d2_text(208, 106, FS, GREY, "TEMPS AU TOUR");
    int first = r->nlap_times > 4 ? r->nlap_times - 4 : 0;
    for (int i = first; i < r->nlap_times; i++) {
        float y = 120 + (i - first) * 13;
        snprintf(buf, sizeof buf, "T%d", i + 1);
        d2_text(208, y, FS, GREY, buf);
        format_time(t1, sizeof t1, r->lap_times[i]);
        d2_textr(314, y, FS, r->lap_times[i] == r->best_lap ? CYAN : WHITE, t1);
    }
    if (!r->nlap_times) d2_text(208, 120, FS, GREY, "aucun pour l'instant");
    }

    for (int i = 0; i < 6; i++) {
        float x = 4 + i * 52.4f;
        int on = aid_value(&s->aids, i);
        d2_rect(x, 177, 50, 28, on ? RGB(30, 110, 70) : RGB(45, 48, 62));
        d2_rect(x, 202, 50, 3, on ? GREEN : RGB(85, 88, 105));
        d2_textc(x + 25, 183, FS, on ? WHITE : GREY, aid_short[i]);
    }
    static const char *btn[3] = { "Caméra (X)", "Replacer (SELECT)", "Pause (START)" };
    static const float bx[4] = { 4, 90, 216, 316 };
    for (int i = 0; i < 3; i++) {
        d2_rect(bx[i], 210, bx[i + 1] - bx[i] - 3, 27, RGB(38, 50, 90));
        d2_textc((bx[i] + bx[i + 1] - 3) / 2, 216, FS, WHITE, btn[i]);
    }
}

int hud_touch(int tx, int ty)
{
    if (ty >= 176 && ty < 207) { int i = (int)((tx - 4) / 52.4f); if (i >= 0 && i < 6) return 1 + i; }
    if (ty >= 209) return tx < 88 ? 7 : tx < 214 ? 8 : 9;
    if (ty >= 146 && ty < 172 && tx >= 205) return tx < 242 ? 10 : tx < 278 ? 11 : 12;
    return 0;
}
