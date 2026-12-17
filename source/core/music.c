/* Musique de Midnight Drive.
   - Thème du menu : musique ORIGINALE, synthétisée en direct.
   - Radios Banjo, Rock et Techno : 9 morceaux du joueur, livrés avec le jeu (romfs:/radio/*.gtm, ADPCM 22050 Hz stéréo).
   - Station « Mes MP3 » : fichiers .mp3 / .wav choisis sur la carte SD, convertis une fois en .gtm (même format).
   Décodeur MP3 : minimp3 (domaine public, CC0). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"
#include "music.h"
#include "ima.h"
#include <sys/stat.h>

#define RATE 22050
#define PI2 6.2831853f

/* ================================================================= synthétiseur */
enum { W_SAW, W_PULSE, W_TRI, W_SINE, W_EP, W_SUPER, W_GUIT, W_PAD, W_BASS };
enum { L_DRUM = 1, L_BASS = 2, L_CHORD = 4, L_LEAD = 8, L_ARP = 16, L_HAT = 32, L_KICK = 64, L_CRASH = 128 };
enum { ST_ELEC, ST_CITY, ST_ROCK, ST_MENU };

typedef struct {
    int on, stage, wave, len, nosc;
    float ph[8], inc[8];
    float env, atk, dec, sus, rel, amp, pl, pr, send;
    float lp, cut, cutk, cutenv, cutdec, pw, vibph, vibamt;
} Voice;

#define NVOICE 12
#define ECHO_N 16384

typedef struct {
    int style, bpm, root, minor, prog, seed, swing100, structure;
    const char *title;
} SongDef;

typedef struct { int bars, mask, phrase; } Section;

static const Section sec_full[] = {
    { 4, L_CHORD | L_ARP | L_HAT, 0 },
    { 8, L_DRUM | L_BASS | L_CHORD | L_ARP, 0 },
    { 8, L_DRUM | L_BASS | L_CHORD | L_ARP | L_LEAD, 0 },
    { 8, L_DRUM | L_BASS | L_CHORD | L_ARP | L_LEAD | L_CRASH, 1 },
    { 4, L_CHORD | L_ARP | L_HAT, 1 },
    { 8, L_DRUM | L_BASS | L_CHORD | L_ARP | L_LEAD, 0 },
    { 8, L_DRUM | L_BASS | L_CHORD | L_ARP | L_LEAD | L_CRASH, 1 },
    { 4, L_CHORD | L_ARP | L_BASS | L_KICK, 0 },
};
static const Section sec_menu[] = {
    { 4, L_CHORD | L_ARP, 0 },
    { 8, L_DRUM | L_BASS | L_CHORD | L_ARP | L_LEAD, 0 },
    { 8, L_DRUM | L_BASS | L_CHORD | L_ARP | L_LEAD | L_CRASH, 1 },
    { 8, L_DRUM | L_CHORD | L_ARP | L_LEAD, 0 },
};
#define NSEC_FULL ((int)(sizeof sec_full / sizeof *sec_full))
#define NSEC_MENU ((int)(sizeof sec_menu / sizeof *sec_menu))

/* progressions (degrés 0..6) : mineur / majeur */
static const unsigned char prog_tab[][4] = {
    { 0, 5, 2, 6 }, { 0, 6, 5, 6 }, { 5, 6, 0, 0 }, { 0, 3, 5, 6 },          /* 0-3 mineur */
    { 3, 4, 2, 5 }, { 0, 5, 1, 4 }, { 3, 2, 1, 0 }, { 5, 1, 4, 0 },          /* 4-7 majeur (city-pop, 7es) */
    { 0, 4, 5, 3 }, { 5, 3, 0, 4 }, { 0, 3, 4, 3 }, { 0, 5, 3, 4 },          /* 8-11 rock / pop majeur */
};

static const SongDef songs[] = {
    /* 0 : thème du menu */
    { ST_MENU, 112, 50, 0, 8, 3, 0, 1, "Thème de Midnight Drive" },
};
#define NSONGS ((int)(sizeof songs / sizeof *songs))

typedef struct {
    int note[16], len[16];           /* par pas : degré d'échelle (ou -999 = silence), durée en pas */
} MelBar;

static struct {
    int ok, song, bar, step, sec, sec_bar, mask, phrase, total_bars;
    const SongDef *sd;
    float stepsamp, acc;
    unsigned rng;
    Voice v[NVOICE];
    int rr;
    /* batterie */
    float kick_env, kick_ph, kick_f, sn_n, sn_t, sn_ph, hat_env, ohat_env, crash_env, nz_last, clap_env;
    /* écho */
    float el[ECHO_N], er[ECHO_N];
    int ew, edelay;
    float efb, gain;
    /* mélodies : 2 phrases de 4 mesures */
    MelBar mel[2][4];
    int scale[7];
    int chord_deg[4];
    int is_menu;
    float freq[128];
    int fill, tail, clap_t;
} S;

static int dbg_mask = 0xFFFF;      /* essais seulement */
static unsigned rnd(void) { S.rng ^= S.rng << 13; S.rng ^= S.rng >> 17; S.rng ^= S.rng << 5; return S.rng; }
static int rndi(int n) { return (int)(rnd() % (unsigned)n); }
static float rndf(void) { return (rnd() & 0xFFFFFF) / 8388608.0f - 1.0f; }

static float fsin(float ph)          /* sinus rapide, ph dans [0,1) */
{
    float x = ph * 2.0f - 1.0f;
    float y = 4.0f * x * (1.0f - fabsf(x));
    return -y * (0.225f * (fabsf(y) - 1.0f) + 1.0f);
}

static float polyblep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0;
}

static const int scale_min[7] = { 0, 2, 3, 5, 7, 8, 10 };
static const int scale_maj[7] = { 0, 2, 4, 5, 7, 9, 11 };

static int scale_semi(int n)         /* n : indice dans l'échelle, peut dépasser une octave ou être négatif */
{
    int o = n >= 0 ? n / 7 : -((6 - n) / 7);
    int d = n - o * 7;
    return S.scale[d] + 12 * o;
}

static int tone(int n, int base) { return base + scale_semi(n); }

