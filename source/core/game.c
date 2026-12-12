/* Midnight Drive : menus, carrière et déroulement du jeu. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "hud.h"
#include "music.h"

typedef enum {
    ST_TITLE, ST_MAIN, ST_TRACKSEL, ST_CARSEL, ST_SETUP, ST_AIDS, ST_OPTIONS, ST_HELP,
    ST_CAREER, ST_DEALER, ST_GARAGE, ST_TUNING, ST_CHAMPS, ST_CHAMP, ST_CHAMPEND, ST_LICENCES,
    ST_RACE, ST_PAUSE, ST_RESULTS, ST_IMPORT, ST_FILES, ST_COUNT
} State;

enum { LOAD_NONE, LOAD_DEMO, LOAD_RACE };
enum { EV_NONE, EV_OK, EV_BACK, EV_LEFT, EV_RIGHT };

typedef struct { char label[56], value[32]; uint32_t vcol; int adjust, dim; } Item;
typedef struct { const char *name; int car, model, est; float time; } Row;

#define MAX_ITEMS 304
#define MAX_ENT 300
#define ROW_Y 29
#define ROW_H 26
#define ROWS 7

static struct {
    State st, aids_back, import_back;
    Save save;
    Track track;
    int track_ok;
    Race race;
    RaceSetup setup;
    float t, acc;
    int cursor[ST_COUNT], scroll[ST_COUNT];
    Item it[MAX_ITEMS];
    int n, back, preview;
    const char *title, *hint;
    int rep_code;
    float rep_t;
    int load_kind, load_frames;
    State load_to;
    CarGfx show;
    int show_model, show_paint;
    Mesh *disc;
    int ndisc;
    int mode, sel_track, sel_paint, confirm;
    char toast[80];
    float toast_t;
    Row rows[MAX_CARS];
    int nrows, result_pos, result_prize;
    int champ_final, champ_final_id, champ_bonus;
    int final_pts[MAX_CARS];
    Entrant final_opp[MAX_CARS - 1];
    float medals[3];
    int demo_counter, quit, save_failed;
    int shift_up, shift_down;
    int hw_newrec, import_done, import_total, import_ok;
    char import_name[64];
    /* navigateur de fichiers (Mes MP3) */
    MusEntry *fb;
    unsigned char *fb_mark;
    int fb_n, fb_off;
    char fb_dir[300];
} G;

static const char *cam_names[4] = { "Poursuite", "Éloignée", "Capot", "Cockpit" };
static const char *diff_names[4] = { "Facile", "Normal", "Difficile", "Expert" };
static const int champ_points[MAX_CARS] = { 10, 7, 5, 3, 2, 1 };

static const char *yesno(int v) { return v ? "Oui" : "Non"; }
static const char *weather_names[2] = { "Soleil", "Pluie" };

/* pistes proposées : circuits, ou les deux autoroutes en mode « autoroute infinie » */
static int track_ids(int *ids)
{
    int n = 0;
    if (G.mode == RM_HIGHWAY) for (int i = NCIRCUITS; i < NTRACKS; i++) ids[n++] = i;
    else for (int i = 0; i < NCIRCUITS; i++) ids[n++] = i;
    return n;
}
/* lignes du menu de réglages (course rapide, contre-la-montre, autoroute) */
enum { SI_GHOST, SI_LAPS, SI_OPP, SI_DIFF, SI_WEATHER, SI_RADIO, SI_IMPORT, SI_AIDS, SI_GO };
static int setup_items(int *ids)
{
    int n = 0;
    if (G.mode == RM_TIME) { ids[n++] = SI_GHOST; ids[n++] = SI_WEATHER; }
    else if (G.mode == RM_HIGHWAY) { ids[n++] = SI_WEATHER; }
    else { ids[n++] = SI_LAPS; ids[n++] = SI_OPP; ids[n++] = SI_DIFF; ids[n++] = SI_WEATHER; }
    ids[n++] = SI_RADIO;
    if (music_import_pending() > 0) ids[n++] = SI_IMPORT;
    ids[n++] = SI_AIDS; ids[n++] = SI_GO;
    return n;
}
static const char *radio_label(int st) { return st > 0 ? music_title(st) : "Coupée"; }

static void money(char *buf, int len, int v)
{
    if (v >= 1000000) snprintf(buf, len, "%d %03d %03d Cr", v / 1000000, (v / 1000) % 1000, v % 1000);
    else if (v >= 1000) snprintf(buf, len, "%d %03d Cr", v / 1000, v % 1000);
    else snprintf(buf, len, "%d Cr", v);
}

static void toast(const char *s) { snprintf(G.toast, sizeof G.toast, "%s", s); G.toast_t = 2.6f; }
static void store(void)
{
    if (!save_write(&G.save)) { if (!G.save_failed) toast("Impossible d'écrire la sauvegarde (carte SD ?)"); G.save_failed = 1; }
}
static void beep_move(void) { p_audio_beep(880, 0.025f, 0.18f); }
static void beep_ok(void) { p_audio_beep(1250, 0.06f, 0.25f); }
static void beep_back(void) { p_audio_beep(520, 0.06f, 0.25f); }
static void beep_no(void) { p_audio_beep(180, 0.15f, 0.35f); }

static void go(State s)
{
    G.st = s;
    G.confirm = -1;
    if (s == ST_DEALER || s == ST_CARSEL || s == ST_GARAGE) {
        if (s == ST_DEALER) G.sel_paint = car_models[G.cursor[s] % NCARS].paint;
        if (s == ST_GARAGE) G.sel_paint = G.save.paint[G.save.car];
    }
}

static void request_load(int kind, State to)
{
    G.load_kind = kind;
    G.load_frames = 3;
    G.load_to = to;
    p_audio_engine(0, 0, 0);
    p_audio_skid(0);
}

static int demo_loaded(void) { return G.track_ok && G.race.ncars && G.race.set.mode == RM_DEMO; }

static void go_main(void)
{
    if (demo_loaded()) go(ST_MAIN);
    else { G.demo_counter++; request_load(LOAD_DEMO, ST_MAIN); }
}

static void perform_load(void)
{
    if (G.load_kind == LOAD_DEMO) {
        RaceSetup s;
        memset(&s, 0, sizeof s);
        s.mode = RM_DEMO;
        s.track = (G.demo_counter * 5 + 2) % NCIRCUITS;
        s.laps = 99; s.ncars = MAX_CARS; s.difficulty = 2;
        make_opponent(&s.player, 0, 330, 360, 0);
        s.player.model = 3; s.player.paint = 0;
        for (int i = 0; i < MAX_CARS - 1; i++) {
            make_opponent(&s.opp[i], i, 330, 360, 1);
            s.opp[i].model = 1 + (i % 6); s.opp[i].paint = (i * 3 + 2) % NLOOKS;
            memset(s.opp[i].up, 0, UP_COUNT);
        }
        G.setup = s;
    }
    if (G.setup.mode == RM_HIGHWAY) track_set_seed(p_random_seed());
    /* un circuit chargé reste en mémoire ; une autoroute est un réseau neuf à chaque départ */
    if (!G.track_ok || G.track.id != G.setup.track || G.setup.mode == RM_HIGHWAY) { track_load(&G.track, G.setup.track); G.track_ok = 1; }
    race_start(&G.race, &G.setup, &G.track);
    G.race.cam = G.save.camera & 3;
    G.race.show_ghost = G.save.ghost;
    if (G.setup.mode == RM_TIME) {
        float ideal = race_ideal_lap(&G.track, &G.race.car[0].spec);
        G.medals[0] = ideal * 0.97f; G.medals[1] = ideal * 1.04f; G.medals[2] = ideal * 1.14f;
    }
    G.acc = 0;
    G.load_kind = LOAD_NONE;
    go(G.load_to);
}

/* ------------------------------------------------------------ préparation des courses */
static void player_entrant(Entrant *e, int model, int paint, const uint8_t *up)
{
    memset(e, 0, sizeof *e);
    e->model = model; e->paint = paint; e->name = "Vous";
    if (up) memcpy(e->up, up, UP_COUNT);
}

static void setup_arcade(void)
{
    RaceSetup *s = &G.setup;
    memset(s, 0, sizeof *s);
    s->mode = G.mode;
    s->track = G.sel_track;
    s->difficulty = G.save.difficulty;
    s->weather = G.save.weather & 1;
    player_entrant(&s->player, G.save.quick_car, G.save.quick_paint, NULL);
    if (G.mode == RM_TIME) { s->laps = 99; s->ncars = 1; return; }
    if (G.mode == RM_HIGHWAY) { s->laps = 9999; s->ncars = 1; return; }
    s->laps = G.save.laps;
    s->ncars = G.save.opponents + 1;
    s->grid_slot = s->ncars - 1;
    int pp = car_base_pp(G.save.quick_car);
    static int seed;
    seed++;
    for (int i = 0; i < MAX_CARS - 1; i++) {
        make_opponent(&s->opp[i], i, pp, pp + 15, seed);
        if (s->opp[i].paint == G.save.quick_paint) s->opp[i].paint = (s->opp[i].paint + 1) % NLOOKS;
    }
}

static void champ_opponents(Entrant *opp, int id)
{
    int max = champs[id].pp_max;
    int target = max > 1000 ? 690 : max - 6;
    for (int i = 0; i < MAX_CARS - 1; i++) {
        make_opponent(&opp[i], i, target - (i % 3) * 8, max, id + 1);
        if (max > 1000) {
            memset(opp[i].up, 0, UP_COUNT);
            opp[i].model = (i < 2) ? 7 : 6;
            opp[i].up[UP_ENGINE] = opp[i].model == 6 ? 2 : (i == 0);
            opp[i].up[UP_TIRES] = opp[i].model == 6 ? 2 : 0;
        }
    }
}

static int owned_pp(int model)
{
    CarSpec sp;
    car_spec(model, G.save.up[model], &sp);
    return car_pp(&sp);
}

static void start_champ_race(void)
{
    int id = G.save.champ;
    if (id < 0) return;
    const ChampDef *c = &champs[id];
    int car = G.save.champ_car;
    if (owned_pp(car) > c->pp_max) { beep_no(); toast("Voiture trop puissante : démontez des pièces"); return; }
    RaceSetup *s = &G.setup;
    memset(s, 0, sizeof *s);
    s->mode = RM_CHAMP;
    s->track = c->tracks[G.save.champ_race];
    s->laps = c->laps[G.save.champ_race];
    s->ncars = MAX_CARS;
    s->difficulty = G.save.difficulty;
    s->weather = G.save.weather & 1;
    s->grid_slot = G.save.champ_race == 0 ? 5 : 3;
    player_entrant(&s->player, car, G.save.paint[car], G.save.up[car]);
    champ_opponents(s->opp, id);
    beep_ok();
    request_load(LOAD_RACE, ST_RACE);
}

