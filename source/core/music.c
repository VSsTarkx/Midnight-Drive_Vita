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
{
if (!p_stream_ok() || track < 0 || track > MUS_RADIO) return;
if (P.track == track || (track != MUS_RADIO && P.failed[track]) || (track == MUS_RADIO && ntrk == 0)) return;
if (!synth_ready) music_init();
P.track = track;
P.order = P.order * 1664525u + 1013904223u;
P.idx = track == MUS_MENU ? 0 : (int)((P.order >> 16) % 3u);       /* on ne commence pas toujours par le même morceau */
if (track == MUS_RADIO) P.idx = ntrk > 0 ? (int)((P.order >> 16) % (unsigned)ntrk) : 0;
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
static const char *t[MUS_RADIO + 1] = { "Thème du menu", "Radio Banjo", "Radio Rock", "Radio Techno", "Mes MP3" };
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