static Voice *note_chord(int wave, const int *midi, int n, float seconds, float amp, float pan, float atk_ms, float dec_ms, float sus,
                         float rel_ms, float cut, float cutk, float cutdec_ms, float send)
{
    Voice *v = NULL;
    for (int i = 0; i < NVOICE; i++) if (!S.v[i].on) { v = &S.v[i]; break; }
    if (!v) { v = &S.v[S.rr]; S.rr = (S.rr + 1) % NVOICE; }
    memset(v, 0, sizeof *v);
    if (n > 4) n = 4;
    v->on = 1; v->wave = wave;
    float f[4];
    for (int k = 0; k < n; k++) { int m = midi[k] < 0 ? 0 : midi[k] > 127 ? 127 : midi[k]; f[k] = S.freq[m] / RATE; }
    switch (wave) {
    case W_PAD:
        for (int k = 0; k < n; k++) { v->inc[2 * k] = f[k] * 0.9965f; v->inc[2 * k + 1] = f[k] * 1.0035f; }
        v->nosc = 2 * n; break;
    case W_SUPER: v->inc[0] = f[0]; v->inc[1] = f[0] * 1.008f; v->nosc = 2; break;
    case W_BASS: v->inc[0] = v->inc[1] = f[0]; v->nosc = 2; break;
    case W_EP:
        for (int k = 0; k < n; k++) { v->inc[k] = f[k]; v->inc[4 + k] = f[k] * 3.0f; }
        v->nosc = n; break;
    default:
        for (int k = 0; k < n; k++) v->inc[k] = f[k];
        v->nosc = n; break;
    }
    for (int k = 0; k < 8; k++) v->ph[k] = (rnd() & 1023) / 1024.0f;
    v->len = (int)(seconds * RATE);
    v->amp = amp;
    v->pl = pan <= 0 ? 1.0f : 1.0f - pan * 0.8f;
    v->pr = pan >= 0 ? 1.0f : 1.0f + pan * 0.8f;
    v->env = atk_ms <= 0 ? 1.0f : 0;
    v->atk = atk_ms <= 0 ? 0 : 1.0f / (atk_ms * 0.001f * RATE);
    v->stage = atk_ms <= 0 ? 1 : 0;
    v->dec = expf(-1.0f / (dec_ms * 0.001f * RATE + 1.0f));
    v->sus = sus;
    v->rel = expf(-1.0f / (rel_ms * 0.001f * RATE + 1.0f));
    v->cut = cut; v->cutk = cutk; v->cutenv = 1.0f;
    v->cutdec = expf(-1.0f / (cutdec_ms * 0.001f * RATE + 1.0f));
    v->pw = 0.5f; v->send = send;
    return v;
}

static Voice *note_on(int wave, int midi, float seconds, float amp, float pan, float atk_ms, float dec_ms, float sus, float rel_ms,
                      float cut, float cutk, float cutdec_ms, float send)
{
    return note_chord(wave, &midi, 1, seconds, amp, pan, atk_ms, dec_ms, sus, rel_ms, cut, cutk, cutdec_ms, send);
}

static float soft(float x)
{
    if (x > 1.0f) return 1.0f;
    if (x < -1.0f) return -1.0f;
    return 1.5f * x - 0.5f * x * x * x;
}

static inline float voice_tick(Voice *v, float *outsend)
{
    if (v->stage == 0) { v->env += v->atk; if (v->env >= 1.0f) { v->env = 1.0f; v->stage = 1; } }
    else if (v->stage == 1) {
        v->env = v->sus + (v->env - v->sus) * v->dec;
        if (v->env < 0.0006f) { v->on = 0; return 0; }
    } else {
        v->env *= v->rel;
        if (v->env < 0.0006f) { v->on = 0; return 0; }
    }
    if (v->stage < 2 && --v->len <= 0) v->stage = 2;
    float vm = 1.0f;
    if (v->vibamt > 0) { v->vibph += 5.2f / RATE; if (v->vibph >= 1) v->vibph -= 1; vm = 1.0f + v->vibamt * fsin(v->vibph); }
    float x = 0;
    switch (v->wave) {
    case W_SAW:
        for (int k = 0; k < v->nosc; k++) { v->ph[k] += v->inc[k]; if (v->ph[k] >= 1.0f) v->ph[k] -= 1.0f; x += 2.0f * v->ph[k] - 1.0f; }
        break;
    case W_BASS:
        v->ph[0] += v->inc[0]; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
        v->ph[1] += v->inc[1]; if (v->ph[1] >= 1.0f) v->ph[1] -= 1.0f;
        x = (2.0f * v->ph[0] - 1.0f) * 0.7f + fsin(v->ph[1]) * 0.7f;
        break;
    case W_PULSE: {
        float inc = v->inc[0] * vm;
        v->ph[0] += inc; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
        float t2 = v->ph[0] - v->pw; if (t2 < 0) t2 += 1.0f;
        x = (v->ph[0] < v->pw ? 1.0f : -1.0f) + polyblep(v->ph[0], inc) - polyblep(t2, inc);
    } break;
    case W_TRI: {
        v->ph[0] += v->inc[0] * vm; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
        float t = v->ph[0] * 4.0f; x = v->ph[0] < 0.5f ? t - 1.0f : 3.0f - t;
    } break;
    case W_SINE: v->ph[0] += v->inc[0]; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f; x = fsin(v->ph[0]); break;
    case W_EP: {
        float tine = 0.42f * v->cutenv;
        if (tine > 0.03f) {
            for (int k = 0; k < v->nosc; k++) {
                v->ph[k] += v->inc[k]; if (v->ph[k] >= 1.0f) v->ph[k] -= 1.0f;
                v->ph[4 + k] += v->inc[4 + k]; if (v->ph[4 + k] >= 1.0f) v->ph[4 + k] -= 1.0f;
                x += fsin(v->ph[k]) * 0.8f + tine * fsin(v->ph[4 + k]);
            }
        } else {
            for (int k = 0; k < v->nosc; k++) { v->ph[k] += v->inc[k]; if (v->ph[k] >= 1.0f) v->ph[k] -= 1.0f; x += fsin(v->ph[k]) * 0.8f; }
        }
    } break;
    case W_SUPER: {
        float i0 = v->inc[0] * vm, i1 = v->inc[1] * vm;
        v->ph[0] += i0; if (v->ph[0] >= 1.0f) v->ph[0] -= 1.0f;
        v->ph[1] += i1; if (v->ph[1] >= 1.0f) v->ph[1] -= 1.0f;
        x = 0.5f * ((2.0f * v->ph[0] - 1.0f - polyblep(v->ph[0], i0)) + (2.0f * v->ph[1] - 1.0f - polyblep(v->ph[1], i1)));
    } break;
    case W_GUIT:
        for (int k = 0; k < v->nosc; k++) { v->ph[k] += v->inc[k] * vm; if (v->ph[k] >= 1.0f) v->ph[k] -= 1.0f; x += 2.0f * v->ph[k] - 1.0f; }
        x = soft(2.4f * x);
        break;
    default:   /* W_PAD */
        for (int k = 0; k < v->nosc; k++) { v->ph[k] += v->inc[k]; if (v->ph[k] >= 1.0f) v->ph[k] -= 1.0f; x += 2.0f * v->ph[k] - 1.0f; }
        break;
    }
    v->cutenv *= v->cutdec;
    float c = v->cut + v->cutk * v->cutenv;
    if (c > 0.98f) c = 0.98f;
    v->lp += c * (x - v->lp);
    float o = v->lp * v->env * v->amp;
    *outsend = o * v->send;
    return o;
}