static void start_licence(int id)
{
    const LicenceDef *l = &licences[id];
    RaceSetup *s = &G.setup;
    memset(s, 0, sizeof *s);
    s->mode = RM_LICENCE;
    s->licence = id;
    s->track = l->track;
    s->laps = 1; s->ncars = 1;
    player_entrant(&s->player, l->car, car_models[l->car].paint, NULL);
    request_load(LOAD_RACE, ST_RACE);
}

/* ------------------------------------------------------------ résultats */
static void compute_results(void)
{
    Race *r = &G.race;
    G.nrows = r->ncars;
    G.result_prize = 0;
    G.champ_final = 0;
    G.hw_newrec = 0;
    if (r->set.mode == RM_HIGHWAY) {
        Save *s = &G.save;
        int t = r->set.track, hi = HW_INDEX(t);
        G.nrows = 0; G.result_pos = 0;
        s->races++;
        if (hi >= 0 && hi < NHIGHWAYS) {
            if ((uint32_t)r->hw_score > s->record_ms[t]) { s->record_ms[t] = (uint32_t)r->hw_score; G.hw_newrec = 1; }
            if ((uint32_t)r->hw_dist > s->hw_dist[hi]) s->hw_dist[hi] = (uint32_t)r->hw_dist;
            if (r->hw_near > s->hw_near[hi]) s->hw_near[hi] = (uint16_t)(r->hw_near > 65000 ? 65000 : r->hw_near);
        }
        store();
        return;
    }
    for (int i = 0; i < r->ncars; i++) {
        const Racer *c = &r->car[i];
        Row *o = &G.rows[i];
        o->car = i; o->model = c->model; o->name = i ? c->name : "VOUS";
        o->est = !c->finished;
        if (c->finished) o->time = c->finish_time;
        else {
float avg = r->time > 5 ? c->dist / r->time : 30;
if (avg < 15) avg = 15;
o->time = r->time + (r->laps * r->track->length - c->dist) / avg;
}
}
for (int i = 1; i < G.nrows; i++) {
Row k = G.rows[i];
int j = i - 1;
while (j >= 0 && G.rows[j].time > k.time) { G.rows[j + 1] = G.rows[j]; j--; }
G.rows[j + 1] = k;
}
for (int i = 0; i < G.nrows; i++) if (G.rows[i].car == 0) G.result_pos = i;
Save *s = &G.save;
if (r->set.mode == RM_QUICK || r->set.mode == RM_CHAMP) {
s->races++;
if (G.result_pos == 0 && r->ncars > 1) s->wins++;
}
if (r->set.mode == RM_CHAMP && s->champ >= 0) {
int id = s->champ;
const ChampDef *c = &champs[id];
G.result_prize = c->prize[G.result_pos];
s->credits += G.result_prize;
for (int i = 0; i < G.nrows; i++) s->champ_pts[G.rows[i].car] += champ_points[i];
s->champ_race++;
if (s->champ_race >= c->n) {
int rank = 1;
for (int i = 1; i < MAX_CARS; i++) if (s->champ_pts[i] > s->champ_pts[0]) rank++;
G.champ_final = rank; G.champ_final_id = id;
G.champ_bonus = rank == 1 ? c->bonus : rank == 2 ? c->bonus / 2 : rank == 3 ? c->bonus / 4 : 0;
s->credits += G.champ_bonus;
if (rank <= 3 && (s->trophy[id] == 0 || rank < s->trophy[id])) s->trophy[id] = (uint8_t)rank;
for (int i = 0; i < MAX_CARS; i++) G.final_pts[i] = s->champ_pts[i];
champ_opponents(G.final_opp, id);
s->champ = -1;
}
}
if (r->set.mode == RM_LICENCE && r->lic_result == 1) {
int bit = 1 << r->set.licence;
if (!(s->licences & bit)) {
int before = licence_level(s);
s->licences |= bit;
G.result_prize = licences[r->set.licence].reward;
s->credits += G.result_prize;
if (licence_level(s) > before) { char m[64]; snprintf(m, sizeof m, "%s obtenu !", licence_name(licence_level(s))); toast(m); }
}
}
store();
}
/* ------------------------------------------------------------ navigateur de fichiers (Mes MP3) */
static void files_refresh(void)
{
if (!G.fb) G.fb = (MusEntry *)calloc(MAX_ENT, sizeof(MusEntry));
if (!G.fb_mark) G.fb_mark = (unsigned char )calloc(MAX_ENT, 1);
if (!G.fb || !G.fb_mark) { G.fb_n = 0; return; }
memset(G.fb_mark, 0, MAX_ENT);
G.fb_n = music_browse(G.fb_dir, G.fb, MAX_ENT);
G.fb_off = strlen(G.fb_dir) > strlen(p_sd_root()) ? 1 : 0;     / ligne « dossier précédent » hors de la racine */
G.cursor[ST_FILES] = 0; G.scroll[ST_FILES] = 0;
}
static void files_enter(const char *dir)
{
if (dir != G.fb_dir) snprintf(G.fb_dir, sizeof G.fb_dir, "%s", dir);
files_refresh();
}
static void files_up(void)
{
char *d = G.fb_dir;
size_t n = strlen(d);
if (n <= strlen(p_sd_root())) return;
if (d[n - 1] == '/') d[--n] = 0;
while (n > 0 && d[n - 1] != '/') d[--n] = 0;
if (n < strlen(p_sd_root())) snprintf(d, sizeof G.fb_dir, "%s", p_sd_root());
files_refresh();
}
static int files_marked(void)
{
int n = 0;
for (int i = 0; i < G.fb_n; i++) n += G.fb_mark[i];
return n;
}
/* Importer : les fichiers cochés (ou le fichier sous le curseur) ; renvoie 1 si une conversion démarre */
static int files_start_import(void)
{
int cur = G.cursor[ST_FILES] - G.fb_off;
int any = 0;
for (int i = 0; i < G.fb_n; i++) if (G.fb_mark[i] && !G.fb[i].dir) any += music_import_add(G.fb_dir, G.fb[i].name);
if (!files_marked() && cur >= 0 && cur < G.fb_n && !G.fb[cur].dir) any += music_import_add(G.fb_dir, G.fb[cur].name);
return any > 0 || music_import_pending() > 0;
/* ------------------------------------------------------------ menus */
static Item *add(const char *label, const char *value)
{
    if (G.n >= MAX_ITEMS) return &G.it[MAX_ITEMS - 1];
    Item *i = &G.it[G.n++];
    memset(i, 0, sizeof *i);
    snprintf(i->label, sizeof i->label, "%s", label);
    if (value) snprintf(i->value, sizeof i->value, "%s", value);
    i->vcol = GOLD;
    return i;
}

static void adj(const char *label, const char *value) { add(label, value)->adjust = 1; }

static const char *trophy_name(int t) { return t == 1 ? "Or ★" : t == 2 ? "Argent ★" : "Bronze ★"; }

static void build_menu(void)
{
    char a[64], b[40];
    Save *s = &G.save;
    G.n = 0; G.back = 1; G.hint = NULL; G.title = ""; G.preview = 0;
    switch (G.st) {
    case ST_MAIN:
        G.title = "Menu principal";
        add("Course rapide", NULL);
        add("Autoroute infinie", "NOUVEAU");
        add("Mode Carrière", NULL);
        add("Contre-la-montre", NULL);
        add("Options et aides", NULL);
        add("Commandes", NULL);
        add("Quitter le jeu", NULL);
        G.hint = "A : valider";
        break;
    case ST_TRACKSEL:
        G.title = G.mode == RM_TIME ? "Contre-la-montre : circuit" : G.mode == RM_HIGHWAY ? "Autoroute infinie : route" : "Course rapide : circuit";
        G.preview = 1;
        {
            int ids[NTRACKS], nt = track_ids(ids);
            for (int k = 0; k < nt; k++) {
                int i = ids[k];
                if (G.mode == RM_HIGHWAY) { if (s->record_ms[i]) snprintf(b, sizeof b, "%u pts", (unsigned)s->record_ms[i]); else snprintf(b, sizeof b, "%s", track_defs[i].level); }
                else if (G.mode == RM_TIME && s->record_ms[i]) format_time(b, sizeof b, s->record_ms[i] / 1000.0f);
                else snprintf(b, sizeof b, "%s", track_defs[i].level);
                add(track_defs[i].name, b);
            }
        }
        break;
    case ST_CARSEL:
        G.title = "Choisir une voiture";
        G.preview = 1;
        G.hint = "◀▶ couleur/livrée";
        for (int i = 0; i < NCARS; i++) {
            snprintf(b, sizeof b, "PP %d", car_base_pp(i));
            add(car_models[i].name, b);
        }
        break;
    case ST_SETUP:
        G.title = G.mode == RM_TIME ? "Contre-la-montre" : G.mode == RM_HIGHWAY ? "Autoroute infinie" : "Réglages de la course";
        {
            int ids[MAX_ITEMS], ni = setup_items(ids);
            for (int k = 0; k < ni; k++) {
                switch (ids[k]) {
                case SI_GHOST: adj("Voiture fantôme", yesno(s->ghost)); break;
                case SI_LAPS: snprintf(b, sizeof b, "%d", s->laps); adj("Nombre de tours", b); break;
                case SI_OPP: snprintf(b, sizeof b, "%d", s->opponents); adj("Adversaires", b); break;
                case SI_DIFF: adj("Difficulté", diff_names[s->difficulty & 3]); break;
                case SI_WEATHER: adj("Météo", weather_names[s->weather & 1]); break;
                case SI_RADIO: adj("Radio", radio_label(s->radio)); break;
                case SI_IMPORT: snprintf(b, sizeof b, "%d fichier%s", music_import_pending(), music_import_pending() > 1 ? "s" : ""); add("Convertir mes MP3", b); break;
                case SI_AIDS: add("Aides à la conduite", "▶"); break;
                default: add("DÉPART !", NULL); break;
                }
            }
        }
        break;
    case ST_AIDS:
        G.title = "Aides à la conduite";
        adj("ABS (anti-blocage)", yesno(s->aids.abs));
        adj("Antipatinage (TCS)", yesno(s->aids.tcs));
        adj("Stabilité (ESP)", yesno(s->aids.esp));
        adj("Trajectoire idéale", yesno(s->aids.line));
        adj("Aide au freinage", yesno(s->aids.brake_aid));
        adj("Aide à la direction", yesno(s->aids.steer_aid));
        adj("Boîte de vitesses", s->aids.auto_gear ? "Auto" : "Manuelle");
        add("Préréglage débutant", "tout");
        add("Préréglage expert", "rien");
        break;
    case ST_OPTIONS:
        G.title = "Options";
        add("Aides à la conduite", "▶");
        adj("Caméra", cam_names[s->camera & 3]);
        adj("Difficulté", diff_names[s->difficulty & 3]);
        adj("Son", p_audio_ok() ? yesno(s->sound) : "Indisponible");
        adj("Musique des menus", yesno(s->music));
        snprintf(b, sizeof b, "%d", s->volume); adj("Volume de la musique", b);
        if (music_import_pending() > 0) { snprintf(b, sizeof b, "%d à convertir", music_import_pending()); add("Mes MP3 : choisir sur la carte SD", b); }
        else { snprintf(b, sizeof b, "%d morceau%s", music_mp3_count(), music_mp3_count() > 1 ? "x" : ""); add("Mes MP3 : choisir sur la carte SD", b); }
        add("Effacer mes MP3 importés", G.confirm == 7 ? "Sûr ?" : "");
        add("Effacer la sauvegarde", G.confirm == 8 ? "Sûr ?" : "");
        break;
    case ST_FILES:
        G.title = "Choisir mes MP3";
        if (G.fb_off) add("◀ Dossier précédent", "");
        for (int i = 0; i < G.fb_n; i++) {
            const MusEntry *e = &G.fb[i];
            char lab[56], val[24] = "";
            snprintf(lab, sizeof lab, "%s%s", e->dir ? "▶ " : "", e->name);
            while (strlen(lab) > 3 && d2_text_width(FM, lab) > (e->dir ? 285.0f : 170.0f)) {
                size_t n = strlen(lab) - 1;
                while (n > 0 && ((unsigned char)lab[n] & 0xC0) == 0x80) n--;
                lab[n] = 0;
            }
            if (strlen(lab) < strlen(e->name) + (e->dir ? 3u : 0u)) strncat(lab, "..", sizeof lab - strlen(lab) - 1);
            Item *it = add(lab, "");
            if (!e->dir) {
                if (G.fb_mark[i]) { snprintf(val, sizeof val, "choisi"); it->vcol = GREEN; }
                else if (e->done) { snprintf(val, sizeof val, "déjà fait"); it->vcol = GREY; }
                else if (e->size_kb >= 1024) snprintf(val, sizeof val, "%.1f Mo", e->size_kb / 1024.0f);
                else snprintf(val, sizeof val, "%u Ko", e->size_kb);
                snprintf(it->value, sizeof it->value, "%s", val);
            }
        }
        if (G.n == 0) add("(aucun dossier ni fichier MP3 ici)", "");
        break;
    case ST_HELP:
        G.title = "Commandes";
        add("Retour", NULL);
        break;
    case ST_CAREER:
        G.title = "Mode Carrière";
        add("Championnats", s->champ >= 0 ? "en cours" : "▶");
        add("Permis de conduire", licence_name(licence_level(s)));
        add("Concessionnaire", "▶");
        add("Mon garage", car_models[s->car].name);
        add("Atelier (préparation)", "▶");
        add("Aides à la conduite", "▶");
        add("Menu principal", NULL);
        break;
    case ST_DEALER:
        G.title = "Concessionnaire";
        G.preview = 1;
        G.hint = "◀▶ couleur/livrée";
        for (int i = 0; i < NCARS; i++) {
            if (s->owned[i]) snprintf(b, sizeof b, "Possédée");
            else money(b, sizeof b, car_models[i].price);
            Item *it = add(car_models[i].name, b);
            it->vcol = s->owned[i] ? GREEN : (s->credits >= car_models[i].price ? GOLD : GREY);
        }
        break;
    case ST_GARAGE:
        G.title = "Mon garage";
        adj("Voiture", car_models[s->car].name);
        adj(look_is_livery(G.sel_paint) ? "Livrée" : "Couleur", look_name(G.sel_paint));
        add("Repeindre", "500 Cr");
        add("Aller à l'atelier", "▶");
        add("Retour", NULL);
        break;
    case ST_TUNING:
        G.title = "Atelier";
        for (int i = 0; i < UP_COUNT; i++) {
            int lv = s->up[s->car][i];
            snprintf(a, sizeof a, "%s  %d/%d", up_names[i], lv, up_max[i]);
            if (lv >= up_max[i]) snprintf(b, sizeof b, "MAX");
            else money(b, sizeof b, up_price(s->car, i, lv + 1));
            Item *it = add(a, b);
            if (lv >= up_max[i]) it->vcol = GREEN;
            else if (s->credits < up_price(s->car, i, lv + 1)) it->vcol = GREY;
        }
        add("Démonter toutes les pièces", "remb. 50 %");
        break;
    case ST_CHAMPS:
        G.title = "Championnats";
        G.preview = 1;
        for (int i = 0; i < NCHAMPS; i++) {
            Item *it;
            if (s->champ == i) it = add(champs[i].name, "En cours");
            else if (licence_level(s) < champs[i].licence) { it = add(champs[i].name, licence_name(champs[i].licence)); it->vcol = GREY; it->dim = 1; }
            else it = add(champs[i].name, s->trophy[i] ? trophy_name(s->trophy[i]) : "Ouvert");
        }
        break;
    case ST_CHAMP: {
        const ChampDef *c = &champs[s->champ < 0 ? 0 : s->champ];
        G.title = c->name;
        snprintf(a, sizeof a, "Course %d/%d", s->champ_race + 1, c->n);
        add(a, track_defs[c->tracks[s->champ_race % c->n]].name);
        adj("Météo", weather_names[s->weather & 1]);
        add("Aides à la conduite", "▶");
        add("Abandonner", G.confirm == 3 ? "Sûr ?" : "");
        add("Retour", NULL);
    } break;
    case ST_CHAMPEND:
        G.title = "Championnat terminé";
        G.back = 0;
        add("Continuer", NULL);
        break;
    case ST_LICENCES:
        G.title = "Permis de conduire";
        G.preview = 1;
        for (int i = 0; i < NLICENCES; i++) {
            Item *it;
            if (s->licences & (1 << i)) { it = add(licences[i].name, "Réussi"); it->vcol = GREEN; }
            else { money(b, sizeof b, licences[i].reward); it = add(licences[i].name, b); }
            if (licence_level(s) < i / 2) { it->dim = 1; it->vcol = GREY; }
        }
        break;
    case ST_PAUSE:
        G.title = "PAUSE";
        add("Reprendre", NULL);
        add("Recommencer", NULL);
        add("Aides à la conduite", "▶");
        adj("Caméra", cam_names[G.race.cam & 3]);
        adj("Radio", radio_label(s->radio));
        if (G.setup.mode == RM_TIME) adj("Voiture fantôme", yesno(s->ghost));
        add(G.setup.mode == RM_LICENCE ? "Quitter l'épreuve" : G.setup.mode == RM_HIGHWAY ? "Terminer : voir le score" : "Quitter la course", NULL);
        break;
case ST_RESULTS:
G.title = "Résultats";
G.back = 0;
add("Continuer", NULL);
if (G.setup.mode != RM_CHAMP) add("Recommencer", NULL);
break;
default: break;
}
}
static int menu_input(const Input *in, float dt)
{
if (!G.n) return EV_NONE;
int *cur = &G.cursor[G.st], *sc = &G.scroll[G.st];
if (*cur >= G.n) *cur = G.n - 1;
if (*cur < 0) *cur = 0;
int v = ((in->held & K_UP) || in->stick_y > 0.6f) ? -1 : ((in->held & K_DOWN) || in->stick_y < -0.6f) ? 1 : 0;
int h = v ? 0 : ((in->held & K_LEFT) || in->stick_x < -0.6f) ? -1 : ((in->held & K_RIGHT) || in->stick_x > 0.6f) ? 1 : 0;
int code = v * 10 + h, fire = 0;
if (code != G.rep_code) { G.rep_code = code; G.rep_t = 0.36f; fire = code != 0; }
else if (code) { G.rep_t -= dt; if (G.rep_t <= 0) { fire = 1; G.rep_t = 0.12f; } }
int ev = EV_NONE;
if (fire && v) { *cur = (*cur + v + G.n) % G.n; G.confirm = -1; beep_move(); }
if (fire && h) ev = h < 0 ? EV_LEFT : EV_RIGHT;
if (in->touch_down) {
if (in->ty >= ROW_Y && in->ty < ROW_Y + ROWS * ROW_H) {
int i = *sc + (in->ty - ROW_Y) / ROW_H;
if (i < G.n) {
int same = i == *cur;
if (!same) G.confirm = -1;
*cur = i;
if (G.it[i].adjust && in->tx > 170) ev = in->tx > 245 ? EV_RIGHT : EV_LEFT;
else if (!G.preview || same) ev = EV_OK;
else beep_move();
}
} else if (in->ty >= 213) {
if (in->tx < 88 && G.back) ev = EV_BACK;
else if (G.n > ROWS && in->tx >= 236) { *cur = in->tx < 278 ? (*cur + G.n - 1) % G.n : (*cur + 1) % G.n; G.confirm = -1; }
else if (G.preview && in->tx >= 96 && in->tx < 232) ev = (G.hint && in->tx < 164) ? EV_RIGHT : EV_OK;
}
}
if (*cur < *sc) *sc = *cur;
if (*cur >= *sc + ROWS) *sc = *cur - ROWS + 1;
if (*sc > G.n - ROWS) *sc = G.n - ROWS;
if (*sc < 0) *sc = 0;
if (in->down & K_A) ev = EV_OK;
else if ((in->down & K_B) && G.back) ev = EV_BACK;
return ev;
}
static void menu_draw(void)
{
d2_grad(0, 0, 320, 240, RGB(24, 31, 54), RGB(7, 9, 16));
for (int i = 0; i < 7; i++) d2_quad4(200 + i * 22, 240, 208 + i * 22, 240, 300 + i * 22, 0, 292 + i * 22, 0, RGBA(255, 255, 255, 7));
d2_rect(0, 0, 320, 25, RGBA(0, 0, 0, 150));
d2_rect(0, 25, 320, 2, ACCENT);
d2_quad4(0, 0, 12, 0, 6, 25, 0, 25, ACCENT);
d2_text(18, 4, FM, WHITE, G.title);
if (G.st >= ST_CAREER && G.st <= ST_LICENCES) { char m[32]; money(m, sizeof m, G.save.credits); d2_textr(314, 4, FM, GOLD, m); }
int cur = G.cursor[G.st], sc = G.scroll[G.st];
for (int k = 0; k < ROWS && sc + k < G.n; k++) {
const Item *it = &G.it[sc + k];
float y = ROW_Y + k * ROW_H;
int on = sc + k == cur;
if (on) { d2_grad(6, y + 1, 308, ROW_H - 2, RGB(205, 38, 45), RGB(135, 20, 30)); d2_rect(6, y + 1, 4, ROW_H - 2, WHITE); }
else d2_rect(6, y + 1, 308, ROW_H - 2, RGBA(255, 255, 255, 16));
d2_text(16, y + 4, FM, it->dim ? GREY : WHITE, it->label);
if (it->adjust) {
d2_textr(308, y + 4, FM, on ? WHITE : GREY, "▶");
d2_textr(292, y + 4, FM, on ? WHITE : it->vcol, it->value);
d2_textr(286 - d2_text_width(FM, it->value), y + 4, FM, on ? WHITE : GREY, "◀");
} else if (it->value[0]) d2_textr(308, y + 4, FM, on ? WHITE : it->vcol, it->value);
}
if (G.back) { d2_rect(4, 215, 84, 22, RGB(45, 55, 92)); d2_textc(46, 219, FS, WHITE, "◀ Retour (B)"); }
if (G.st == ST_FILES) {
int nm = files_marked();
d2_rect(92, 215, 140, 22, nm || music_import_pending() ? RGB(30, 130, 60) : RGB(45, 55, 92));
char bt[40];
if (nm) snprintf(bt, sizeof bt, "Importer %d (Y)", nm); else snprintf(bt, sizeof bt, "Importer (Y)");
d2_textc(162, 219, FS, WHITE, bt);
}
if (G.preview) {
if (G.hint) {
d2_rect(96, 215, 66, 22, RGB(45, 55, 92)); d2_textc(129, 219, FS, WHITE, "Livrée ▶");
d2_rect(166, 215, 64, 22, RGB(135, 25, 35)); d2_textc(198, 219, FS, WHITE, "Valider (A)");
} else { d2_rect(112, 215, 100, 22, RGB(135, 25, 35)); d2_textc(162, 219, FS, WHITE, "Valider (A)"); }
} else if (G.hint) d2_textc(165, 219, FS, GREY, G.hint);
if (G.n > ROWS) {
d2_rect(236, 215, 38, 22, RGB(45, 55, 92)); d2_textc(255, 219, FS, WHITE, "▲");
d2_rect(278, 215, 38, 22, RGB(45, 55, 92)); d2_textc(297, 219, FS, WHITE, "▼");
}
}
/* ------------------------------------------------------------ logique des menus */
static void toggle_aid(int i)
{
Aids *a = &G.save.aids;
uint8_t *v[7] = { &a->abs, &a->tcs, &a->esp, &a->line, &a->brake_aid, &a->steer_aid, &a->auto_gear };
if (i >= 0 && i < 7) *v[i] = !*v[i];
}
static int cycle(int v, int d, int n) { return (v + d + n) % n; }
static void quit_race(void)
{
p_audio_engine(0, 0, 0);
p_audio_skid(0);
if (G.setup.mode == RM_CHAMP) go(G.save.champ >= 0 ? ST_CHAMP : ST_CAREER);
else if (G.setup.mode == RM_LICENCE) go(ST_LICENCES);
else go_main();
}
static void handle_menu(int ev)
{
if (ev == EV_NONE) return;
Save *s = &G.save;
int cur = G.cursor[G.st], d = ev == EV_LEFT ? -1 : 1;
switch (G.st) {
case ST_MAIN:
if (ev == EV_BACK) { beep_back(); go(ST_TITLE); }
if (ev != EV_OK) break;
beep_ok();
if (cur == 0 || cur == 1 || cur == 3) {
G.mode = cur == 0 ? RM_QUICK : cur == 1 ? RM_HIGHWAY : RM_TIME;
G.cursor[ST_TRACKSEL] = G.mode == RM_HIGHWAY ? (s->hw_track % NHIGHWAYS) : (s->quick_track % NCIRCUITS);
go(ST_TRACKSEL);
}
else if (cur == 2) { G.cursor[ST_CAREER] = 0; go(ST_CAREER); }
else if (cur == 4) go(ST_OPTIONS);
else if (cur == 5) go(ST_HELP);
else G.quit = 1;
break;
case ST_TRACKSEL:
if (ev == EV_BACK) { beep_back(); go_main(); }
else if (ev == EV_OK) {
int ids[NTRACKS], nt = track_ids(ids);
int id = ids[cur < nt ? cur : 0];
beep_ok(); G.sel_track = id;
if (G.mode == RM_HIGHWAY) s->hw_track = (uint8_t)HW_INDEX(id); else s->quick_track = (uint8_t)id;
G.cursor[ST_CARSEL] = s->quick_car; go(ST_CARSEL); G.sel_paint = s->quick_paint;
}
break;
case ST_CARSEL:
if (ev == EV_BACK) { beep_back(); go(ST_TRACKSEL); }
else if (ev == EV_LEFT || ev == EV_RIGHT) { G.sel_paint = cycle(G.sel_paint, d, NLOOKS); beep_move(); }
else if (ev == EV_OK) {
beep_ok(); s->quick_car = (uint8_t)cur; s->quick_paint = (uint8_t)G.sel_paint; store();
{ int ids[MAX_ITEMS]; G.cursor[ST_SETUP] = setup_items(ids) - 1; }
go(ST_SETUP);
}
break;
case ST_SETUP: {
if (ev == EV_BACK) { beep_back(); go(ST_CARSEL); G.sel_paint = s->quick_paint; break; }
int ids[MAX_ITEMS], ni = setup_items(ids);
int what = cur < ni ? ids[cur] : SI_GO;
if (what == SI_GO && ev == EV_OK) { beep_ok(); store(); setup_arcade(); request_load(LOAD_RACE, ST_RACE); }
else if (what == SI_AIDS && ev == EV_OK) { beep_ok(); G.aids_back = ST_SETUP; go(ST_AIDS); }
else if (what == SI_IMPORT && ev == EV_OK) { beep_ok(); G.import_back = ST_SETUP; G.import_done = G.import_total = G.import_ok = 0; G.import_name[0] = 0; go(ST_IMPORT); }
else if (what != SI_GO && what != SI_AIDS && what != SI_IMPORT) {
beep_move();
if (what == SI_GHOST) s->ghost = !s->ghost;
else if (what == SI_LAPS) s->laps = (uint8_t)(1 + cycle(s->laps - 1, d, 10));
else if (what == SI_OPP) s->opponents = (uint8_t)cycle(s->opponents, d, MAX_CARS);
else if (what == SI_DIFF) s->difficulty = (uint8_t)cycle(s->difficulty, d, 4);
else if (what == SI_WEATHER) s->weather = (uint8_t)!(s->weather & 1);
else if (what == SI_RADIO) s->radio = (uint8_t)music_radio_next(s->radio, d);
}
} break;
case ST_AIDS:
if (ev == EV_BACK) { beep_back(); store(); go(G.aids_back); break; }
beep_move();
if (cur < 7) toggle_aid(cur);
else if (ev == EV_OK && cur == 7) { Aids a = { 1, 1, 1, 1, 1, 1, 1 }; s->aids = a; toast("Toutes les aides activées"); }
else if (ev == EV_OK && cur == 8) { Aids a = { 0, 0, 0, 0, 0, 0, 0 }; s->aids = a; toast("Toutes les aides coupées"); }
break;
case ST_OPTIONS:
if (ev == EV_BACK) { beep_back(); store(); go_main(); break; }
if (cur == 0 && ev == EV_OK) { beep_ok(); G.aids_back = ST_OPTIONS; go(ST_AIDS); }
else if (cur == 1) { s->camera = (uint8_t)cycle(s->camera, d, 4); beep_move(); }
else if (cur == 2) { s->difficulty = (uint8_t)cycle(s->difficulty, d, 4); beep_move(); }
else if (cur == 3) { s->sound = !s->sound; beep_move(); }
else if (cur == 4) { s->music = !s->music; beep_move(); }
else if (cur == 5) { s->volume = (uint8_t)cycle(s->volume, d, 11); beep_move(); }
else if (cur == 6 && ev == EV_OK) {
beep_ok();
if (!G.fb_dir[0]) snprintf(G.fb_dir, sizeof G.fb_dir, "%s", p_sd_root());
files_enter(G.fb_dir);
go(ST_FILES);
}
else if (cur == 7 && ev == EV_OK) {
if (music_mp3_count() == 0) { beep_no(); toast("Aucun morceau importé"); }
else if (G.confirm != 7) { G.confirm = 7; beep_no(); toast("Vos morceaux importés seront effacés (pas les originaux)"); }
else { while (music_mp3_count() > 0 && music_mp3_delete(0)) {} G.confirm = -1; toast("Morceaux importés effacés"); }
}
else if (cur == 8 && ev == EV_OK) {
if (G.confirm != 8) { G.confirm = 8; beep_no(); toast("Carrière et records seront effacés"); }
else {
save_default(s);
for (int i = 0; i < NTRACKS; i++) { char path[256]; ghost_path(path, sizeof path, i); remove(path); }
store(); G.confirm = -1; toast("Sauvegarde effacée");
}
}
break;
case ST_FILES:
if (ev == EV_BACK) { beep_back(); if (G.fb_off) files_up(); else go(ST_OPTIONS); break; }
if (ev != EV_OK) break;
if (G.fb_off && cur == 0) { beep_back(); files_up(); break; }
{
int i = cur - G.fb_off;
if (i < 0 || i >= G.fb_n) break;
const MusEntry *e = &G.fb[i];
if (e->dir) {
char sub[300];
if (strlen(G.fb_dir) + strlen(e->name) + 2 >= sizeof sub) { beep_no(); toast("Chemin trop long"); break; }
snprintf(sub, sizeof sub, "%s%s/", G.fb_dir, e->name);
beep_ok(); files_enter(sub);
} else if (e->done && !G.fb_mark[i]) { beep_no(); toast("Déjà importé"); }
else { G.fb_mark[i] = !G.fb_mark[i]; beep_move(); }
}
break;
case ST_HELP:
if (ev == EV_OK || ev == EV_BACK) { beep_back(); go_main(); }
break;
case ST_CAREER:
if (ev == EV_BACK || (ev == EV_OK && cur == 6)) { beep_back(); go_main(); break; }
if (ev != EV_OK) break;
beep_ok();
if (cur == 0) { if (s->champ >= 0) { G.cursor[ST_CHAMP] = 0; go(ST_CHAMP); } else go(ST_CHAMPS); }
else if (cur == 1) go(ST_LICENCES);
else if (cur == 2) go(ST_DEALER);
else if (cur == 3) go(ST_GARAGE);
else if (cur == 4) go(ST_TUNING);
else if (cur == 5) { G.aids_back = ST_CAREER; go(ST_AIDS); }
break;
case ST_DEALER:
if (ev == EV_BACK) { beep_back(); go(ST_CAREER); }
else if (ev == EV_LEFT || ev == EV_RIGHT) { G.sel_paint = cycle(G.sel_paint, d, NLOOKS); beep_move(); }
else if (ev == EV_OK) {
if (s->owned[cur]) { s->car = (uint8_t)cur; store(); beep_ok(); toast("Voiture sélectionnée dans votre garage"); }
else if (s->credits < car_models[cur].price) { beep_no(); toast("Pas assez de crédits : gagnez des courses !"); }
else if (G.confirm != cur) { G.confirm = cur; beep_ok(); toast("Appuyez encore sur A pour acheter"); }
else {
s->credits -= car_models[cur].price; s->owned[cur] = 1; s->paint[cur] = (uint8_t)G.sel_paint; s->car = (uint8_t)cur;
G.confirm = -1; store(); p_audio_beep(1500, 0.3f, 0.4f); toast("Félicitations pour votre achat !");
}
}
break;
case ST_GARAGE:
if (ev == EV_BACK || (ev == EV_OK && cur == 4)) { beep_back(); go(ST_CAREER); break; }
if (cur == 0) {
int m = s->car;
do m = cycle(m, d, NCARS); while (!s->owned[m]);
s->car = (uint8_t)m; G.sel_paint = s->paint[m]; store(); beep_move();
} else if (cur == 1) { G.sel_paint = cycle(G.sel_paint, d, NLOOKS); beep_move(); }
else if (cur == 2 && ev == EV_OK) {
if (G.sel_paint == s->paint[s->car]) { beep_no(); toast("Choisissez d'abord une autre couleur"); }
else if (s->credits < 500) { beep_no(); toast("Pas assez de crédits"); }
else { s->credits -= 500; s->paint[s->car] = (uint8_t)G.sel_paint; store(); beep_ok(); toast("Voiture repeinte"); }
} else if (cur == 3 && ev == EV_OK) { beep_ok(); go(ST_TUNING); }
break;
case ST_TUNING:
if (ev == EV_BACK) { beep_back(); go(ST_CAREER); break; }
if (ev != EV_OK) break;
if (cur < UP_COUNT) {
int lv = s->up[s->car][cur];
if (lv >= up_max[cur]) { beep_no(); toast("Niveau maximum atteint"); break; }
int price = up_price(s->car, cur, lv + 1);
if (s->credits < price) { beep_no(); toast("Pas assez de crédits"); }
else if (G.confirm != cur) { G.confirm = cur; beep_ok(); toast("Appuyez encore sur A pour installer"); }
else { s->credits -= price; s->up[s->car][cur]++; G.confirm = -1; store(); p_audio_beep(1500, 0.2f, 0.4f); toast("Pièce installée"); }
} else {
if (G.confirm != cur) { G.confirm = cur; beep_ok(); toast("Appuyez encore sur A pour démonter"); break; }
int back = 0;
for (int i = 0; i < UP_COUNT; i++) {
for (int l = 1; l <= s->up[s->car][i]; l++) back += up_price(s->car, i, l) / 2;
s->up[s->car][i] = 0;
}
s->credits += back; G.confirm = -1; store(); beep_ok(); toast("Voiture remise d'origine");
}
break;
case ST_CHAMPS:
if (ev == EV_BACK) { beep_back(); go(ST_CAREER); }
else if (ev == EV_OK) {
if (s->champ == cur) { beep_ok(); G.cursor[ST_CHAMP] = 0; go(ST_CHAMP); break; }
char m[80];
if (licence_level(s) < champs[cur].licence) { beep_no(); snprintf(m, sizeof m, "Il faut d'abord le %s", licence_name(champs[cur].licence)); toast(m); }
else if (owned_pp(s->car) > champs[cur].pp_max) { beep_no(); snprintf(m, sizeof m, "Voiture trop puissante (PP %d)", owned_pp(s->car)); toast(m); }
else if (s->champ >= 0 && G.confirm != cur) { G.confirm = cur; beep_no(); toast("A : abandonner le championnat en cours"); }
else {
s->champ = (int8_t)cur; s->champ_race = 0; s->champ_car = s->car;
memset(s->champ_pts, 0, sizeof s->champ_pts);
store(); beep_ok(); G.cursor[ST_CHAMP] = 0; go(ST_CHAMP);
}
}
break;
case ST_CHAMP:
if (ev == EV_BACK || (ev == EV_OK && cur == 4)) { beep_back(); go(ST_CAREER); break; }
if (cur == 1) { s->weather = (uint8_t)!(s->weather & 1); beep_move(); break; }
if (ev != EV_OK) break;
if (cur == 0) start_champ_race();
else if (cur == 2) { beep_ok(); G.aids_back = ST_CHAMP; go(ST_AIDS); }
else if (cur == 3) {
if (G.confirm != 3) { G.confirm = 3; beep_no(); }
else { s->champ = -1; store(); beep_back(); go(ST_CHAMPS); }
}
break;
case ST_CHAMPEND:
if (ev == EV_OK) { beep_ok(); G.cursor[ST_CAREER] = 0; go(ST_CAREER); }
break;
case ST_LICENCES:
if (ev == EV_BACK) { beep_back(); go(ST_CAREER); }
else if (ev == EV_OK) {
if (licence_level(s) < cur / 2) { beep_no(); toast("Réussissez d'abord le permis précédent"); }
else { beep_ok(); start_licence(cur); }
}
break;
case ST_PAUSE: {
int quit_i = G.setup.mode == RM_TIME ? 6 : 5;
if (ev == EV_BACK || (ev == EV_OK && cur == 0)) { beep_ok(); go(ST_RACE); }
else if (cur == 1 && ev == EV_OK) { beep_ok(); request_load(LOAD_RACE, ST_RACE); }
else if (cur == 2 && ev == EV_OK) { beep_ok(); G.aids_back = ST_PAUSE; go(ST_AIDS); }
else if (cur == 3) { G.race.cam = cycle(G.race.cam, d, 4); s->camera = (uint8_t)G.race.cam; race_camera(&G.race, 1); beep_move(); }
else if (cur == 4) { s->radio = (uint8_t)music_radio_next(s->radio, d); beep_move(); }
else if (cur == 5 && quit_i == 6) { s->ghost = !s->ghost; G.race.show_ghost = s->ghost; beep_move(); }
else if (cur == quit_i && ev == EV_OK && G.setup.mode == RM_HIGHWAY) { beep_ok(); p_audio_engine(0, 0, 0); p_audio_skid(0); compute_results(); G.cursor[ST_RESULTS] = 0; go(ST_RESULTS); }
else if (cur == quit_i && ev == EV_OK) { beep_back(); store(); quit_race(); }
} break;
case ST_RESULTS:
if (ev != EV_OK) break;
beep_ok();
if (cur == 1) request_load(LOAD_RACE, ST_RACE);
else if (G.setup.mode == RM_CHAMP && G.champ_final) { p_audio_engine(0, 0, 0); go(ST_CHAMPEND); }
else quit_race();
break;
default: break;
}
}
/* ======================= JEU PRINCIPAL ======================= */

static int any_confirm(const Input *in) {
    return (in->down & (K_A | K_START)) != 0;
}

static void nav_grid(int *sel, int n, int cols, const Input *in, int *t) {
    if (n <= 0) { *sel = 0; return; }
    int d = menu_dir(in, t);
    if (d == 1) *sel = (*sel + 1) % n;
    else if (d == 2) *sel = (*sel - 1 + n) % n;
    else if (d == 3) *sel = (*sel + cols < n) ? *sel + cols : *sel % cols;
    else if (d == 4) *sel = (*sel - cols >= 0) ? *sel - cols : *sel;
    if (*sel < 0) *sel = 0;
    if (*sel >= n) *sel = n - 1;
}

static void touch_card(const Input *in, float x, float y, float w, float h, int idx, int *sel, int *hit) {
    if (in->touch_down && in->tx >= x && in->tx < x + w && in->ty >= y && in->ty < y + h) {
        if (*sel == idx) *hit = 1;
        else { *sel = idx; p_audio_beep(660, 0.03f, 0.12f); }
    }
}

void game_init(void) {
    memset(&G, 0, sizeof G);
    G.state = ST_TITLE;
    G.title_t = 0.0f;
    G.logo_img = -1;
    G.logo_tried = 0;

    save_defaults(&G.save);
    save_load(&G.save);
    G.opts = G.save.opts;
    G.last_saved = G.save;
    save_dirty_timer = 0.0f;
    if (G.opts.cam_default >= 0 && G.opts.cam_default < 3) G.race.cam = G.opts.cam_default;
    if (G.opts.radio_default >= 0 && G.opts.radio_default < RADIO_COUNT) G.race.radio = G.opts.radio_default;
    G.setup.ai = 5;
    G.setup.laps = 3;
    G.setup.cars = 2;

    tex_build();
    p_tex_set(g_tex, TEX_W, TEX_H);

    mesh_build();
    if (g_vbuf && g_vcount > 0) {
        G.mesh = p_mesh_create(g_vbuf, g_vcount);
    }
    mesh_free_cpu();

    music_init();
    music_set_station(G.race.radio);
    G.active_station = G.race.radio;
}

void game_exit(void) {
    if (memcmp(&G.save, &G.last_saved, sizeof G.save) != 0) save_write(&G.save);
    music_shutdown();
    if (G.mesh) { p_mesh_free(G.mesh); G.mesh = NULL; }
    mesh_free_cpu();
}

static void enter_state(int st) {
    G.prev = G.state;
    G.state = st;
    G.sel = 0;
    G.scroll = 0;
    G.repeat = 0;
}

static void start_race(void) {
    int tr = G.setup.track;
    int m = G.setup.mode;
    if (m == RM_HIGHWAY) tr = TRACK_HIGHWAY;
    else if (m == RM_LICENCE) {
        int li = G.setup.licence_idx;
        if (li < 0) li = 0;
        if (li >= LICENCE_COUNT) li = LICENCE_COUNT - 1;
        tr = LICENCE_TESTS[li].track;
        G.setup.track = tr;
    } else if (tr == TRACK_HIGHWAY) tr = 0;
    G.setup.track = tr;
    if (G.opts.cam_default >= 0 && G.opts.cam_default < 3) G.race.cam = G.opts.cam_default;
    if (G.opts.radio_default >= 0 && G.opts.radio_default < RADIO_COUNT) G.race.radio = G.opts.radio_default;
    race_setup(&G.race, &G.setup, &G.opts, &G.save);
    music_set_station(G.race.radio);
    G.active_station = G.race.radio;
    G.race_saved = 0;
    enter_state(ST_RACE);
}

static void trigger_action(void) {
    if (G.state == ST_MAIN) {
        int s = G.sel;
        if (s == 0) { G.setup.mode = RM_RACE; enter_state(ST_MODE); }
        else if (s == 1) {
            G.setup.mode = RM_CHAMP;
            G.champ.active = 1;
            G.champ.round = 0;
            for (int i = 0; i < 6; i++) G.champ.points[i] = 0;
            G.setup.track = CHAMP_TRACKS[0];
            enter_state(ST_CAR);
        }
        else if (s == 2) { G.setup.mode = RM_HIGHWAY; G.setup.track = TRACK_HIGHWAY; enter_state(ST_CAR); }
        else if (s == 3) { G.setup.mode = RM_LICENCE; enter_state(ST_LICENCE); }
        else if (s == 4) enter_state(ST_GARAGE);
        else if (s == 5) enter_state(ST_DEALER);
        else if (s == 6) enter_state(ST_RADIO);
        else if (s == 7) enter_state(ST_STATS);
        else if (s == 8) enter_state(ST_OPTIONS);
        else if (s == 9) enter_state(ST_CREDITS);
        else if (s == 10) {
            p_audio_engine(0, 0, 0);
            p_audio_skid(0);
            if (memcmp(&G.save, &G.last_saved, sizeof G.save) != 0) save_write(&G.save);
            G.quit = 1;
        }
    } else if (G.state == ST_MODE) {
        if (G.sel == 0) G.setup.mode = RM_RACE;
        else if (G.sel == 1) G.setup.mode = RM_TIME;
        else G.setup.mode = RM_VERSUS;
        if (G.setup.track == TRACK_HIGHWAY) G.setup.track = 0;
        enter_state(ST_TRACK);
    } else if (G.state == ST_PAUSE) {
        if (G.sel == 0) { G.state = ST_RACE; }
        else if (G.sel == 1) { start_race(); }
        else if (G.sel == 5) {
            p_audio_engine(0, 0, 0);
            p_audio_skid(0);
            if (G.setup.mode == RM_HIGHWAY) {
                race_finish_highway(&G.race);
                enter_state(ST_RESULTS);
            } else {
                music_set_station(G.race.radio);
                enter_state(ST_MAIN);
            }
        }
    } else if (G.state == ST_RESULTS) {
        if (G.sel == 0) {
            if (G.setup.mode == RM_CHAMP && G.champ.active) {
                if (G.champ.round + 1 < CHAMP_ROUNDS) {
                    G.champ.round++;
                    G.setup.track = CHAMP_TRACKS[G.champ.round];
                    start_race();
                } else {
                    G.champ.active = 0;
                    enter_state(ST_CHAMP_END);
                }
            } else if (G.setup.mode == RM_LICENCE) {
                enter_state(ST_LICENCE);
            } else {
                enter_state(ST_MAIN);
            }
        } else {
            start_race();
        }
    }
}

static void adjust_action(int dir) {
    if (G.state == ST_PAUSE) {
        if (G.sel == 2) G.opts.assist = (G.opts.assist + dir + 3) % 3;
        else if (G.sel == 3) { G.race.cam = (G.race.cam + dir + 3) % 3; G.opts.cam_default = G.race.cam; }
        else if (G.sel == 4) {
            G.race.radio = (G.race.radio + dir + RADIO_COUNT) % RADIO_COUNT;
            G.opts.radio_default = G.race.radio;
            music_set_station(G.race.radio);
            G.active_station = G.race.radio;
        }
        else if (G.sel == 5 && G.setup.mode == RM_TIME) G.opts.ghost = !G.opts.ghost;
        G.save.opts = G.opts;
    } else if (G.state == ST_OPTIONS) {
        if (G.sel == 0) G.opts.assist = (G.opts.assist + dir + 3) % 3;
        else if (G.sel == 1) G.opts.cam_default = (G.opts.cam_default + dir + 3) % 3;
        else if (G.sel == 2) {
            G.opts.radio_default = (G.opts.radio_default + dir + RADIO_COUNT) % RADIO_COUNT;
            G.race.radio = G.opts.radio_default;
            music_set_station(G.race.radio);
            G.active_station = G.race.radio;
        }
        else if (G.sel == 3) G.opts.sfx_vol = clampi(G.opts.sfx_vol + dir * 10, 0, 100);
        else if (G.sel == 4) G.opts.music_vol = clampi(G.opts.music_vol + dir * 10, 0, 100);
        else if (G.sel == 5) G.opts.mph = !G.opts.mph;
        else if (G.sel == 6) G.opts.ghost = !G.opts.ghost;
        else if (G.sel == 7) G.opts.stereo_3d = !G.opts.stereo_3d;
        else if (G.sel == 8 && dir > 0) {
            if (!G.reset_confirm) G.reset_confirm = 1;
            else { save_defaults(&G.save); G.opts = G.save.opts; G.reset_confirm = 0; save_write(&G.save); G.last_saved = G.save; }
        }
        G.save.opts = G.opts;
    }
}

void game_update(const Input *in, float dt) {
    if (dt > 0.1f) dt = 0.1f;
    if (dt < 0.0f) dt = 0.0f;

    float mvol = (G.opts.music_vol / 100.0f);
    if (G.state == ST_PAUSE) mvol *= 0.45f;
    p_stream_volume(mvol);
    if (G.state == ST_TITLE) {
        if (G.active_station != STATION_TITLE) { music_set_station(STATION_TITLE); G.active_station = STATION_TITLE; }
    } else if (G.active_station != G.race.radio) {
        music_set_station(G.race.radio); G.active_station = G.race.radio;
    }
    music_update(dt);

    if (G.state != ST_RACE) {
        save_dirty_timer += dt;
        if (save_dirty_timer >= 0.75f) {
            save_dirty_timer = 0.0f;
            if (memcmp(&G.save, &G.last_saved, sizeof G.save) != 0) {
                save_write(&G.save);
                G.last_saved = G.save;
            }
        }
    }

    if (G.toast_t > 0.0f) { G.toast_t -= dt; if (G.toast_t < 0.0f) G.toast_t = 0.0f; }

    switch (G.state) {
    case ST_TITLE: {
        G.title_t += dt;
        if (G.title_t > 0.4f && (any_confirm(in) || in->touch_down)) {
            p_audio_beep(880, 0.05f, 0.18f);
            enter_state(ST_MAIN);
        }
        break;
    }
    case ST_TRACK: {
        int n = TRACK_COUNT - 1;
        int hit = 0;
        nav_grid(&G.sel, n, 3, in, &G.repeat);
        for (int i = 0; i < n; i++) {
            float x = 10.0f + (i % 3) * 101.0f;
            float y = 26.0f + (i / 3) * 62.0f;
            touch_card(in, x, y, 97.0f, 56.0f, i, &G.sel, &hit);
        }
        if (any_confirm(in) || hit) {
            G.setup.track = G.sel;
            p_audio_beep(880, 0.04f, 0.16f);
            enter_state(ST_CAR);
        } else if (in->down & K_B) {
            p_audio_beep(440, 0.04f, 0.14f);
            enter_state(ST_MODE);
        }
        break;
    }
    case ST_CAR: {
        int hit = 0;
        nav_grid(&G.sel, CAR_COUNT, 4, in, &G.repeat);
        for (int i = 0; i < CAR_COUNT; i++) {
            float x = 8.0f + (i % 4) * 77.0f;
            float y = 26.0f + (i / 4) * 62.0f;
            touch_card(in, x, y, 73.0f, 56.0f, i, &G.sel, &hit);
        }
        if (any_confirm(in) || hit) {
            if (!G.save.car_unlocked[G.sel]) {
                toast("Voiture verrouillée - achetez-la chez le concessionnaire");
                p_audio_beep(220, 0.08f, 0.20f);
            } else {
                G.setup.car = G.sel;
                p_audio_beep(880, 0.04f, 0.16f);
                if (G.setup.mode == RM_TIME || G.setup.mode == RM_HIGHWAY || G.setup.mode == RM_CHAMP) start_race();
                else enter_state(ST_SETUP);
            }
        } else if (in->down & K_B) {
            p_audio_beep(440, 0.04f, 0.14f);
            if (G.setup.mode == RM_CHAMP) { G.champ.active = 0; enter_state(ST_MAIN); }
else if (G.setup.mode == RM_HIGHWAY) enter_state(ST_MAIN);
else enter_state(ST_TRACK);
}
break;
}
case ST_SETUP: {
int d = menu_dir(in, &G.repeat);
if (d == 3) { G.sel = (G.sel + 1) % 3; p_audio_beep(660, 0.03f, 0.12f); }
else if (d == 4) { G.sel = (G.sel + 2) % 3; p_audio_beep(660, 0.03f, 0.12f); }
else if (d == 1 || d == 2) {
int s = (d == 1) ? 1 : -1;
if (G.sel == 0) G.setup.ai = clampi(G.setup.ai + s, 1, 5);
else if (G.sel == 1) G.setup.laps = clampi(G.setup.laps + s, 1, 9);
else G.setup.cars = clampi(G.setup.cars + s, 2, 6);
p_audio_beep(770, 0.03f, 0.12f);
}
if (any_confirm(in)) {
p_audio_beep(1040, 0.06f, 0.20f);
start_race();
} else if (in->down & K_B) {
p_audio_beep(440, 0.04f, 0.14f);
enter_state(ST_CAR);
}
break;
}
case ST_LICENCE: {
int hit = 0;
nav_grid(&G.sel, LICENCE_COUNT, 4, in, &G.repeat);
for (int i = 0; i < LICENCE_COUNT; i++) {
float x = 8.0f + (i % 4) * 77.0f;
float y = 26.0f + (i / 4) * 62.0f;
touch_card(in, x, y, 73.0f, 56.0f, i, &G.sel, &hit);
}
if (any_confirm(in) || hit) {
G.setup.licence_idx = G.sel;
G.setup.car = LICENCE_TESTS[G.sel].car;
p_audio_beep(1040, 0.06f, 0.20f);
start_race();
} else if (in->down & K_B) {
p_audio_beep(440, 0.04f, 0.14f);
enter_state(ST_MAIN);
}
break;
}
case ST_GARAGE: {
int hit = 0;
nav_grid(&G.sel, CAR_COUNT, 4, in, &G.repeat);
for (int i = 0; i < CAR_COUNT; i++) {
float x = 8.0f + (i % 4) * 77.0f;
float y = 26.0f + (i / 4) * 62.0f;
touch_card(in, x, y, 73.0f, 56.0f, i, &G.sel, &hit);
}
if ((any_confirm(in) || hit) && G.save.car_unlocked[G.sel]) {
G.setup.car = G.sel;
p_audio_beep(880, 0.04f, 0.16f);
enter_state(ST_UPGRADE);
} else if (in->down & K_B) {
p_audio_beep(440, 0.04f, 0.14f);
enter_state(ST_MAIN);
}
break;
}
case ST_UPGRADE: {
int c = G.setup.car;
int d = menu_dir(in, &G.repeat);
if (d == 3) { G.sel = (G.sel + 1) % 3; p_audio_beep(660, 0.03f, 0.12f); }
else if (d == 4) { G.sel = (G.sel + 2) % 3; p_audio_beep(660, 0.03f, 0.12f); }
if (any_confirm(in)) {
int lv = G.save.up[c][G.sel];
if (lv >= 3) { toast("Niveau maximum atteint !"); p_audio_beep(300, 0.05f, 0.15f); }
else {
int cost = upgrade_cost(c, G.sel, lv);
if (G.save.credits < cost) { toast("Crédits insuffisants !"); p_audio_beep(220, 0.08f, 0.20f); }
else {
G.save.credits -= cost;
G.save.up[c][G.sel]++;
toast("Amélioration installée !");
p_audio_beep(1180, 0.06f, 0.22f);
}
}
} else if (in->down & K_B) {
p_audio_beep(440, 0.04f, 0.14f);
enter_state(ST_GARAGE);
}
break;
}
case ST_DEALER: {
int hit = 0;
nav_grid(&G.sel, CAR_COUNT, 4, in, &G.repeat);
for (int i = 0; i < CAR_COUNT; i++) {
float x = 8.0f + (i % 4) * 77.0f;
float y = 26.0f + (i / 4) * 62.0f;
touch_card(in, x, y, 73.0f, 56.0f, i, &G.sel, &hit);
}
if (any_confirm(in) || hit) {
if (G.save.car_unlocked[G.sel]) {
toast("Voiture déjà achetée !");
p_audio_beep(440, 0.04f, 0.14f);
} else {
int price = CAR_SPECS[G.sel].price;
if (G.save.credits < price) { toast("Crédits insuffisants !"); p_audio_beep(220, 0.08f, 0.20f); }
else {
G.save.credits -= price;
G.save.car_unlocked[G.sel] = 1;
G.setup.car = G.sel;
toast("Nouvelle voiture débloquée !");
p_audio_beep(1320, 0.08f, 0.24f);
}
}
} else if (in->down & K_B) {
p_audio_beep(440, 0.04f, 0.14f);
enter_state(ST_MAIN);
}
break;
}
case ST_RADIO: {
int d = menu_dir(in, &G.repeat);
if (d == 3) {
G.race.radio = (G.race.radio + 1) % RADIO_COUNT;
G.opts.radio_default = G.race.radio;
G.save.opts = G.opts;
music_set_station(G.race.radio);
G.active_station = G.race.radio;
p_audio_beep(660, 0.03f, 0.12f);
} else if (d == 4) {
G.race.radio = (G.race.radio + RADIO_COUNT - 1) % RADIO_COUNT;
G.opts.radio_default = G.race.radio;
G.save.opts = G.opts;
music_set_station(G.race.radio);
G.active_station = G.race.radio;
p_audio_beep(660, 0.03f, 0.12f);
}
if (G.race.radio == STATION_MP3) {
if (any_confirm(in)) enter_state(ST_MP3);
}
if (in->down & K_B) {
p_audio_beep(440, 0.04f, 0.14f);
enter_state(ST_MAIN);
}
break;
}
case ST_MP3: {
if (!G.mp3_init) {
strcpy(G.mp3_dir, p_sd_root());
G.mp3_count = music_browse(G.mp3_dir, G.mp3_list, 128);
G.mp3_init = 1;
}
int d = menu_dir(in, &G.repeat);
if (G.mp3_count > 0) {
if (d == 3) { G.sel = (G.sel + 1) % G.mp3_count; p_audio_beep(660, 0.03f, 0.12f); }
else if (d == 4) { G.sel = (G.sel + G.mp3_count - 1) % G.mp3_count; p_audio_beep(660, 0.03f, 0.12f); }
}
if (any_confirm(in) && G.mp3_count > 0) {
MusEntry e = &G.mp3_list[G.sel];
char full[560];
snprintf(full, sizeof full, "%s%s", G.mp3_dir, e->name);
if (e->isdir) {
snprintf(G.mp3_dir, sizeof G.mp3_dir, "%s/", full);
G.mp3_count = music_browse(G.mp3_dir, G.mp3_list, 128);
G.sel = 0;
} else {
int slot = music_mp3_count();
if (music_mp3_import(full, e->name, slot)) {
toast("Musique importée dans Mes MP3 !");
p_audio_beep(1180, 0.06f, 0.22f);
} else {
toast("Erreur d'importation audio");
p_audio_beep(220, 0.08f, 0.20f);
}
}
} else if (in->down & K_B) {
p_audio_beep(440, 0.04f, 0.14f);
enter_state(ST_RADIO);
}
break;
}
case ST_RACE: {
if (in->down & K_START) {
p_audio_engine(0, 0, 0);
p_audio_skid(0);
enter_state(ST_PAUSE);
break;
}
/ Troca de rádio com Analógico Direito (C-Stick) ou toque no painel inferior /
if (in->down & K_CRIGHT) {G.race.radio = (G.race.radio + 1) % RADIO_COUNT;
music_set_station(G.race.radio);
G.active_station = G.race.radio;
toast(radio_label(G.race.radio));
} else if (in->down & K_CLEFT) {G.race.radio = (G.race.radio + RADIO_COUNT - 1) % RADIO_COUNT;
music_set_station(G.race.radio);
G.active_station = G.race.radio;
toast(radio_label(G.race.radio));
}
/ Troca de câmera APENAS pelo botão Triângulo (K_X) — não pelos gatilhos nem analógico */
if (in->down & K_X) {
G.race.cam = (G.race.cam + 1) % 3;
G.opts.cam_default = G.race.cam;
}
race_update(&G.race, in, dt, &G.opts, &G.save);
if (G.race.finished && !G.race_saved) {
G.race_saved = 1;
race_apply_results(&G.race, &G.setup, &G.save, &G.champ, &G.last_res);
save_write(&G.save);
G.last_saved = G.save;
p_audio_engine(0, 0, 0);
p_audio_skid(0);
enter_state(ST_RESULTS);
}
break;
}
case ST_CHAMP_END: {
if (any_confirm(in) || (in->down & K_B)) {
p_audio_beep(880, 0.05f, 0.18f);
enter_state(ST_MAIN);
}
break;
}
default: {
build_menu();
if (G.item_n > 0) {
int d = menu_dir(in, &G.repeat);
if (d == 3) { G.sel = (G.sel + 1) % G.item_n; G.reset_confirm = 0; p_audio_beep(660, 0.03f, 0.12f); }
else if (d == 4) { G.sel = (G.sel + G.item_n - 1) % G.item_n; G.reset_confirm = 0; p_audio_beep(660, 0.03f, 0.12f); }
else if (d == 1 || d == 2) {
if (G.items[G.sel].adj) {
adjust_action(d == 1 ? 1 : -1);
p_audio_beep(770, 0.03f, 0.12f);
}
}
if (in->touch_down) {
for (int i = 0; i < G.item_n; i++) {
float y = 26.0f + i * 20.0f;
if (y > 220.0f) break;
if (in->tx >= 12.0f && in->tx < 308.0f && in->ty >= y && in->ty < y + 18.0f) {
if (G.sel == i) {
if (G.items[i].adj) adjust_action(1);
else trigger_action();
} else {
G.sel = i;
p_audio_beep(660, 0.03f, 0.12f);
}
}
}
}
if (any_confirm(in)) {
if (G.items[G.sel].adj) adjust_action(1);
else trigger_action();
p_audio_beep(880, 0.04f, 0.16f);
}
}
if ((in->down & K_B) && G.back > 0) {
p_audio_beep(440, 0.04f, 0.14f);
enter_state(G.back);
}
break;
}
}
}
/* ======================= RENDERISATION ======================= */
static void draw_top_title(void) {
if (!G.logo_tried) {
G.logo_tried = 1;
char p[256];
snprintf(p, sizeof p, "%slogo.bin", p_data_dir());
FILE *f = fopen(p, "rb");
if (f) {
uint8_t hdr[8];
if (fread(hdr, 1, 8, f) == 8) {
int w = hdr[0] | (hdr[1] << 8) | (hdr[2] << 16) | (hdr[3] << 24);
int h = hdr[4] | (hdr[5] << 8) | (hdr[6] << 16) | (hdr[7] << 24);
if (w > 0 && h > 0 && w <= 1024 && h <= 1024) {
size_t sz = (size_t)w * (size_t)h * 4;
uint8_t *px = (uint8_t *)malloc(sz);
if (px && fread(px, 1, sz, f) == sz) {
G.logo_img = p_img_create(px, w, h);
G.logo_w = w;
G.logo_h = h;
}
free(px);
}
}
fclose(f);
}
}
p_mode2d();
ui_begin();
if (G.logo_img >= 0) {
ui_flush();
float lw = 320.0f;
float lh = lw * ((float)G.logo_h / (float)(G.logo_w > 0 ? G.logo_w : 1));
if (lh > 140.0f) { lh = 140.0f; lw = lh * ((float)G.logo_w / (float)(G.logo_h > 0 ? G.logo_h : 1)); }
p_img_draw(G.logo_img, (400.0f - lw) * 0.5f, 26.0f, lw, lh, 0xFFFFFFFFu);
} else {
draw_str_c("MIDNIGHT DRIVE", 200.0f, 60.0f, 3.0f, COL_ACCENT);
}
if (fmodf(G.title_t, 1.0f) < 0.65f) {
draw_str_c("APPUYEZ SUR CROIX / START", 200.0f, 186.0f, 1.3f, COL_WHITE);
}
draw_str_c("EDITION PS VITA - v1.0", 200.0f, 218.0f, 1.0f, COL_DIM);
ui_flush();
}
static void draw_bot_menu(void) {
p_mode2d();
ui_begin();
ui_rect(0, 0, 320, 240, COL_BG);
ui_rect(0, 0, 320, 20, COL_PANEL);
ui_rect(0, 19, 320, 1, COL_ACCENT);
draw_str(G.title ? G.title : "MIDNIGHT DRIVE", 10.0f, 6.0f, 1.1f, COL_WHITE);
char cr[32];
snprintf(cr, sizeof cr, "%d CR", G.save.credits);
draw_str_r(cr, 310.0f, 6.0f, 1.1f, COL_GOLD);
if (G.state == ST_MAIN || G.state == ST_MODE || G.state == ST_OPTIONS || G.state == ST_PAUSE || G.state == ST_RESULTS || G.state == ST_STATS || G.state == ST_CREDITS) {
build_menu();
int first = 0;
if (G.sel >= 9) first = G.sel - 8;
for (int i = first; i < G.item_n && (i - first) < 10; i++) {
float y = 26.0f + (i - first) * 20.0f;
int is_sel = (i == G.sel);
if (is_sel) {
ui_rect(8, y - 1, 304, 18, COL_SEL);
ui_rect(8, y - 1, 3, 18, COL_ACCENT);
}
draw_str(G.items[i].lbl, 16.0f, y + 3.0f, 1.05f, is_sel ? COL_WHITE : COL_DIM);
if (G.items[i].val) {
draw_str_r(G.items[i].val, 304.0f, y + 3.0f, 1.05f, is_sel ? COL_GOLD : COL_ACCENT2);
}
}
} else if (G.state == ST_TRACK) {
for (int i = 0; i < TRACK_COUNT - 1; i++) {
float x = 10.0f + (i % 3) * 101.0f;
float y = 26.0f + (i / 3) * 62.0f;
int is_sel = (i == G.sel);
ui_rect(x, y, 97, 56, is_sel ? COL_SEL : COL_PANEL);
ui_outline(x, y, 97, 56, 1.5f, is_sel ? COL_ACCENT : COL_BORDER);
draw_str(TRACK_SPECS[i].name, x + 5.0f, y + 6.0f, 0.95f, COL_WHITE);
draw_str(TRACK_SPECS[i].env, x + 5.0f, y + 20.0f, 0.85f, COL_DIM);
char dist[24];
snprintf(dist, sizeof dist, "%.1f KM", TRACK_SPECS[i].length / 1000.0f);
draw_str(dist, x + 5.0f, y + 38.0f, 0.9f, COL_ACCENT2);
}
} else if (G.state == ST_CAR || G.state == ST_GARAGE || G.state == ST_DEALER) {
for (int i = 0; i < CAR_COUNT; i++) {
float x = 8.0f + (i % 4) * 77.0f;
float y = 26.0f + (i / 4) * 62.0f;
int is_sel = (i == G.sel);
int unl = G.save.car_unlocked[i];
ui_rect(x, y, 73, 56, is_sel ? COL_SEL : COL_PANEL);
ui_outline(x, y, 73, 56, 1.5f, is_sel ? COL_ACCENT : COL_BORDER);
draw_str(CAR_SPECS[i].name, x + 4.0f, y + 5.0f, 0.85f, unl ? COL_WHITE : COL_DIM);
if (!unl) {
char pr[20];
snprintf(pr, sizeof pr, "%dCR", CAR_SPECS[i].price);
draw_str(pr, x + 4.0f, y + 38.0f, 0.85f, COL_GOLD);
} else {
draw_str("OK", x + 4.0f, y + 38.0f, 0.85f, COL_GREEN);
}
}
} else if (G.state == ST_LICENCE) {
for (int i = 0; i < LICENCE_COUNT; i++) {
float x = 8.0f + (i % 4) * 77.0f;
float y = 26.0f + (i / 4) * 62.0f;
int is_sel = (i == G.sel);
ui_rect(x, y, 73, 56, is_sel ? COL_SEL : COL_PANEL);
ui_outline(x, y, 73, 56, 1.5f, is_sel ? COL_ACCENT : COL_BORDER);
char code[16];
snprintf(code, sizeof code, "TEST %d", i + 1);
draw_str(code, x + 4.0f, y + 6.0f, 0.95f, COL_WHITE);
int med = G.save.licence_medal[i];
const char *ml = med == 3 ? "OR" : med == 2 ? "ARGENT" : med == 1 ? "BRONZE" : "-";
draw_str(ml, x + 4.0f, y + 36.0f, 0.9f, med == 3 ? COL_GOLD : COL_ACCENT2);
}
} else if (G.state == ST_SETUP) {
const char *lbls[3] = {"Adversaires IA", "Nombre de tours", "Total voitures"};
int vals[3] = {G.setup.ai, G.setup.laps, G.setup.cars};
for (int i = 0; i < 3; i++) {
float y = 40.0f + i * 32.0f;
if (i == G.sel) ui_rect(12, y - 4, 296, 24, COL_SEL);
draw_str(lbls[i], 20.0f, y + 2.0f, 1.1f, COL_WHITE);
char vb[16];
snprintf(vb, sizeof vb, "< %d >", vals[i]);
draw_str_r(vb, 300.0f, y + 2.0f, 1.1f, COL_GOLD);
}
draw_str_c("CROIX : DEMARRER LA COURSE", 160.0f, 180.0f, 1.1f, COL_ACCENT);
} else if (G.state == ST_UPGRADE) {
int c = G.setup.car;
const char *ul[3] = {"Moteur (Vitesse)", "Turbo (Acceleration)", "Pneus (Adherence)"};
for (int i = 0; i < 3; i++) {
float y = 36.0f + i * 44.0f;
int lv = G.save.up[c][i];
if (i == G.sel) ui_rect(10, y - 3, 300, 36, COL_SEL);
draw_str(ul[i], 18.0f, y + 2.0f, 1.05f, COL_WHITE);
char st[32];
if (lv >= 3) snprintf(st, sizeof st, "NV 3/3 (MAX)");
else snprintf(st, sizeof st, "NV %d/3 - %d CR", lv, upgrade_cost(c, i, lv));
draw_str(st, 18.0f, y + 18.0f, 0.95f, COL_GOLD);
}
} else if (G.state == ST_RADIO) {
draw_str_c("STATION ACTIVE", 160.0f, 54.0f, 1.1f, COL_DIM);
ui_rect(24, 78, 272, 36, COL_PANEL);
ui_outline(24, 78, 272, 36, 1.5f, COL_ACCENT);
draw_str_c(radio_label(G.race.radio), 160.0f, 90.0f, 1.3f, COL_WHITE);
draw_str_c("HAUT / BAS : CHANGER DE STATION", 160.0f, 134.0f, 0.95f, COL_ACCENT2);
if (G.race.radio == STATION_MP3) {
draw_str_c("CROIX : IMPORTER DES MP3", 160.0f, 162.0f, 1.0f, COL_GOLD);
}
} else if (G.state == ST_MP3) {
draw_str(G.mp3_dir, 10.0f, 24.0f, 0.85f, COL_ACCENT2);
int first = G.sel >= 8 ? G.sel - 7 : 0;
for (int i = first; i < G.mp3_count && (i - first) < 9; i++) {
float y = 40.0f + (i - first) * 20.0f;
if (i == G.sel) ui_rect(8, y - 1, 304, 18, COL_SEL);
draw_str(G.mp3_list[i].name, 14.0f, y + 3.0f, 0.95f, G.mp3_list[i].isdir ? COL_GOLD : COL_WHITE);
}
} else if (G.state == ST_CHAMP_END) {
draw_str_c("CHAMPIONNAT TERMINE !", 160.0f, 60.0f, 1.4f, COL_GOLD);
draw_str_c("CROIX : RETOUR AU MENU", 160.0f, 180.0f, 1.1f, COL_WHITE);
}
if (G.toast_t > 0.0f && G.toast_msg[0]) {
ui_rect(12, 212, 296, 20, 0xE8101018u);
ui_outline(12, 212, 296, 20, 1.0f, COL_ACCENT);
draw_str_c(G.toast_msg, 160.0f, 218.0f, 0.95f, COL_WHITE);
}
ui_flush();
}
void game_render(float iod) {
(void)iod;
p_begin_frame();
if (G.state == ST_RACE || G.state == ST_PAUSE) {
p_target(SCR_TOP_LEFT, 0xFF88CCEEu);
race_render_top(&G.race, G.mesh, 0.0f, &G.opts);
p_target(SCR_BOTTOM, 0);
race_render_bottom(&G.race, &G.opts);
if (G.state == ST_PAUSE) {
draw_bot_menu();
}
} else if (G.state == ST_TITLE) {
p_target(SCR_TOP_LEFT, 0xFF151828u);
draw_top_title();
} else {
p_target(SCR_TOP_LEFT, 0xFF151828u);
p_mode2d();
ui_begin();
draw_str_c("MIDNIGHT DRIVE", 200.0f, 24.0f, 2.0f, COL_ACCENT);
if (G.state == ST_CAR || G.state == ST_GARAGE || G.state == ST_DEALER) {
int c = G.sel;
draw_str_c(CAR_SPECS[c].name, 200.0f, 66.0f, 1.6f, COL_WHITE);
char sp[64];
snprintf(sp, sizeof sp, "VITESSE: %d  ACCEL: %d  TENUE: %d", CAR_SPECS[c].top_speed, CAR_SPECS[c].accel, CAR_SPECS[c].grip);
draw_str_c(sp, 200.0f, 102.0f, 1.05f, COL_ACCENT2);
} else if (G.state == ST_TRACK) {
int t = G.sel;
draw_str_c(TRACK_SPECS[t].name, 200.0f, 70.0f, 1.7f, COL_WHITE);
draw_str_c(TRACK_SPECS[t].env, 200.0f, 106.0f, 1.15f, COL_GOLD);
}
ui_flush();
p_target(SCR_BOTTOM, 0xFF0E1018u);
draw_bot_menu();
}
p_end_frame();
}
