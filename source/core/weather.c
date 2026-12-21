/* Météo : pluie, uniquement des effets d'écran (aucun effet sur la conduite, l'IA ou les temps). */
#include <string.h>
#include <math.h>
#include "weather.h"

static float wrnd(Weather *w)
{
    w->seed = w->seed * 1664525u + 1013904223u;
    return ((w->seed >> 8) & 0xFFFF) / 65535.0f;
}

static float hh(int a, int b)
{
    unsigned h = (unsigned)a * 374761393u + (unsigned)b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFF) / 65535.0f;
}

void weather_init(Weather *w, int rain, unsigned seed)
{
    memset(w, 0, sizeof *w);
    w->rain = rain;
    w->seed = seed ? seed : 1;
    w->fx[1] = 14 + 20 * wrnd(w);          /* délai avant le premier éclair lointain */
    w->flash = 0;
    w->fx[2] = 0;
    for (int i = 0; i < 48; i++) w->drops[i][3] = 0;
}

void weather_update(Weather *w, float dt, float speed, float steer, int view)
{
    /* troca automatica de clima a cada 45 segundos dirigindo */
    w->fx[5] += dt;
    if (w->fx[5] >= 45.0f) {
        w->fx[5] = 0.0f;
        w->rain = (w->rain + 1) % 6;
    }

    if (!w->rain) return;
    w->t += dt;
    w->fx[0] += (speed - w->fx[0]) * clampf(dt * 3, 0, 1);
    w->fx[3] = steer;

    int has_rain = (w->rain == 1 || w->rain == 5);
    if (!has_rain) return;

    int inside = view >= 2;
    float rate = inside ? 16.0f : 3.0f;
    w->fx[4] += rate * dt;
    while (w->fx[4] >= 1.0f) {
        w->fx[4] -= 1.0f;
        for (int i = 0; i < 48; i++)
            if (w->drops[i][3] <= 0) {
                w->drops[i][0] = 10 + 380 * wrnd(w);
                w->drops[i][1] = 6 + 150 * wrnd(w);
                w->drops[i][2] = (inside ? 1.6f : 1.1f) + (inside ? 2.6f : 1.4f) * wrnd(w);
                w->drops[i][3] = 4 + 6 * wrnd(w);
                break;
            }
    }
    int busy = 0;
    for (int i = 0; i < 48; i++) if (w->drops[i][3] > 0) busy++;
    if (inside && (busy > 7 || w->wiper > 0)) {
        w->wiper += dt / 1.5f;
        if (w->wiper >= 2) w->wiper = busy > 7 ? 0.0001f : 0;
        float a = w->wiper <= 1 ? w->wiper : 2 - w->wiper;
        float ang = -1.05f + 2.1f * a;
        for (int i = 0; i < 48; i++) {
            if (w->drops[i][3] <= 0) continue;
            float dx = w->drops[i][0] - 200, dy = w->drops[i][1] - 270;
            float da = atan2f(dx, -dy);
            if (fabsf(da - ang) < 0.13f) w->drops[i][3] = 0;
        }
    } else if (!inside) w->wiper = 0;
    for (int i = 0; i < 48; i++) {
        float *d = w->drops[i];
        if (d[3] <= 0) continue;
        d[3] -= dt;
        if (d[2] > 2.4f) { d[1] += (6 + d[2] * 5) * dt; d[0] += (steer * -4 + 0.0f) * dt; }
        if (inside) d[0] += w->fx[0] * 0.05f * dt * (d[0] > 200 ? 1 : -1);
        if (d[1] > 235 || d[0] < -10 || d[0] > 410) d[3] = 0;
    }
    w->fx[1] -= dt;
    if (w->fx[1] <= 0) { w->flash = 1.0f; w->fx[1] = 25 + 35 * wrnd(w); }
    if (w->flash > 0) w->flash -= dt * 1.6f;
    if (w->flash < 0) w->flash = 0;
}

uint32_t weather_dim(const Weather *w, uint32_t c)
{
    uint32_t a = c & 0xFF000000u;
    switch (w->rain) {
    case 1: return col_mix(col_scale(c, 0.64f), a | RGB(92, 98, 108), 0.45f);
    case 2: return col_mix(col_scale(c, 0.86f), a | RGB(205, 214, 224), 0.50f);
    case 3: return col_mix(col_scale(c, 0.24f), a | RGB(10, 14, 28), 0.65f);
    case 4: return col_mix(col_scale(c, 0.28f), a | RGB(28, 34, 48), 0.78f);
    case 5: return col_mix(col_scale(c, 0.20f), a | RGB(12, 16, 28), 0.72f);
    default: return c;
    }
}