/* ----------------------------------------------------------------- composition */
static void gen_melody(int phr)
{
    static const char *rh[] = {
        "x..x..x...x.x...", "x.....x.x.x.....", "x...x...x..x.x..", "x..x..x.x..x..x.", "x.x.x.x.x...x...",
        "x....x..x..x....", "x.xx..x.x.xx....", "x...x.x.x...x.x.", "x..x.x..x..x.x..", "x.x...x...x.x.x." };
    static const char *rend[] = { "x...x...x.......", "x.....x.x.......", "x...x.......x...", "x.x.x...x......." };
    int sty = S.sd->style;
    int lo = phr ? 7 : 4, hi = phr ? 14 : 11;
    if (sty == ST_ROCK) { lo -= 1; hi -= 1; }
    const char *ra = rh[rndi(10)], *rb = rh[rndi(10)], *rc = rend[rndi(4)];
    if (phr && sty == ST_ELEC) { ra = rh[(rndi(3)) * 3 + 1]; }
    int delta0[16];
    int prev = (lo + hi) / 2;
    int dir = 1;
    for (int b = 0; b < 4; b++) {
        MelBar *m = &S.mel[phr][b];
        const char *r = b == 0 || b == 2 ? ra : b == 1 ? rb : rc;
        int deg = S.chord_deg[b];
        int ct[3] = { deg, deg + 2, deg + 4 };
        for (int s = 0; s < 16; s++) { m->note[s] = -999; m->len[s] = 0; }
        int last = -1, nn = 0;
        for (int s = 0; s < 16; s++) {
            if (r[s] != 'x') continue;
            int p;
            if (b == 2) p = prev + delta0[nn];
            else {
                int d = 0;
                int roll = rndi(10);
                if (roll < 3) d = 0; else if (roll < 8) d = dir; else d = -dir * 2;
                if (roll == 9) dir = -dir;
                p = prev + d;
                if (p > hi) { p = hi - 1; dir = -1; }
                if (p < lo) { p = lo + 1; dir = 1; }
                if (b == 0 && nn < 16) delta0[nn] = p - prev;
            }
            if (s % 4 == 0 || (b == 3 && s >= 8)) {     /* temps forts : note de l'accord */
                int bestd = 99, best = p;
                for (int o = -2; o <= 2; o++) for (int k = 0; k < 3; k++) {
                    int c = ct[k] + 7 * o;
                    int dd = abs(c - p);
                    if (dd < bestd && c >= lo - 1 && c <= hi + 1) { bestd = dd; best = c; }
                }
                p = best;
            }
            if (b == 3 && s == 8) p = S.chord_deg[3] + 7 * ((lo + 2) / 7 + 1);   /* conclusion */
            m->note[s] = p; prev = p;
            if (last >= 0) m->len[last] = s - last;
            last = s; nn++;
        }
        if (last >= 0) m->len[last] = b == 3 ? 8 : 16 - last;
        if (b < 3) for (int s = 0; s < 16; s++) if (m->len[s] > 6 && sty != ST_CITY) m->len[s] = 6;
    }
}

static void song_start(int idx)
{
    const SongDef *sd = &songs[idx];
    S.song = idx; S.sd = sd;
    memset(S.v, 0, sizeof S.v);
    S.kick_env = S.sn_n = S.sn_t = S.hat_env = S.ohat_env = S.crash_env = S.clap_env = 0;
    memset(S.el, 0, sizeof S.el); memset(S.er, 0, sizeof S.er);
    S.rng = 2463534242u ^ (unsigned)sd->seed * 2654435761u;
    for (int i = 0; i < 7; i++) S.scale[i] = sd->minor ? scale_min[i] : scale_maj[i];
    for (int i = 0; i < 4; i++) S.chord_deg[i] = prog_tab[sd->prog][i];
    gen_melody(0); gen_melody(1);
    S.stepsamp = RATE * 60.0f / (sd->bpm * 4.0f);
    S.fill = S.tail = 0;
    S.acc = 0; S.step = 0; S.bar = 0; S.sec = 0; S.sec_bar = 0; S.total_bars = 0;
    S.is_menu = sd->structure == 1;
    const Section *sc = S.is_menu ? sec_menu : sec_full;
    S.mask = sc[0].mask; S.phrase = sc[0].phrase;
    S.edelay = (int)(RATE * 60.0f / sd->bpm * 0.75f);
    if (S.edelay > ECHO_N - 8) S.edelay = ECHO_N - 8;
    S.efb = sd->style == ST_CITY ? 0.38f : 0.34f;
    S.gain = sd->style == ST_ROCK ? 0.62f : sd->style == ST_CITY ? 0.72f : 0.75f;
}

static void drum_hit(int kind, float vel)
{
    switch (kind) {
    case 0: S.kick_env = vel; S.kick_f = 150.0f; S.kick_ph = 0; break;
    case 1: S.sn_n = vel; S.sn_t = vel; break;
    case 2: S.hat_env = vel; break;
    case 3: S.ohat_env = vel; break;
    case 4: S.crash_env = vel; break;
    case 5: S.clap_env = vel; S.clap_t = 0; break;
    }
}

static void seq_step(void)
{
    const SongDef *sd = &S.sd[0];
    const int sty = sd->style, st = S.step, bar_in_prog = S.bar & 3;
    const int deg = S.chord_deg[bar_in_prog];
    const float stepsec = S.stepsamp / RATE;
    const int mask = S.mask & dbg_mask;
    const int root = sd->root;
    const int bass_oct = root >= 46 ? -12 : 0;
    int notes[4];
    for (int k = 0; k < 4; k++) {
        int m = tone(deg + 2 * k, root + 12) ;
        while (m > 71) m -= 12;
        while (m < 55) m += 12;
        notes[k] = m;
    }
    int seventh = sty == ST_CITY || (sd->prog >= 4 && sd->prog <= 7);

    /* ---- batterie */
    if (mask & L_DRUM) {
        unsigned kick, snare, hat, ohat;
        if (sty == ST_ROCK) { kick = 0x0541; snare = 0x1010; hat = 0x5555; ohat = 0; }
        else if (sty == ST_CITY) { kick = 0x0501; snare = 0x1010; hat = 0x5555; ohat = 0x4000; }
        else if (S.is_menu) { kick = 0x1111; snare = 0x1010; hat = 0x4444; ohat = 0; }
        else { kick = 0x1111; snare = 0x1010; hat = 0x4444; ohat = 0; }
        if (sty == ST_CITY) hat &= ~ohat;
        if (kick >> st & 1) drum_hit(0, st == 0 ? 1.0f : 0.85f);
        if (snare >> st & 1) { drum_hit(sty == ST_ELEC || S.is_menu ? 5 : 1, 1.0f); if (sty == ST_ELEC) drum_hit(1, 0.35f); }
        if (hat >> st & 1) drum_hit(2, (st & 3) == 2 ? 0.8f : 0.55f);
        if (ohat >> st & 1) drum_hit(3, 0.7f);
        if ((sty == ST_ELEC || S.is_menu) && (st & 1) && (S.bar & 1)) drum_hit(2, 0.3f);
        /* petite relance à la fin des phrases */
        if (S.sec_bar % 4 == 3 && st >= 12 && sty != ST_CITY) drum_hit(1, 0.35f + 0.15f * (st - 12));
    } else if (mask & L_HAT) {
        if ((st & 3) == 2) drum_hit(2, 0.6f);
    }
    if ((mask & L_KICK) && st % 4 == 0) drum_hit(0, 0.8f);
    if ((mask & L_CRASH) && st == 0 && S.sec_bar == 0) drum_hit(4, 0.8f);

    /* ---- basse */
    if (mask & L_BASS) {
        unsigned pat; float len = stepsec * 1.6f, amp = 0.26f, cut = 0.16f, cutk = 0.45f;
        if (sty == ST_ROCK) { pat = 0x5555; len = stepsec * 1.7f; amp = 0.27f; cut = 0.12f; cutk = 0.2f; }
        else if (sty == ST_CITY) { pat = 0x2549; len = stepsec * 2.2f; amp = 0.3f; cut = 0.35f; cutk = 0.3f; }
        else { pat = 0x4949; if (S.is_menu) pat = 0x1111; }
        if (pat >> st & 1) {
            int n = tone(deg, root) + bass_oct;
            while (n > 47) n -= 12;
            while (n < 28) n += 12;
            int idx = 0; for (int i = 0; i < st; i++) idx += pat >> i & 1;
            if (sty == ST_CITY) { static const int off[6] = { 0, 0, 7, 0, 12, 7 }; n += off[idx % 6]; }
            else if (sty == ST_ELEC && !S.is_menu) { if (idx % 3 == 2) n += 12; }
            else if (sty == ST_ROCK) { if ((idx & 7) == 7) n += 12; }
            while (n > 52) n -= 12;
            note_on(sty == ST_CITY ? W_TRI : W_BASS, n, len, sty == ST_CITY ? amp : amp * 0.9f, 0, 0, 90, 0.8f, 40, cut, cutk, 70, 0);
        }
    }

    /* ---- accords */
    if (mask & L_CHORD) {
        if (sty == ST_ELEC || S.is_menu) {
            if (st == 0) {
                note_chord(W_PAD, notes, 3 + seventh, stepsec * 15.0f, 0.042f, 0, 120, 3000, 0.75f, 400, 0.10f, 0.0f, 200, 0.12f);
                    }
        } else if (sty == ST_CITY) {
            if (st == 0 || st == 6 || st == 10) {
                note_chord(W_EP, notes, 4, stepsec * (st == 0 ? 5.0f : 3.0f), 0.11f, 0, 0, 900, 0.18f, 130, 0.55f, 0.0f, 90, 0.10f);
            }
            if (st == 0) note_chord(W_SAW, notes, 3, stepsec * 15.0f, 0.04f, 0, 250, 4000, 0.8f, 400, 0.08f, 0, 200, 0.2f);
        } else {   /* rock : accords de guitare (note, quinte, octave) */
            int n0 = tone(deg, root) ;
            while (n0 > 52) n0 -= 12;
            while (n0 < 40) n0 += 12;
            int hit = (S.mask & L_LEAD) && (S.phrase == 1) ? (st % 4 == 0) : ((st & 1) == 0);
            if (hit) {
                float len = (S.phrase == 1 ? 3.5f : 1.7f) * stepsec;
                int pw[3] = { n0, n0 + 7, n0 + 12 };
                note_chord(W_GUIT, pw, 3, len, 0.17f, 0, 0, 200, 0.55f, 50, 0.30f, 0.2f, 150, 0);
            }
        }
    }

    /* ---- arpège */
    if ((mask & L_ARP) && (sty == ST_ELEC || S.is_menu)) {
        static const int seq[8] = { 0, 1, 2, 1, 2, 3, 2, 1 };
        int k = seq[st & 7]; if (st >= 8 && !S.is_menu) k = seq[(st + 3) & 7];
        int nt = notes[k % (3 + seventh)] + 12 + ((st & 4) ? 12 : 0);
        while (nt > 88) nt -= 12;
        float a = S.is_menu ? 0.065f : 0.085f;
        note_on(W_PULSE, nt, stepsec * 0.8f, a, ((st & 3) - 1.5f) * 0.3f, 0, 130, 0.0f, 30, 0.22f, 0.5f, 120, 0.45f);
    }

    /* ---- mélodie */
    if (mask & L_LEAD) {
        const MelBar *m = &S.mel[S.phrase][bar_in_prog];
        if (m->note[st] > -900) {
            int n = tone(m->note[st], root + 12);
            float sec = m->len[st] * stepsec * 0.92f;
            float loud = S.phrase ? 1.0f : 0.8f;
            Voice *lv;
            if (sty == ST_ELEC || S.is_menu) lv = note_on(W_SUPER, n, sec, 0.16f * loud, 0.1f, 8, 400, 0.65f, 120, 0.22f, 0.4f, 300, 0.40f);
            else if (sty == ST_CITY) lv = note_on(W_TRI, n, sec, 0.2f * loud, 0.1f, 15, 500, 0.7f, 150, 0.35f, 0.2f, 300, 0.30f);
            else lv = note_on(W_GUIT, n, sec, 0.13f * loud, 0.1f, 5, 600, 0.75f, 90, 0.30f, 0.15f, 300, 0.22f);
            if (m->len[st] >= 4) lv->vibamt = 0.0045f;     /* vibrato léger sur les notes longues */
        }
    }
}

static void seq_advance(void)
{
    const Section *sc = S.is_menu ? sec_menu : sec_full;
    int nsec = S.is_menu ? NSEC_MENU : NSEC_FULL;
    if (++S.step >= 16) {
        S.step = 0; S.bar++; S.sec_bar++; S.total_bars++;
        if (S.sec_bar >= sc[S.sec].bars) {
            S.sec_bar = 0; S.sec++;
            if (S.sec >= nsec) { S.sec = nsec; S.fill = 1; }
            else { S.mask = sc[S.sec].mask; S.phrase = sc[S.sec].phrase; }
        }
    }
}

static int song_finished(void) { return S.fill && S.tail > 2 * RATE; }

static void synth_render(int16_t *out, int frames)
{
    for (int i = 0; i < frames; i++) {
        if (S.fill) S.tail++;
        if (S.acc <= 0) {
            if (!S.fill) {
                seq_step();
                float swing = S.sd->swing100 / 100.0f;
                S.acc += S.stepsamp * ((S.step & 1) ? 1.0f - swing : 1.0f + swing);
                seq_advance();
            } else S.acc += 1000.0f;
        }
        S.acc -= 1.0f;
        float l = 0, r = 0, sl = 0, sr = 0;
        for (int k = 0; k < NVOICE; k++) {
            Voice *v = &S.v[k];
            if (!v->on) continue;
            float send = 0;
            float o = voice_tick(v, &send);
            l += o * v->pl; r += o * v->pr;
            sl += send * v->pl; sr += send * v->pr;
        }
        /* batterie */
        float d = 0;
        if (S.kick_env > 0.001f) {
            S.kick_f = 46.0f + (S.kick_f - 46.0f) * 0.9984f;
            S.kick_ph += S.kick_f / RATE; if (S.kick_ph >= 1.0f) S.kick_ph -= 1.0f;
            d += fsin(S.kick_ph) * S.kick_env * 0.62f;
            S.kick_env *= 0.99935f;
        }
        float nz = rndf();
        float hp = nz - S.nz_last * 0.8f; S.nz_last = nz;
        if (S.sn_n > 0.001f) {
            S.sn_ph += 190.0f / RATE; if (S.sn_ph >= 1.0f) S.sn_ph -= 1.0f;
            d += (hp * 0.30f * S.sn_n + fsin(S.sn_ph) * 0.20f * S.sn_t);
            S.sn_n *= 0.99935f; S.sn_t *= 0.9978f;
        }
        if (S.clap_env > 0.001f) {
            float e = S.clap_env;
            if (S.clap_t < 528) { e *= 0.55f + 0.45f * (1.0f - (S.clap_t % 176) / 176.0f); S.clap_t++; }
            d += hp * 0.28f * e; S.clap_env *= 0.9992f;
        }
        if (S.hat_env > 0.001f) { d += hp * 0.16f * S.hat_env; S.hat_env *= 0.9962f; }
        if (S.ohat_env > 0.001f) { d += hp * 0.14f * S.ohat_env; S.ohat_env *= 0.9992f; }
        if (S.crash_env > 0.001f) { d += hp * 0.17f * S.crash_env; S.crash_env *= 0.99990f; }
        l += d; r += d;
        /* écho en ping-pong */
        int rp = S.ew - S.edelay; if (rp < 0) rp += ECHO_N;
        float tl = S.el[rp], tr = S.er[rp];
        float wl = sl + S.efb * tr, wr = sr + S.efb * tl;
        if (fabsf(wl) < 1e-5f) wl = 0;
        if (fabsf(wr) < 1e-5f) wr = 0;
        S.el[S.ew] = wl; S.er[S.ew] = wr;
        if (++S.ew >= ECHO_N) S.ew = 0;
        l += tl * 0.8f; r += tr * 0.8f;
        l = soft(l * S.gain); r = soft(r * S.gain);
        out[2 * i] = (int16_t)(l * 30000.0f);
        out[2 * i + 1] = (int16_t)(r * 30000.0f);
    }
}