float weather_fog_mul(const Weather *w)
{
    switch (w->rain) {
    case 1: return 0.72f;
    case 2: return 0.58f;
    case 3: return 0.65f;
    case 4: return 0.34f; /* noite com nevoa bem fechada */
    case 5: return 0.48f;
    default: return 1.0f;
    }
}

float weather_light(const Weather *w)
{
    switch (w->rain) {
    case 1: return 0.88f;
    case 2: return 0.92f;
    case 3: return 0.82f; /* noite: mantem o carro bem visivel */
    case 4: return 0.80f; /* noite + nevoa */
    case 5: return 0.78f; /* noite + chuva */
    default: return 1.0f;
    }
}

void weather_draw(const Weather *w, float eye)
{
    if (!w->rain) return;

    if (w->rain == 1 || w->rain == 5) {
        int night = (w->rain == 5);
        d2_rect(0, 0, 400, 240, night ? RGBA(8, 12, 24, 52) : RGBA(50, 60, 80, 34));
        float sp = w->fx[0];
        float slant = -(2.5f + sp * 0.12f);
        for (int i = 0; i < 84; i++) {
            float v = 360 + 280 * hh(i, 1), ph = hh(i, 2) * 300, len = 10 + 15 * hh(i, 3);
            float depth = hh(i, 6);
            float y = fmodf(w->t * v * (0.7f + 0.6f * depth) + ph, 290) - 30;
            float x = hh(i, 4) * 460 - 30 + y * (slant / 14.0f) * 0.4f + eye * (0.8f + 3.0f * depth);
            float k = len / 14.0f;
            int alpha = night ? (int)(110 + 95 * depth) : (int)(55 + 65 * depth);
            uint32_t c = night ? RGBA(220, 234, 255, alpha) : RGBA(205, 218, 238, alpha);
            d2_line(x, y, x + slant * k, y + 14 * k, depth > 0.55f ? 1.6f : 1.1f, c);
        }
        for (int i = 0; i < 48; i++) {
            const float *d = w->drops[i];
            if (d[3] <= 0) continue;
            float a = clampf(d[3] / 3.0f, 0, 1);
            float x = d[0] + eye * 1.0f, y = d[1], r = d[2];
            d2_circle(x, y, r + 0.6f, RGBA(20, 30, 45, (int)(75 * a)));
            d2_circle(x, y, r, RGBA(205, 224, 248, (int)((night ? 145 : 105) * a)));
            d2_circle(x - r * 0.3f, y - r * 0.3f, r * 0.35f, RGBA(255, 255, 255, (int)(175 * a)));
            if (r > 2.4f) d2_line(x, y - r * 3.5f, x, y - r * 0.6f, r * 0.7f, RGBA(205, 224, 248, (int)((night ? 90 : 55) * a)));
        }
        if (w->wiper > 0) {
            float a = w->wiper <= 1 ? w->wiper : 2 - w->wiper;
            float ang = -1.05f + 2.1f * a;
            float px = 200, py = 270, L = 190;
            d2_line(px, py, px + sinf(ang) * L, py - cosf(ang) * L, 3.2f, RGBA(18, 18, 22, 235));
            d2_line(px, py, px + sinf(ang) * L * 0.55f, py - cosf(ang) * L * 0.55f, 4.2f, RGBA(18, 18, 22, 235));
        }
        if (w->flash > 0) d2_rect(0, 0, 400, 240, RGBA(235, 240, 255, (int)(w->flash * 56)));
    } else if (w->rain == 2) {
        d2_rect(0, 0, 400, 240, RGBA(210, 220, 235, 24));
        for (int i = 0; i < 64; i++) {
            float v = 45 + 55 * hh(i, 1), ph = hh(i, 2) * 260;
            float depth = hh(i, 6);
            float y = fmodf(w->t * v * (0.6f + 0.6f * depth) + ph, 260) - 10;
            float sway = sinf(w->t * 2.2f + hh(i, 5) * 6.28f) * (8.0f + 10.0f * depth);
            float x = hh(i, 4) * 420 - 10 + sway + eye * (0.8f + 2.5f * depth);
            float r = 1.2f + 1.8f * depth;
            d2_circle(x, y, r, RGBA(245, 248, 255, (int)(110 + 110 * depth)));
        }
    } else if (w->rain == 3) {
        d2_rect(0, 0, 400, 240, RGBA(8, 12, 26, 44));
    } else if (w->rain == 4) {
        d2_rect(0, 0, 400, 240, RGBA(24, 30, 44, 76));
    }
}