/* ================================================================= « Mes MP3 » */
#define MAXTRK 64
#define MAXPEND 96
static char mdir[260];
typedef struct { char file[24]; char title[GTM_TITLE]; } Trk;
static Trk trk[MAXTRK];
static int ntrk;
typedef struct { char path[300]; char title[GTM_TITLE]; unsigned key; } Pend;
static Pend pend[MAXPEND];
static int npend, pend_next, nfailed;

static int ext_is(const char *n, const char *e)
{
    int ln = (int)strlen(n), le = (int)strlen(e);
    if (ln <= le) return 0;
    for (int i = 0; i < le; i++) if (tolower((unsigned char)n[ln - le + i]) != e[i]) return 0;
    return 1;
}
static int is_audio(const char *n) { return ext_is(n, ".mp3") || ext_is(n, ".wav"); }

static int file_exists(const char *path) { FILE *f = fopen(path, "rb"); if (f) { fclose(f); return 1; } return 0; }

/* fichier .gtm terminé et valide ? (un fichier interrompu a un en-tête vide : il est considéré comme absent) */
static int gtm_valid(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    GtmHeader h;
    int ok = fread(&h, 1, sizeof h, f) == sizeof h && h.magic == GTM_MAGIC && h.blocks > 0;
    fclose(f);
    return ok;
}

static unsigned key_of(const char *name, long size)
{
    unsigned h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)name; *p; p++) { h ^= *p; h *= 16777619u; }
    return h ^ ((unsigned)size * 2654435761u);
}
static void cache_path(char *out, int n, unsigned key, const char *ext) { snprintf(out, n, "%sm%08x.%s", mdir, key, ext); }

/* titre affichable : nom sans extension, coupé proprement (UTF-8) */
static void title_of(const char *file, char *out, int sz)
{
    snprintf(out, sz, "%s", file);
    char *dot = strrchr(out, '.');
    if (dot) *dot = 0;
    for (char *p = out; *p; p++) if (*p == '_') *p = ' ';
    int n = (int)strlen(out);
    if (n >= sz) n = sz - 1;
    while (n > 0 && ((unsigned char)out[n] & 0xC0) == 0x80) n--;   /* ne pas couper au milieu d'une lettre */
    out[n] = 0;
}

static long file_size(const char *path)
{
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    return (long)st.st_size;
}

static int pend_has(const char *path)
{
    for (int i = pend_next; i < npend; i++) if (!strcmp(pend[i].path, path)) return 1;
    return 0;
}

static int pend_push(const char *path, const char *name, long size)
{
    if (npend >= MAXPEND || pend_has(path)) return 0;
    snprintf(pend[npend].path, sizeof pend[0].path, "%s", path);
    title_of(name, pend[npend].title, GTM_TITLE);
    pend[npend].key = key_of(name, size);
    npend++;
    return 1;
}

static int trk_cmp(const void *a, const void *b) { return strcmp(((const Trk *)a)->title, ((const Trk *)b)->title); }

static void scan_folder(void)
{
    ntrk = 0;
    DIR *d = opendir(mdir);
    if (!d) return;
    struct dirent *e;
    char path[400];
    while ((e = readdir(d)) != NULL) {
        const char *n = e->d_name;
        if (n[0] == '.') continue;
        if (ext_is(n, ".gtm") && strlen(n) < sizeof trk[0].file && ntrk < MAXTRK) {
            snprintf(path, sizeof path, "%s%s", mdir, n);
            FILE *f = fopen(path, "rb");
            if (!f) continue;
            GtmHeader h;
            int ok = fread(&h, 1, sizeof h, f) == sizeof h && h.magic == GTM_MAGIC && h.blocks > 0;
            fclose(f);
            if (!ok) continue;
            snprintf(trk[ntrk].file, sizeof trk[0].file, "%s", n);
            h.title[GTM_TITLE - 1] = 0;
            snprintf(trk[ntrk].title, GTM_TITLE, "%s", h.title);
            ntrk++;
        }
    }
    rewinddir(d);
    /* fichiers déposés directement dans le dossier musique : à convertir (sauf ceux déjà faits ou illisibles) */
    while ((e = readdir(d)) != NULL) {
        const char *n = e->d_name;
        if (n[0] == '.' || !is_audio(n)) continue;
        snprintf(path, sizeof path, "%s%s", mdir, n);
        long sz = file_size(path);
        if (sz <= 0) continue;
        unsigned k = key_of(n, sz);
        char c[420];
        cache_path(c, sizeof c, k, "gtm");
        if (gtm_valid(c)) continue;
        cache_path(c, sizeof c, k, "bad");
        if (file_exists(c)) continue;
        pend_push(path, n, sz);
    }
    closedir(d);
    qsort(trk, (size_t)ntrk, sizeof trk[0], trk_cmp);
}

int music_mp3_count(void) { return ntrk; }
const char *music_mp3_name(int i) { return i >= 0 && i < ntrk ? trk[i].title : ""; }
int music_import_pending(void) { return npend - pend_next; }
int music_import_failed(void) { return nfailed; }
const char *music_music_dir(void) { return mdir; }

/* tri : dossiers d'abord, puis ordre alphabétique sans tenir compte des majuscules */
static int ci_cmp(const char *a, const char *b)
{
    for (;; a++, b++) {
        int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
        if (x != y) return x - y;
        if (!x) return 0;
    }
}
static int ent_cmp(const void *a, const void *b)
{
    const MusEntry *x = a, *y = b;
    if (x->dir != y->dir) return y->dir - x->dir;
    return ci_cmp(x->name, y->name);
}

int music_browse(const char *dir, MusEntry *out, int max)
{
    int n = 0;
    DIR *d = opendir(dir);
    if (!d) return 0;
    struct dirent *e;
    char path[560];
    while ((e = readdir(d)) != NULL && n < max) {
        const char *nm = e->d_name;
        if (nm[0] == '.' || strlen(nm) >= sizeof out[0].name || strlen(dir) + strlen(nm) + 2 >= sizeof path) continue;
        snprintf(path, sizeof path, "%s%s", dir, nm);   
        struct stat st;
        memset(&st, 0, sizeof st);
        if (stat(path, &st) != 0) continue;
        int isdir = S_ISDIR(st.st_mode);

        if (!isdir && !is_audio(nm)) continue;
        MusEntry *m = &out[n];
        memset(m, 0, sizeof *m);
        snprintf(m->name, sizeof m->name, "%s", nm);
        m->dir = (unsigned char)isdir;
        if (!isdir) {
            m->size_kb = (unsigned)(st.st_size / 1024);
            char c[420];
            cache_path(c, sizeof c, key_of(nm, (long)st.st_size), "gtm");
            m->done = (unsigned char)gtm_valid(c);
        }
        n++;
    }
    closedir(d);
    qsort(out, (size_t)n, sizeof out[0], ent_cmp);
    return n;
}

int music_import_add(const char *dir, const char *name)
{
    char path[560];
    if (strlen(dir) + strlen(name) + 1 >= sizeof pend[0].path) return 0;
    snprintf(path, sizeof path, "%s%s", dir, name);
    long sz = file_size(path);
    if (sz <= 0) return 0;
    unsigned k = key_of(name, sz);
    char c[420];
    cache_path(c, sizeof c, k, "gtm");
    if (gtm_valid(c)) return 0;
    cache_path(c, sizeof c, k, "bad");
    remove(c);                                  /* un choix volontaire annule une ancienne erreur */
    return pend_push(path, name, sz);
}

/* --- importation : décodage en tranches --- */
typedef struct {
    FILE *in, *out;
    char tmp[420], final[420];
    unsigned key;
    char title[GTM_TITLE];
    int kind;                 /* 1 mp3, 2 wav */
    long size;
    mp3dec_t dec;
    unsigned char buf[20480];
    int blen, eof;
    int hz, ch;
    /* rééchantillonnage vers 22050 Hz : moyenne sur la durée de chaque échantillon de sortie */
    float need, accl, accr;
    int16_t blk_pcm[IMA_FRAMES * 2];
    int nblk, idx[2];
    unsigned blocks;
    long frames_out;
    int wav_bits, wav_fmt;
    long wav_left;
    int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
} Import;
static Import *IM;
static int imp_total, imp_done;
static float imp_frac;

float music_import_fraction(void) { return imp_frac; }

static void imp_block_out(int frames)
{
    uint8_t blk[IMA_BLOCK];
    ima_encode_block(IM->blk_pcm, frames, blk, IM->idx);
    fwrite(blk, 1, IMA_BLOCK, IM->out);
    IM->blocks++;
    IM->frames_out += frames;
    IM->nblk = 0;
}

static void imp_emit(float l, float r)
{
    if (l > 32767) l = 32767;
    if (l < -32768) l = -32768;
    if (r > 32767) r = 32767;
    if (r < -32768) r = -32768;
    IM->blk_pcm[IM->nblk * 2] = (int16_t)l;
    IM->blk_pcm[IM->nblk * 2 + 1] = (int16_t)r;
    if (++IM->nblk >= IMA_FRAMES) imp_block_out(IMA_FRAMES);
}

static void imp_feed(const int16_t *in, int frames, int ch)
{
    Import *m = IM;
    float ratio = (float)m->hz / RATE;
    for (int i = 0; i < frames; i++) {
        float l = in[i * ch], r = ch > 1 ? in[i * ch + 1] : l;
        float avail = 1.0f;
        while (avail > 1e-6f) {
            float take = avail < m->need ? avail : m->need;
            m->accl += l * take; m->accr += r * take;
            m->need -= take; avail -= take;
            if (m->need <= 1e-6f) {
                imp_emit(m->accl / ratio, m->accr / ratio);
                m->accl = m->accr = 0;
                m->need += ratio;
            }
        }
    }
}

static void imp_close(int keep)
{
    if (!IM) return;
    if (IM->out) {
        if (keep) {
            long total = IM->frames_out + IM->nblk;
            if (IM->nblk > 0) imp_block_out(IM->nblk);
            GtmHeader h;
            memset(&h, 0, sizeof h);
            h.magic = GTM_MAGIC; h.frames = (unsigned)total; h.rate = RATE; h.blocks = IM->blocks;
            snprintf(h.title, sizeof h.title, "%s", IM->title);
            fseek(IM->out, 0, SEEK_SET);
            fwrite(&h, 1, sizeof h, IM->out);
        }
        if (fclose(IM->out) != 0) keep = 0;     /* carte pleine ou protégée */
    }
    if (IM->in) fclose(IM->in);
    /* on écrit directement le fichier final (en-tête vide tant que ce n'est pas fini) : pas de renommage,
       qui n'est pas géré partout ; un fichier interrompu est simplement ignoré puis refait */
    if (!keep) remove(IM->final);
    free(IM); IM = NULL;
}

static int imp_open(const Pend *pd)
{
    IM = calloc(1, sizeof *IM);
    if (!IM) return 0;
    IM->key = pd->key;
    snprintf(IM->title, sizeof IM->title, "%s", pd->title);
    cache_path(IM->final, sizeof IM->final, pd->key, "gtm");
    snprintf(IM->tmp, sizeof IM->tmp, "%s", IM->final);
    IM->in = fopen(pd->path, "rb");
    if (!IM->in) { free(IM); IM = NULL; return 0; }
    fseek(IM->in, 0, SEEK_END); IM->size = ftell(IM->in); fseek(IM->in, 0, SEEK_SET);
    IM->out = fopen(IM->tmp, "wb");
    if (!IM->out) { fclose(IM->in); free(IM); IM = NULL; return 0; }
    unsigned char zero[GTM_HEAD] = { 0 };
    fwrite(zero, 1, GTM_HEAD, IM->out);
    IM->kind = ext_is(pd->path, ".wav") ? 2 : 1;
    IM->need = 1.0f;     /* sera recalculé à la première trame */
    if (IM->kind == 1) {
        mp3dec_init(&IM->dec);
        /* saute l'étiquette ID3v2 du début (titre, pochette...) : elle peut peser plusieurs centaines de Ko */
        unsigned char h[10];
        if (fread(h, 1, 10, IM->in) == 10 && !memcmp(h, "ID3", 3)) {
            long tag = ((h[6] & 0x7F) << 21) | ((h[7] & 0x7F) << 14) | ((h[8] & 0x7F) << 7) | (h[9] & 0x7F);
            tag += 10 + ((h[5] & 0x10) ? 10 : 0);
            fseek(IM->in, tag, SEEK_SET);
        } else fseek(IM->in, 0, SEEK_SET);
    } else {
        unsigned char h[12];
        if (fread(h, 1, 12, IM->in) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) { imp_close(0); return 0; }
        int got_fmt = 0;
        for (;;) {
            unsigned char ck[8];
            if (fread(ck, 1, 8, IM->in) != 8) { imp_close(0); return 0; }
            long sz = ck[4] | ck[5] << 8 | ck[6] << 16 | (long)ck[7] << 24;
            if (!memcmp(ck, "fmt ", 4)) {
                unsigned char f[16];
                if (sz < 16 || fread(f, 1, 16, IM->in) != 16) { imp_close(0); return 0; }
                IM->wav_fmt = f[0] | f[1] << 8; IM->ch = f[2] | f[3] << 8;
                IM->hz = f[4] | f[5] << 8 | f[6] << 16 | f[7] << 24; IM->wav_bits = f[14] | f[15] << 8;
                if (sz > 16) fseek(IM->in, sz - 16 + (sz & 1), SEEK_CUR); else if (sz & 1) fseek(IM->in, 1, SEEK_CUR);
                got_fmt = 1;
            } else if (!memcmp(ck, "data", 4)) {
                if (!got_fmt || IM->wav_bits != 16 || (IM->wav_fmt != 1 && IM->wav_fmt != 0xFFFE) || IM->ch < 1 || IM->ch > 2 || IM->hz < 4000 || IM->hz > 96000) { imp_close(0); return 0; }
                IM->wav_left = sz;
                IM->need = (float)IM->hz / RATE;
                break;
            } else fseek(IM->in, sz + (sz & 1), SEEK_CUR);
        }
    }
    return 1;
}

#define IMP_MAX_FRAMES ((long)RATE * 60 * 12)    /* 12 minutes au plus par morceau */

/* une tranche de travail ; renvoie 1 tant que le fichier n'est pas terminé */
static int imp_slice(void)
{
    Import *m = IM;
    if (m->kind == 2) {
        int16_t tmp[2048];
        long maxbytes = 1024L * m->ch * 2;
        if (m->wav_left < maxbytes) maxbytes = m->wav_left;
        size_t got = maxbytes > 0 ? fread(tmp, 1, (size_t)maxbytes, m->in) : 0;
        int frames = (int)(got / (size_t)(m->ch * 2));
        if (frames <= 0) return 0;
        imp_feed(tmp, frames, m->ch);
        m->wav_left -= (long)got;
        imp_frac = m->size > 0 ? (float)ftell(m->in) / m->size : 0;
        return m->wav_left > 0 && m->frames_out < IMP_MAX_FRAMES;
    }
    for (int it = 0; it < 4; it++) {
        if (!m->eof && m->blen < 12000) {
            size_t got = fread(m->buf + m->blen, 1, sizeof m->buf - (size_t)m->blen, m->in);
            if (got == 0) m->eof = 1;
            m->blen += (int)got;
        }
        if (m->blen <= 0) return 0;
        mp3dec_frame_info_t info;
        int n = mp3dec_decode_frame(&m->dec, m->buf, m->blen, m->pcm, &info);
        if (info.frame_bytes <= 0) { if (m->eof) return 0; m->blen = 0; continue; }
        if (n > 0 && info.hz > 0 && info.channels > 0) {
            if (m->hz != info.hz) { m->hz = info.hz; m->need = (float)m->hz / RATE; m->accl = m->accr = 0; }
            m->ch = info.channels;
            imp_feed(m->pcm, n, info.channels);
        }
        m->blen -= info.frame_bytes;
        if (m->blen > 0) memmove(m->buf, m->buf + info.frame_bytes, (size_t)m->blen); else m->blen = 0;
        if (m->frames_out > IMP_MAX_FRAMES) return 0;
    }
    imp_frac = m->size > 0 ? (float)ftell(m->in) / m->size : 0;
    return 1;
}

static void imp_mark_bad(const Pend *pd)
{
    char c[420];
    cache_path(c, sizeof c, pd->key, "bad");
    FILE *f = fopen(c, "wb"); if (f) fclose(f);
    nfailed++;
}

void music_import_cancel(void)
{
    if (IM) imp_close(0);
    pend_next = npend = 0;
    imp_total = imp_done = 0; imp_frac = 0;
}

static void imp_finish_all(void)
{
    pend_next = npend = 0;
    imp_total = 0;
    scan_folder();
}

int music_import_step(int *done, int *total, char *name, int namesz)
{
    if (!IM) {
        if (pend_next >= npend) { *done = imp_done; *total = imp_total; imp_finish_all(); return 0; }
        if (imp_total == 0 || pend_next == 0) { imp_total = npend; if (pend_next == 0) { imp_done = 0; nfailed = 0; } }
        if (!imp_open(&pend[pend_next])) {
            imp_mark_bad(&pend[pend_next]);
            pend_next++; imp_done++;
            *done = imp_done; *total = imp_total; return 1;
        }
        imp_frac = 0;
    }
    snprintf(name, (size_t)namesz, "%s", IM->title);
    int more = imp_slice();
    if (!more) {
        int ok = IM->frames_out + IM->nblk > RATE;     /* au moins une seconde de son */
        if (!ok) imp_mark_bad(&pend[pend_next]);
        imp_close(ok);
        if (ok && IM == NULL) { /* fini */ }
        pend_next++; imp_done++;
        imp_frac = 0;
    }
    *done = imp_done; *total = imp_total;
    if (pend_next >= npend && !IM) { imp_finish_all(); return 0; }
    return 1;
}

/* ================================================================= lecture */
/* ================================================================= lecture */
static const char *const radio_prefix[4] = { "", "banjo", "rock", "techno" };
static const char *const radio_names[4][3] = {
    { "", "", "" },
    { "A Little More Day", "Two-Step up the Mountain", "Plein Gaz, Plein Gaz" },
    { "Come Back, Darling", "Beyond the Border", "Hass, du kannst mich nicht" },
    { "Peak-Drive", "Shivers", "Davinci Instrumental Jumpstyle 180 BPM" },
};

static const char *const hct_files[20] = {
    "m1e27b1f9.gtm", "m4ccc8eda.gtm", "m8c961cbd.gtm", "m70d1e0ed.gtm", "m76d10483.gtm",
    "m90c4a2ae.gtm", "m657d5250.gtm", "m3130ca6f.gtm", "m6276d071.gtm", "m89189ae8.gtm",
    "m90060497.gtm", "mab101e87.gtm", "mad51e3ca.gtm", "mb5780e44.gtm", "mbd214d48.gtm",
    "mc349a81b.gtm", "mcb055ec1.gtm", "md52a52c7.gtm", "mdd18468b.gtm", "mdda5c510.gtm"
};
#define NHCT ((int)(sizeof hct_files / sizeof *hct_files))

static const char *const retromix_files[15] = {
    "m1a1074ff.gtm", "m3f4330b4.gtm", "m4c33c8b1.gtm", "m4e5f01f3.gtm", "m9aef80f7.gtm",
    "m9ba3bcde.gtm", "m39b10b3b.gtm", "m64e9f7bd.gtm", "m436e563a.gtm", "m485fd14c.gtm",
    "m4571ec47.gtm", "mcf15295a.gtm", "md3d80a37.gtm", "md5cc20af.gtm", "me18c733c.gtm"
};
#define NRETROMIX ((int)(sizeof retromix_files / sizeof *retromix_files))

static struct {
    int track, idx;
    float vol;
    FILE *gf;
    unsigned blocks_left;
    long frames_left;
    int16_t dec[IMA_FRAMES * 2];
    int dec_n, dec_pos;
    char title[GTM_TITLE + 8];
    unsigned order;
    int failed[MUS_RADIO + 1];
    int rate;
} P = { MUS_NONE, 0, 0.8f };
static int synth_ready;

static void gtm_close(void) { if (P.gf) { fclose(P.gf); P.gf = NULL; } P.dec_n = P.dec_pos = 0; }

/* ouvre un fichier .gtm ; renvoie 0 s'il est absent ou invalide */
static int gtm_open(const char *path, char *out_title, int tsz)
{
    gtm_close();
    P.gf = fopen(path, "rb");
    if (!P.gf) return 0;
    GtmHeader h;
    if (fread(&h, 1, sizeof h, P.gf) != sizeof h || h.magic != GTM_MAGIC || h.blocks == 0 || h.frames == 0) { gtm_close(); return 0; }
    P.blocks_left = h.blocks;
    P.frames_left = (long)h.frames;
    P.rate = h.rate >= 8000 && h.rate <= 48000 ? (int)h.rate : RATE;
    if (out_title && tsz > 0) {
        h.title[GTM_TITLE - 1] = 0;
        snprintf(out_title, (size_t)tsz, "%s", h.title);
    }
    return 1;
}

static int open_current(void)
{
    char path[400];
    int tries = P.track == MUS_RADIO ? (ntrk > 0 ? ntrk : 0) : (P.track == 4 ? NHCT : (P.track == 5 ? NRETROMIX : 3));
    for (int k = 0; k < tries; k++) {
        if (P.track == MUS_RADIO) {
            P.idx = ((P.idx % ntrk) + ntrk) % ntrk;
            snprintf(path, sizeof path, "%s%s", mdir, trk[P.idx].file);
            if (gtm_open(path, NULL, 0)) { snprintf(P.title, sizeof P.title, "%s", trk[P.idx].title); return 1; }
        } else if (P.track == 4) {
            P.idx = ((P.idx % NHCT) + NHCT) % NHCT;
            snprintf(path, sizeof path, "%sradio/%s", p_data_dir(), hct_files[P.idx]);
            char gtitle[GTM_TITLE] = "";
            if (gtm_open(path, gtitle, sizeof gtitle)) {
                snprintf(P.title, sizeof P.title, "%s", gtitle[0] ? gtitle : hct_files[P.idx]);
                return 1;
            }
        } else if (P.track == 5) {
            P.idx = ((P.idx % NRETROMIX) + NRETROMIX) % NRETROMIX;
            snprintf(path, sizeof path, "%sradio/RETRO MIX 16 BIT/%s", p_data_dir(), retromix_files[P.idx]);
            char gtitle[GTM_TITLE] = "";
            if (gtm_open(path, gtitle, sizeof gtitle)) {
                snprintf(P.title, sizeof P.title, "%s", gtitle[0] ? gtitle : retromix_files[P.idx]);
                return 1;
            }
        } else {
            P.idx = ((P.idx % 3) + 3) % 3;
            snprintf(path, sizeof path, "%sradio/%s%d.gtm", p_data_dir(), radio_prefix[P.track], P.idx + 1);
            if (gtm_open(path, NULL, 0)) { snprintf(P.title, sizeof P.title, "%s", radio_names[P.track][P.idx]); return 1; }
        }
        P.idx++;
    }
    return 0;
}

static void start_track_content(void)
{
    if (P.track == MUS_NONE) return;
    if (P.track == MUS_MENU) {
        P.rate = RATE;
        song_start(0);
        snprintf(P.title, sizeof P.title, "%s", songs[0].title);
    } else if (!open_current()) {
        P.failed[P.track] = 1;     /* fichiers absents : on n'insiste pas */
        P.track = MUS_NONE;
        return;
    }
    p_stream_flush();
    p_stream_rate(P.rate);
}

void music_init(void)
{
    if (!synth_ready) {
        for (int i = 0; i < 128; i++) S.freq[i] = 440.0f * powf(2.0f, (i - 69) / 12.0f);
        synth_ready = 1;
    }
    snprintf(mdir, sizeof mdir, "%smusique/", p_save_dir());
    mkdir(mdir, 0777);
    npend = pend_next = 0;
    scan_folder();
    P.order = 12345u;
    memset(P.failed, 0, sizeof P.failed);
}

void music_set_volume(float v)
{
    if (v < 0) v = 0;
    if (v > 1) v = 1;
    if (v != P.vol) { P.vol = v; p_stream_volume(v); }
}

void music_play(int track)
{
    if (!p_stream_ok() || track < 0 || track > MUS_RADIO) return;
    if (P.track == track || (track != MUS_RADIO && P.failed[track]) || (track == MUS_RADIO && ntrk == 0)) return;
    if (!synth_ready) music_init();
    P.track = track;
    P.order = P.order * 1664525u + 1013904223u;
    if (track == MUS_MENU) P.idx = 0;
    else if (track == 4) P.idx = (int)((P.order >> 16) % (unsigned)NHCT);
    else if (track == 5) P.idx = (int)((P.order >> 16) % (unsigned)NRETROMIX);
    else if (track == MUS_RADIO) P.idx = ntrk > 0 ? (int)((P.order >> 16) % (unsigned)ntrk) : 0;
    else P.idx = (int)((P.order >> 16) % 3u);
    p_stream_volume(P.vol);
    start_track_content();
}

void music_stop(void)
{
    gtm_close();
    if (P.track != MUS_NONE) p_stream_flush();
    P.track = MUS_NONE;
}

int music_current(void) { return P.track; }

const char *music_title(int track)
{
    static const char *t[MUS_RADIO + 1] = { "Tema do menu", "Radio Banjo", "Radio Rock", "Radio Techno", "HCT", "Retromix 16 bit", "Meus MP3" };
    return track >= 0 && track <= MUS_RADIO ? t[track] : "";
}

const char *music_now_playing(void) { return P.track == MUS_NONE ? "" : P.title; }

int music_radio_next(int cur, int dir)
{
    int n = cur;
    for (int i = 0; i < 8; i++) {
        n = (n + (dir < 0 ? -1 : 1) + MUS_RADIO + 1) % (MUS_RADIO + 1);
        if (n == MUS_RADIO && ntrk == 0) continue;
        return n;
    }
    return 0;
}

void music_skip(void)
{
    if (P.track == MUS_NONE || P.track == MUS_MENU) return;
    P.idx++;
    start_track_content();
}

int music_mp3_delete(int i)
{
    if (i < 0 || i >= ntrk) return 0;
    if (P.track == MUS_RADIO) music_stop();
    char path[400];
    snprintf(path, sizeof path, "%s%s", mdir, trk[i].file);
    int ok = remove(path) == 0;
    scan_folder();
    return ok;
}

/* prochain bloc décodé ; 0 = le morceau est fini */
static int next_block(void)
{
    if (!P.gf || P.blocks_left == 0 || P.frames_left <= 0) return 0;
    uint8_t blk[IMA_BLOCK];
    if (fread(blk, 1, IMA_BLOCK, P.gf) != IMA_BLOCK) return 0;
    ima_decode_block(blk, P.dec);
    P.blocks_left--;
    P.dec_n = P.frames_left < IMA_FRAMES ? (int)P.frames_left : IMA_FRAMES;
    P.frames_left -= P.dec_n;
    P.dec_pos = 0;
    return 1;
}

void music_update(void)
{
    if (P.track == MUS_NONE || !p_stream_ok()) return;
    for (int round = 0; round < 2; round++) {
        int space = p_stream_space();
        if (space < 512) return;
        if (space > 1024) space = 1024;
        if (P.track == MUS_MENU) {
            int16_t buf[1024 * 2];
            if (song_finished()) song_start(0);
            synth_render(buf, space);
            p_stream_write(buf, space);
            continue;
        }
        if (P.dec_pos >= P.dec_n && !next_block()) {          /* morceau terminé : suivant */
            P.idx++;
            if (!open_current()) { P.failed[P.track] = 1; P.track = MUS_NONE; return; }
            if (!next_block()) { P.failed[P.track] = 1; P.track = MUS_NONE; return; }
            p_stream_rate(P.rate);
        }
        int take = P.dec_n - P.dec_pos;
        if (take > space) take = space;
        p_stream_write(P.dec + P.dec_pos * 2, take);
        P.dec_pos += take;
    }
}
