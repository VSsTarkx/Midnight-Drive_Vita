/* Midnight Drive : menus, carrière et déroulement du jeu. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "hud.h"
#include "music.h"
#include "lang.h"
#include "trophies.h"
#define ST_TROPHIES 99

static int tr_sel = 0;
static int tr_popup_id = -1;
static float tr_popup_t = 0.0f;
static void store(void);
static void trophies_sync(Save *s, uint16_t earned)
{
    uint16_t fresh = (uint16_t)(earned & ~s->trophies);
    if (!fresh) return;
    int last = -1;
    for (int i = 0; i < 15; i++) {
        if (fresh & (1u << i)) {
            s->trophies |= (uint16_t)(1u << i);
            last = i;
        }
    }
    if ((s->trophies & 0x7FFFu) == 0x7FFFu && !(s->trophies & (1u << 15))) {
        s->trophies |= (uint16_t)(1u << 15);
        last = 15;
    }
    if (last >= 0) {
        tr_popup_id = last;
        tr_popup_t = 3.5f;
        p_audio_beep(1046, 0.08f, 0.45f);
        p_audio_beep(1396, 0.14f, 0.45f);
        store();
    }
}

void p_set_perf_mode(int mode);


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

static const char *cam_name(int i) { int k[4] = { STR_CAM_CHASE, STR_CAM_FAR, STR_CAM_HOOD, STR_CAM_COCKPIT }; return tr(k[i & 3]); }
static const char *diff_name(int i) { int k[4] = { STR_EASY, STR_MEDIUM, STR_HARD, STR_DIFF_EXPERT }; return tr(k[i & 3]); }
static const int champ_points[MAX_CARS] = { 10, 7, 5, 3, 2, 1 };

static const char *yesno(int v) { return v ? tr(STR_YES) : tr(STR_NO); }
static const char *weather_name(int i)
{
    static const char *names[6] = {
        "Dia / Sol", "Chuva", "Neve", "Noite", "Noite + Nevoa", "Noite + Chuva"
    };
    return names[((i % 6) + 6) % 6];
}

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
static const char *radio_label(int st) { return st > 0 ? music_title(st) : "Desligada"; }

static void money(char *buf, int len, int v)
{
    if (v >= 1000000) snprintf(buf, len, "%d %03d %03d Cr", v / 1000000, (v / 1000) % 1000, v % 1000);
    else if (v >= 1000) snprintf(buf, len, "%d %03d Cr", v / 1000, v % 1000);
    else snprintf(buf, len, "%d Cr", v);
}

static void toast(const char *s) { snprintf(G.toast, sizeof G.toast, "%s", s); G.toast_t = 2.6f; }
static void store(void)
{
    if (!save_write(&G.save)) { if (!G.save_failed) toast("Erro ao Salvar(cartao SD ?)"); G.save_failed = 1; }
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
        if (!G.track_ok || G.track.id != G.setup.track || G.setup.mode == RM_HIGHWAY) {
        if (G.track_ok && G.track.id != G.setup.track) {
            G.save.weather = (uint8_t)((G.save.weather + 1) % 6);
            G.setup.weather = G.save.weather;
        }
        track_load(&G.track, G.setup.track);
        G.track_ok = 1;
    }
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
    e->model = model; e->paint = paint; e->name = "Voce";
    if (up) memcpy(e->up, up, UP_COUNT);
}

static void setup_arcade(void)
{
    RaceSetup *s = &G.setup;
    memset(s, 0, sizeof *s);
    s->mode = G.mode;
    s->track = G.sel_track;
    s->difficulty = G.save.difficulty;
    
    /* Copia o clima atual salvo (que já foi rotacionado no ST_TRACKSEL ou ajustado no ST_SETUP) */
    s->weather = (uint8_t)(G.save.weather % 6);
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
    if (owned_pp(car) > c->pp_max) { beep_no(); toast("Carro muito potente : remova pecas"); return; }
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
    if (!G.fb_mark) G.fb_mark = (unsigned char *)calloc(MAX_ENT, 1);
    if (!G.fb || !G.fb_mark) { G.fb_n = 0; return; }
    memset(G.fb_mark, 0, MAX_ENT);
    G.fb_n = music_browse(G.fb_dir, G.fb, MAX_ENT);
    G.fb_off = strlen(G.fb_dir) > strlen(p_sd_root()) ? 1 : 0;     /* ligne « dossier précédent » hors de la racine */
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
}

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

static const char *trophy_name(int t) { return t == 1 ? "Ouro *" : t == 2 ? "Prata *" : "Bronze *"; }

static void build_menu(void)
{
    char a[64], b[40];
    Save *s = &G.save;
    G.n = 0; G.back = 1; G.hint = NULL; G.title = ""; G.preview = 0;
    switch (G.st) {
        case ST_MAIN:
        G.title = tr(STR_MAIN_MENU);
        add(tr(STR_QUICK_RACE), NULL);
        add(tr(STR_HIGHWAY), tr(STR_NEW));
        add(tr(STR_CAREER), NULL);
        add(tr(STR_TIME_TRIAL), NULL);
        add(tr(STR_OPTIONS), NULL);
        //add(tr(STR_CONTROLS), NULL);
        add(tr(STR_QUIT), NULL);
        G.hint = tr(STR_CONFIRM);
        break;
    case ST_TRACKSEL:
        G.title = G.mode == RM_TIME ? "Contra o tempo : pista" : G.mode == RM_HIGHWAY ? "Autoestrada infinita : rota" : "Corrida rapida : pista";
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
        G.title = "Escolher um carro";
        G.preview = 1;
        G.hint = "<> cor/pintura";
        for (int i = 0; i < NCARS; i++) {
            snprintf(b, sizeof b, "PP %d", car_base_pp(i));
            add(car_models[i].name, b);
        }
        break;
    case ST_SETUP:
        G.title = G.mode == RM_TIME ? "Contra o tempo" : G.mode == RM_HIGHWAY ? "Autoestrada infinita" : "Ajustes da corrida";
        {
            int ids[MAX_ITEMS], ni = setup_items(ids);
            for (int k = 0; k < ni; k++) {
                switch (ids[k]) {
                case SI_GHOST: adj("Carro fantasma", yesno(s->ghost)); break;
                case SI_LAPS: snprintf(b, sizeof b, "%d", s->laps); adj("Numero de voltas", b); break;
                case SI_OPP: snprintf(b, sizeof b, "%d", s->opponents); adj("Adversarios", b); break;
                case SI_DIFF: adj("Dificuldade", diff_name(s->difficulty & 3)); break;
                case SI_WEATHER: adj("Clima", weather_name(s->weather)); break;
                case SI_RADIO: adj("Radio", radio_label(s->radio)); break;
                case SI_IMPORT: snprintf(b, sizeof b, "%d arquivo%s", music_import_pending(), music_import_pending() > 1 ? "s" : ""); add("Converter meus MP3", b); break;
                case SI_AIDS: add("Ajudas de direcao", ">"); break;
                default: add("LARGADA !", NULL); break;
                }
            }
        }
        break;
    case ST_AIDS:
        G.title = "Ajudas de direcao";
        adj("ABS (antibloqueio)", yesno(s->aids.abs));
        adj("Controle de tracao (TCS)", yesno(s->aids.tcs));
        adj("Estabilidade (ESP)", yesno(s->aids.esp));
        adj("Linha ideal", yesno(s->aids.line));
        adj("Ajuda de freio", yesno(s->aids.brake_aid));
        adj("Ajuda de direcao", yesno(s->aids.steer_aid));
        adj("Cambio", s->aids.auto_gear ? "Auto" : "Manual");
        add("Predefinicao iniciante", "tudo");
        add("Predefinicao experiente", "nada");
        break;
        case ST_OPTIONS:
        G.title = tr(STR_OPTIONS);
        add(tr(STR_LANGUAGE), tr(STR_LANG_NAME));
        add(tr(STR_DRIVING_AIDS), ">");
        add(tr(STR_CAMERA), cam_name(s->camera & 3));
        add(tr(STR_DIFFICULTY), diff_name(s->difficulty & 3));
        add(tr(STR_SOUND), p_audio_ok() ? yesno(s->sound) : tr(STR_UNAVAILABLE));
        add(tr(STR_MENU_MUSIC), yesno(s->music));
        snprintf(b, sizeof b, "%d", s->volume); add(tr(STR_MUSIC_VOL), b);
        adj("Desempenho", (s->perf_mode & 1) ? "30 FPS (Nativo)" : "60 FPS (720x408)");
        snprintf(b, sizeof b, "%d/%d", trophy_count(s->trophies), NTROPHIES);
        add("Trofeus", b);
        if (music_import_pending() > 0) { snprintf(b, sizeof b, "%d ...", music_import_pending()); add(tr(STR_IMPORT_MP3), b); }
        else { snprintf(b, sizeof b, music_mp3_count() == 1 ? tr(STR_MP3_READY_ONE) : tr(STR_MP3_READY_MANY), music_mp3_count()); add(tr(STR_IMPORT_MP3), b); }
        add(tr(STR_DELETE_MP3), G.confirm == 10 ? "!" : "");
        add(tr(STR_ERASE_SAVE), G.confirm == 11 ? "!" : "");
        break;
    case ST_FILES:
        G.title = tr(STR_CHOOSE_MP3);
        if (G.fb_off) add(tr(STR_PREV_FOLDER), "");
        for (int i = 0; i < G.fb_n; i++) {
            const MusEntry *e = &G.fb[i];
            char lab[56], val[24] = "";
            snprintf(lab, sizeof lab, "%s%s", e->dir ? "> " : "", e->name);
            while (strlen(lab) > 3 && d2_text_width(FM, lab) > (e->dir ? 285.0f : 170.0f)) {
                size_t n = strlen(lab) - 1;
                while (n > 0 && ((unsigned char)lab[n] & 0xC0) == 0x80) n--;
                lab[n] = 0;
            }
            if (strlen(lab) < strlen(e->name) + (e->dir ? 3u : 0u)) strncat(lab, "..", sizeof lab - strlen(lab) - 1);
            Item *it = add(lab, "");
            if (!e->dir) {
                if (G.fb_mark[i]) { snprintf(val, sizeof val, "selecionado"); it->vcol = GREEN; }
                else if (e->done) { snprintf(val, sizeof val, "ja feito"); it->vcol = GREY; }
                else if (e->size_kb >= 1024) snprintf(val, sizeof val, "%.1f MB", e->size_kb / 1024.0f);
                else snprintf(val, sizeof val, "%u KB", e->size_kb);
                snprintf(it->value, sizeof it->value, "%s", val);
            }
        }
        if (G.n == 0) add("(nenhuma pasta ou arquivo MP3 aqui)", "");
        break;
    case ST_HELP:
        G.title = "Controles";
        add("Voltar", NULL);
        break;
    case ST_CAREER:
        G.title = "Modo Carreira";
        add("Campeonatos", s->champ >= 0 ? "em curso" : ">");
        add("Carteira de motorista", licence_name(licence_level(s)));
        add("Concessionaria", ">");
        add("Minha garagem", car_models[s->car].name);
        add("Oficina (preparacao)", ">");
        add("Ajudas de direcao", ">");
        add("Menu principal", NULL);
        break;
    case ST_DEALER:
        G.title = "Concessionaria";
        G.preview = 1;
        G.hint = "<> cor/pintura";
        for (int i = 0; i < NCARS; i++) {
            if (s->owned[i]) snprintf(b, sizeof b, "Adquirido");
            else money(b, sizeof b, car_models[i].price);
            Item *it = add(car_models[i].name, b);
            it->vcol = s->owned[i] ? GREEN : (s->credits >= car_models[i].price ? GOLD : GREY);
        }
        break;
    case ST_GARAGE:
        G.title = "Minha garagem";
        adj("Carro", car_models[s->car].name);
        adj(look_is_livery(G.sel_paint) ? "Adesivo" : "Cor", look_name(G.sel_paint));
        add("Repintar", "500 Cr");
        add("Ir para a oficina", ">");
        add("Voltar", NULL);
        break;
    case ST_TUNING:
        G.title = "Oficina";
        for (int i = 0; i < UP_COUNT; i++) {
            int lv = s->up[s->car][i];
            snprintf(a, sizeof a, "%s  %d/%d", up_names[i], lv, up_max[i]);
            if (lv >= up_max[i]) snprintf(b, sizeof b, "MAX");
            else money(b, sizeof b, up_price(s->car, i, lv + 1));
            Item *it = add(a, b);
            if (lv >= up_max[i]) it->vcol = GREEN;
            else if (s->credits < up_price(s->car, i, lv + 1)) it->vcol = GREY;
        }
        add("Desmontar todas as pecas", "reemb. 50 %");
        break;
    case ST_CHAMPS:
        G.title = "Campeonatos";
        G.preview = 1;
        for (int i = 0; i < NCHAMPS; i++) {
            Item *it;
            if (s->champ == i) it = add(champs[i].name, "Em curso");
            else if (licence_level(s) < champs[i].licence) { it = add(champs[i].name, licence_name(champs[i].licence)); it->vcol = GREY; it->dim = 1; }
            else it = add(champs[i].name, s->trophy[i] ? trophy_name(s->trophy[i]) : "Aberto");
        }
        break;
    case ST_CHAMP: {
        const ChampDef *c = &champs[s->champ < 0 ? 0 : s->champ];
        G.title = c->name;
        snprintf(a, sizeof a, "Corrida %d/%d", s->champ_race + 1, c->n);
        add(a, track_defs[c->tracks[s->champ_race % c->n]].name);
        adj("Clima", weather_name(s->weather & 1));
        add("Ajudas de direcao", ">");
        add("Abandonar", G.confirm == 3 ? "Certeza ?" : "");
        add("Voltar", NULL);
    } break;
    case ST_CHAMPEND:
        G.title = "Campeonato concluido";
        G.back = 0;
        add("Continuar", NULL);
        break;
    case ST_LICENCES:
        G.title = "Carteira de motorista";
        G.preview = 1;
        for (int i = 0; i < NLICENCES; i++) {
            Item *it;
            if (s->licences & (1 << i)) { it = add(licences[i].name, "Aprovado"); it->vcol = GREEN; }
            else { money(b, sizeof b, licences[i].reward); it = add(licences[i].name, b); }
            if (licence_level(s) < i / 2) { it->dim = 1; it->vcol = GREY; }
        }
        break;
    case ST_PAUSE:
        G.title = tr(STR_PAUSE);
        add(tr(STR_RESUME), NULL);
        add(tr(STR_RESTART), NULL);
        add("Ajudas de direcao", ">");
        adj("Camera", cam_name(G.race.cam & 3));
        if (G.setup.mode == RM_TIME) adj("Carro fantasma", yesno(s->ghost));
        add(G.setup.mode == RM_LICENCE ? "Sair da prova" : G.setup.mode == RM_HIGHWAY ? "Encerrar : ver pontos" : tr(STR_EXIT_RACE), NULL);
        break;
      case ST_RESULTS:
        G.title = "Resultados";
        G.back = 0;
        add("Continuar", NULL);
        if (G.setup.mode != RM_CHAMP) add("Recomecar", NULL);
        break;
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
    //d2_grad(0, 0, 320, 240, RGB(24, 31, 54), RGB(7, 9, 16));
    //for (int i = 0; i < 7; i++) d2_quad4(200 + i * 22, 240, 208 + i * 22, 240, 300 + i * 22, 0, 292 + i * 22, 0, RGBA(255, 255, 255, 7));
    //d2_rect(0, 0, 320, 25, RGBA(0, 0, 0, 150));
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
       if (G.back) { d2_rect(4, 215, 84, 22, RGB(45, 55, 92)); d2_textc(46, 219, FS, WHITE, tr(STR_BTN_BACK_VITA)); }
    if (G.st == ST_FILES) {
        int nm = files_marked();
        d2_rect(92, 215, 140, 22, nm || music_import_pending() ? RGB(30, 130, 60) : RGB(45, 55, 92));
        char bt[40];
        if (nm) snprintf(bt, sizeof bt, tr(STR_BTN_IMPORT_N), nm); else snprintf(bt, sizeof bt, "%s", tr(STR_BTN_IMPORT_VITA));
        d2_textc(162, 219, FS, WHITE, bt);
    }
    if (G.preview) {
        if (G.hint) {
            d2_rect(96, 215, 66, 22, RGB(45, 55, 92)); d2_textc(129, 219, FS, WHITE, tr(STR_BTN_LIVERY));
            d2_rect(166, 215, 64, 22, RGB(135, 25, 35)); d2_textc(198, 219, FS, WHITE, tr(STR_BTN_OK_VITA));
        } else { d2_rect(112, 215, 100, 22, RGB(135, 25, 35)); d2_textc(162, 219, FS, WHITE, tr(STR_BTN_OK_VITA)); }
    } else if (G.hint) d2_textc(165, 219, FS, GREY, G.hint);
        d2_rect(236, 215, 38, 22, RGB(45, 55, 92)); d2_textc(255, 219, FS, WHITE, "▲");
        d2_rect(278, 215, 38, 22, RGB(45, 55, 92)); d2_textc(297, 219, FS, WHITE, "▼");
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
        else G.quit = 1;
        break;

          case ST_TRACKSEL:
        if (ev == EV_BACK) { beep_back(); go_main(); }
        else if (ev == EV_OK) {
            int ids[NTRACKS], nt = track_ids(ids);
            int id = ids[cur < nt ? cur : 0];
            beep_ok();
            s->weather = (uint8_t)((s->weather + 1) % 6);
            toast(weather_name(s->weather));
            G.sel_track = id;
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
            else if (what == SI_WEATHER) s->weather = (uint8_t)cycle(s->weather, d, 6);
            else if (what == SI_RADIO) s->radio = (uint8_t)music_radio_next(s->radio, d);
        }
    } break;
    case ST_AIDS:
        if (ev == EV_BACK) { beep_back(); store(); go(G.aids_back); break; }
        beep_move();
        if (cur < 7) toggle_aid(cur);
        else if (ev == EV_OK && cur == 7) { Aids a = { 1, 1, 1, 1, 1, 1, 1 }; s->aids = a; toast("Todas as ajudas ativadas"); }
        else if (ev == EV_OK && cur == 8) { Aids a = { 0, 0, 0, 0, 0, 0, 0 }; s->aids = a; toast("Todas as ajudas desativadas"); }
        break;
    case ST_OPTIONS:
        if (ev == EV_BACK) { beep_back(); store(); go_main(); break; }
        if (cur == 0) { lang_set((cur_lang + (ev == EV_LEFT ? LANG_COUNT - 1 : 1)) % LANG_COUNT); beep_move(); }
        else if (cur == 1 && ev == EV_OK) { beep_ok(); G.aids_back = ST_OPTIONS; go(ST_AIDS); }
        else if (cur == 2) { s->camera = (uint8_t)cycle(s->camera, d, 4); beep_move(); }
        else if (cur == 3) { s->difficulty = (uint8_t)cycle(s->difficulty, d, 4); beep_move(); }
        else if (cur == 4) { s->sound = !s->sound; beep_move(); }
        else if (cur == 5) { s->music = !s->music; beep_move(); }
        else if (cur == 6) { s->volume = (uint8_t)cycle(s->volume, d, 11); beep_move(); }
        else if (cur == 7) { s->perf_mode = (uint8_t)!(s->perf_mode & 1); p_set_perf_mode(s->perf_mode); store(); beep_move(); }
                else if (cur == 8 && ev == EV_OK) { beep_ok(); go(ST_TROPHIES); }
        else if (cur == 9 && ev == EV_OK) {
            beep_ok();
            if (!G.fb_dir[0]) snprintf(G.fb_dir, sizeof G.fb_dir, "%s", p_sd_root());
            files_enter(G.fb_dir);
            go(ST_FILES);
        }
        else if (cur == 10 && ev == EV_OK) {
            if (music_mp3_count() == 0) { beep_no(); toast("Nenhuma musica importada"); }
            else if (G.confirm != 10) { G.confirm = 10; beep_no(); toast("Suas musicas importadas serao apagadas (nao os originais)"); }
            else { while (music_mp3_count() > 0 && music_mp3_delete(0)) {} G.confirm = -1; toast("Musicas importadas apagadas"); }
        }
        else if (cur == 11 && ev == EV_OK) {
            if (G.confirm != 11) { G.confirm = 11; beep_no(); toast("Carreira e recordes serao apagados"); }
            else {
                save_default(s);
                for (int i = 0; i < NTRACKS; i++) { char path[256]; ghost_path(path, sizeof path, i); remove(path); }
                store(); p_set_perf_mode(s->perf_mode); G.confirm = -1; toast("Progresso apagado");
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
                if (strlen(G.fb_dir) + strlen(e->name) + 2 >= sizeof sub) { beep_no(); toast("Caminho muito longo"); break; }
                snprintf(sub, sizeof sub, "%s%s/", G.fb_dir, e->name);
                beep_ok(); files_enter(sub);
            } else if (e->done && !G.fb_mark[i]) { beep_no(); toast("Ja importado"); }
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
            if (s->owned[cur]) { s->car = (uint8_t)cur; store(); beep_ok(); toast("Carro selecionado na sua garagem"); }
            else if (s->credits < car_models[cur].price) { beep_no(); toast("Creditos insuficientes : venca corridas !"); }
            else if (G.confirm != cur) { G.confirm = cur; beep_ok(); toast("Pressione X novamente para comprar"); }
            else {
                s->credits -= car_models[cur].price; s->owned[cur] = 1; s->paint[cur] = (uint8_t)G.sel_paint; s->car = (uint8_t)cur;
                G.confirm = -1; store(); p_audio_beep(1500, 0.3f, 0.4f); toast("Parabens pela sua compra !");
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
            if (G.sel_paint == s->paint[s->car]) { beep_no(); toast("Escolha outra cor primeiro"); }
            else if (s->credits < 500) { beep_no(); toast("Creditos insuficientes"); }
            else { s->credits -= 500; s->paint[s->car] = (uint8_t)G.sel_paint; store(); beep_ok(); toast("Carro repintado"); }
        } else if (cur == 3 && ev == EV_OK) { beep_ok(); go(ST_TUNING); }
        break;
    case ST_TUNING:
        if (ev == EV_BACK) { beep_back(); go(ST_CAREER); break; }
        if (ev != EV_OK) break;
        if (cur < UP_COUNT) {
            int lv = s->up[s->car][cur];
            if (lv >= up_max[cur]) { beep_no(); toast("Nivel maximo atingido"); break; }
            int price = up_price(s->car, cur, lv + 1);
            if (s->credits < price) { beep_no(); toast("Creditos insuficientes"); }
            else if (G.confirm != cur) { G.confirm = cur; beep_ok(); toast("Pressione X novamente para instalar"); }
            else { s->credits -= price; s->up[s->car][cur]++; G.confirm = -1; store(); p_audio_beep(1500, 0.2f, 0.4f); toast("Peca instalada"); }
        } else {
            if (G.confirm != cur) { G.confirm = cur; beep_ok(); toast("Pressione X novamente para desmontar"); break; }
            int back = 0;
            for (int i = 0; i < UP_COUNT; i++) {
                for (int l = 1; l <= s->up[s->car][i]; l++) back += up_price(s->car, i, l) / 2;
                s->up[s->car][i] = 0;
            }
            s->credits += back; G.confirm = -1; store(); beep_ok(); toast("Carro restaurado ao original");
        }
        break;
    case ST_CHAMPS:
        if (ev == EV_BACK) { beep_back(); go(ST_CAREER); }
        else if (ev == EV_OK) {
            if (s->champ == cur) { beep_ok(); G.cursor[ST_CHAMP] = 0; go(ST_CHAMP); break; }
            char m[80];
            if (licence_level(s) < champs[cur].licence) { beep_no(); snprintf(m, sizeof m, "Necessario primeiro : %s", licence_name(champs[cur].licence)); toast(m); }
            else if (owned_pp(s->car) > champs[cur].pp_max) { beep_no(); snprintf(m, sizeof m, "Carro muito potente (PP %d)", owned_pp(s->car)); toast(m); }
            else if (s->champ >= 0 && G.confirm != cur) { G.confirm = cur; beep_no(); toast("X : abandonar o campeonato atual"); }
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
            if (licence_level(s) < cur / 2) { beep_no(); toast("Conclua primeiro a licenca anterior"); }
            else { beep_ok(); start_licence(cur); }
        }
        break;
    case ST_PAUSE: {
        int quit_i = G.setup.mode == RM_TIME ? 5 : 4;
        if (ev == EV_BACK || (ev == EV_OK && cur == 0)) { beep_ok(); go(ST_RACE); }
        else if (cur == 1 && ev == EV_OK) { beep_ok(); request_load(LOAD_RACE, ST_RACE); }
        else if (cur == 2 && ev == EV_OK) { beep_ok(); G.aids_back = ST_PAUSE; go(ST_AIDS); }
        else if (cur == 3) { G.race.cam = cycle(G.race.cam, d, 4); s->camera = (uint8_t)G.race.cam; race_camera(&G.race, 1); beep_move(); }
        else if (cur == 4 && quit_i == 5) { s->ghost = !s->ghost; G.race.show_ghost = s->ghost; beep_move(); }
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

/* ------------------------------------------------------------ course */
static void race_audio(void)
{
    const Race *r = &G.race;
    const Car *p = &r->phys;
    if (!G.save.sound) { p_audio_engine(0, 0, 0); p_audio_skid(0); return; }
    float vol = 0.30f + 0.35f * p->throttle_vis;
    if (!r->started) vol = 0.45f;
    if (r->over) vol *= 0.45f;
    p_audio_engine(p->rpm, vol, r->car[0].spec.electric);
    float sk = clampf((p->slip - 0.11f) * 3.5f, 0, 0.8f);
    if (p->offroad && fabsf(p->vf) > 6) sk = 0.35f;
    if (p->kerb && fabsf(p->vf) > 10) sk = sk > 0.25f ? sk : 0.25f;
    if (p->wall_hit > 3) sk = 0.9f;
    p_audio_skid(sk);
}

/* musique : thème dans les menus, radio sur l'autoroute, rien pendant les courses de circuit */
static void music_sync(void)
{
    int want = MUS_NONE;
    const int racing = G.st == ST_RACE || G.st == ST_PAUSE || (G.st == ST_AIDS && G.aids_back == ST_PAUSE);
    if (G.load_kind) return;
    if (G.save.sound && p_stream_ok()) {
    if (racing) want = G.save.radio > 0 ? G.save.radio : MUS_NONE;
        else if (G.st == ST_IMPORT) want = MUS_NONE;
        else want = G.save.music ? MUS_MENU : MUS_NONE;
    }
    music_set_volume(G.save.volume / 10.0f * (racing ? 1.0f : 0.8f));
    if (want == MUS_NONE) { if (music_current() != MUS_NONE) music_stop(); }
    else if (music_current() != want) music_play(want);
}

static void radio_fill(void)
{
    hud_radio.station = G.save.radio;
    hud_radio.name = G.save.radio > 0 ? music_title(G.save.radio) : "Radio desligada";
    hud_radio.title = G.save.radio > 0 ? music_now_playing() : "";
}

static void run_race(const Input *in, float dt, int controls)
{
    Race *r = &G.race;
    Controls c;
    memset(&c, 0, sizeof c);
    if (controls) {
        const Aids *a = &G.save.aids;
        int manual = !a->auto_gear && r->car[0].spec.gears > 1;
        float x = in->stick_x;
        if (fabsf(x) < 0.12f) x = 0;
        else x = (x > 0 ? 1 : -1) * powf((fabsf(x) - 0.12f) / 0.88f, 1.35f);
        if (in->held & K_LEFT) x = -1;
        if (in->held & K_RIGHT) x = 1;
        c.steer = clampf(x, -1, 1);
        /* R = accélérer, L = freiner (comme les pédales). En boîte auto, A et B font la même chose ;
           en boîte manuelle, A monte un rapport et B en descend un. */
        c.throttle = ((in->held & K_R) || (!manual && (in->held & K_A))) ? 1.0f : 0;
        c.brake = ((in->held & K_L) || (!manual && (in->held & K_B))) ? 1.0f : 0;
        c.handbrake = (in->held & K_Y) != 0;
        if (manual) {
            if (in->down & K_A) G.shift_up = 1;
            if (in->down & K_B) G.shift_down = 1;
        }
        r->rear_view = (in->held & K_DOWN) && !r->tv;
    } else r->rear_view = 0;
    G.acc += dt;
    if (G.acc > 0.068f) G.acc = 0.068f;
    while (G.acc >= 1.0f / 60 - 0.0015f) {
        c.shift_up = G.shift_up; c.shift_down = G.shift_down;
        race_step(r, &c, &G.save.aids, 1.0f / 60);
        trophies_sync(&G.save, r->trophy_mask);
        G.shift_up = G.shift_down = 0;
        G.acc -= 1.0f / 60;
    }
    if (G.acc < 0) G.acc = 0;
}

static void update_race(const Input *in, float dt)
{
    Race *r = &G.race;
    int touch = in->touch_down ? hud_touch(in->tx, in->ty) : 0;
    if ((in->down & K_START) || touch == 9) { beep_ok(); G.cursor[ST_PAUSE] = 0; go(ST_PAUSE); p_audio_engine(0, 0, 0); p_audio_skid(0); return; }
    if (touch >= 1 && touch <= 6) { toggle_aid(touch - 1); beep_move(); }
    {
    int dir = ((in->down & K_CRIGHT) || touch == 11) ? 1 : ((in->down & K_CLEFT) || touch == 10) ? -1 : 0;
    if (dir) { G.save.radio = (uint8_t)music_radio_next(G.save.radio, dir); toast(radio_label(G.save.radio)); beep_move(); }
    if (touch == 12 && G.save.radio > 0) { music_skip(); beep_move(); }
    radio_fill();
}
    if (((in->down & K_X) || touch == 7) && !r->tv) { r->cam = (r->cam + 1) % 4; G.save.camera = (uint8_t)r->cam; beep_move(); }
    if (((in->down & K_SELECT) || touch == 8) && r->started && !r->over && r->set.mode != RM_LICENCE) { race_reset_player(r); beep_move(); }
    run_race(in, dt, !r->over);
    race_audio();
    if (r->new_record) {
        r->new_record = 0;
        G.save.record_ms[r->set.track] = r->ghost_best->ms;
        G.save.record_car[r->set.track] = (uint8_t)r->ghost_best->model;
        store();
        p_audio_beep(1760, 0.4f, 0.45f);
    }
    if (r->over) {
        float wait = r->set.mode == RM_LICENCE ? 2.2f : 4.0f;
        if (r->finish_clock > wait || (r->finish_clock > 1.0f && (in->down & K_A))) {
            compute_results();
            G.cursor[ST_RESULTS] = (r->set.mode == RM_LICENCE && r->lic_result == 2) ? 1 : 0;
            go(ST_RESULTS);
        }
    }
}

void game_suspend(void)
{
    music_stop();
    if (G.st == ST_RACE && !G.race.over) { G.cursor[ST_PAUSE] = 0; go(ST_PAUSE); }
    p_audio_engine(0, 0, 0);
    p_audio_skid(0);
}

/* conversion des MP3 : un petit morceau de travail par image, B pour arrêter */
static void update_import(const Input *in)
{
    if ((in->down & K_B) || (in->touch_down && in->ty >= 213 && in->tx < 88)) { beep_back(); toast("Conversao parada (o restante depois)"); go(G.import_back); return; }
    int more = music_import_step(&G.import_done, &G.import_total, G.import_name, sizeof G.import_name);
    if (!more) {
        char m[64];
        snprintf(m, sizeof m, "Concluido : %d musica%s pronta%s", music_mp3_count(), music_mp3_count() > 1 ? "s" : "", music_mp3_count() > 1 ? "s" : "");
        if (music_import_failed() > 0) snprintf(m, sizeof m, "%d pronta%s, %d ilegivel%s", music_mp3_count(), music_mp3_count() > 1 ? "s" : "", music_import_failed(), music_import_failed() > 1 ? "s" : "");
        toast(m); p_audio_beep(1500, 0.25f, 0.4f);
        go(G.import_back);
        if (G.import_back == ST_FILES) { int c = G.cursor[ST_FILES], sc = G.scroll[ST_FILES]; files_refresh(); G.cursor[ST_FILES] = c < G.n ? c : 0; G.scroll[ST_FILES] = sc; }
    }
}

void game_update(const Input *in, float dt)
{
    if (dt > 0.1f) dt = 0.1f;
    G.t += dt;
    if (G.toast_t > 0) G.toast_t -= dt;
    music_sync();
    music_update();
    if (G.st == ST_IMPORT && !G.load_kind) { p_audio_engine(0, 0, 0); update_import(in); return; }
    if (G.load_kind) {
        if (--G.load_frames <= 0) perform_load();
        return;
    }
    if (G.st == ST_TITLE) {
        if (demo_loaded()) run_race(in, dt, 0);
        if ((in->down & (K_A | K_START)) || in->touch_down) { beep_ok(); G.cursor[ST_MAIN] = 0; go_main(); }
        return;
    }
    if (G.st == ST_RACE) { update_race(in, dt); return; }
    if (G.st == ST_MAIN && demo_loaded()) run_race(in, dt, 0);
    if (G.st == ST_RESULTS && G.setup.mode == RM_HIGHWAY) { p_audio_engine(0, 0, 0); p_audio_skid(0); }
    else if (G.st == ST_RESULTS) { run_race(in, dt, 0); if (G.setup.mode != RM_LICENCE) race_audio(); else p_audio_engine(0, 0, 0); p_audio_skid(0); }
    else p_audio_engine(0, 0, 0);
    if (G.st == ST_PAUSE && (in->down & K_START)) { beep_ok(); go(ST_RACE); return; }
    if (G.st == ST_FILES) {
        int touch_btn = in->touch_down && in->ty >= 213 && in->tx >= 92 && in->tx < 232;
        if (in->down & K_X) {                       /* tout cocher / tout décocher dans ce dossier */
            int any = 0;
            for (int i = 0; i < G.fb_n; i++) if (!G.fb[i].dir && !G.fb[i].done) any += 1 - G.fb_mark[i];
            for (int i = 0; i < G.fb_n; i++) if (!G.fb[i].dir && !G.fb[i].done) G.fb_mark[i] = any > 0;
            beep_ok();
        }
                if (((in->down & (K_Y | K_START)) || touch_btn)) {
        if (files_start_import()) {
            /* importacao iniciada */
        } else {
            beep_no();
            toast("...");
        }
    }
    }
    if (G.st == ST_TROPHIES) {
        if (in->down & K_LEFT)       { tr_sel = (tr_sel + 15) & 15; beep_move(); }
        else if (in->down & K_RIGHT) { tr_sel = (tr_sel + 1) & 15;  beep_move(); }
        else if (in->down & K_UP)    { tr_sel = (tr_sel + 12) & 15; beep_move(); }
        else if (in->down & K_DOWN)  { tr_sel = (tr_sel + 4) & 15;  beep_move(); }
        else if ((in->down & (K_B | K_A)) || (in->touch_down && in->ty >= 205 && (in->tx < 96 || in->tx >= 224))) {
            beep_back();
            go(ST_OPTIONS);
        }
        return;
    }
    if (G.st == ST_RESULTS && in->touch_down && in->ty >= 205) {
        if (in->tx < 120) { G.cursor[ST_RESULTS] = 0; handle_menu(EV_OK); return; }
        if (in->tx >= 200 && G.setup.mode != RM_CHAMP) { G.cursor[ST_RESULTS] = 1; handle_menu(EV_OK); return; }
    }
    int ev = menu_input(in, dt);
    handle_menu(ev);
}
static float wrapped(float x, float y, float w, int font, uint32_t col, const char *s)

{
    char line[200] = "";
    while (*s) {
        const char *e = s;
        while (*e && *e != ' ') e++;
        char test[200];
        snprintf(test, sizeof test, "%s%s%.*s", line, line[0] ? " " : "", (int)(e - s), s);
        if (line[0] && d2_text_width(font, test) > w) {
            d2_text(x, y, font, col, line);
            y += fonts[font].line + 1;
            snprintf(line, sizeof line, "%.*s", (int)(e - s), s);
        } else memcpy(line, test, sizeof line);
        s = *e ? e + 1 : e;
    }
    if (line[0]) { d2_text(x, y, font, col, line); y += fonts[font].line + 1; }
    return y;
}

static void backdrop(const char *title)
{
    d2_grad(0, 0, 400, 240, RGB(34, 44, 76), RGB(8, 10, 18));
    for (int i = 0; i < 9; i++) d2_quad4(180 + i * 30, 240, 192 + i * 30, 240, 290 + i * 30, 0, 278 + i * 30, 0, RGBA(255, 255, 255, 8));
    d2_rect(0, 0, 400, 36, RGBA(0, 0, 0, 130));
    d2_quad4(0, 0, 22, 0, 12, 36, 0, 36, ACCENT);
    d2_text(30, 1, FB, WHITE, title);
    d2_rect(0, 36, 400, 2, ACCENT);
}

static int logo_img = -1;          /* logo Midnight Drive (romfs:/logo.bin, 512x256) */

/* logo centré sur l'écran du haut : y = haut de l'image, k = taille (1 = 340 px de large) */
static void logo(float y, float k)
{
    float cx = 200;
    if (logo_img >= 0) {
        float w = 340 * k;
        d2_img(logo_img, cx - w / 2, y, w, w / 2, 0xFFFFFFFF);
        return;
    }
    d2_quad4(cx - 150 * k + 24, y - 2, cx + 150 * k + 24, y - 2, cx + 150 * k - 24, y + 66 * k, cx - 150 * k - 24, y + 66 * k, RGBA(10, 12, 24, 195));
    d2_text_big(cx, y, FB, 1.1f * k, WHITE, "MIDNIGHT DRIVE");
    d2_quad4(cx - 100 * k, y + 44 * k, cx + 110 * k, y + 44 * k, cx + 100 * k, y + 60 * k, cx - 110 * k, y + 60 * k, ACCENT);
}

static void stat_bar(float x, float y, const char *name, float v, float nv, const char *txt)
{
    d2_text(x, y, FS, GREY, name);
    d2_rect(x + 80, y + 4, 130, 6, RGB(40, 46, 68));
    if (nv > v) d2_rect(x + 80, y + 4, 130 * clampf(nv, 0.03f, 1), 6, GREEN);
    d2_rect(x + 80, y + 4, 130 * clampf(v, 0.03f, 1), 6, CYAN);
    d2_textr(x + 280, y, FS, WHITE, txt);
}

static void car_sheet(int model, const uint8_t *up, const uint8_t *next)
{
    CarSpec s, n;
    car_spec(model, up, &s);
    car_spec(model, next ? next : up, &n);
    const CarModel *m = &car_models[model];
    char a[40];
    d2_rect(6, 6, 188, 50, PANEL); d2_rect(6, 6, 3, 50, ACCENT);
    d2_text(14, 6, FM, WHITE, m->name);
    d2_text(14, 24, FS, GREY, m->kind);
    d2_text(14, 39, FS, CYAN, drive_name(m->drive));
    d2_rect(318, 6, 76, 34, PANEL);
    d2_text(326, 15, FS, GREY, "PP");
    snprintf(a, sizeof a, "%d", car_pp(&n));
    d2_textr(388, 7, FB, car_pp(&n) > car_pp(&s) ? GREEN : GOLD, a);
    d2_rect(52, 164, 296, 72, PANEL);
    float y = 167;
    snprintf(a, sizeof a, "%d cv", (int)(n.power / 735.5f + 0.5f));
    stat_bar(60, y, "Potencia", (s.power / 735.5f) / 900.0f, (n.power / 735.5f) / 900.0f, a);
    snprintf(a, sizeof a, "%d kg", (int)(n.mass + 0.5f));
    stat_bar(60, y + 13.5f, "Leveza", (1900 - s.mass) / 1100.0f, (1900 - n.mass) / 1100.0f, a);
    snprintf(a, sizeof a, "%d km/h", (int)(n.vmax * 3.6f));
    stat_bar(60, y + 27, "Velocidade max", (s.vmax * 3.6f - 130) / 240.0f, (n.vmax * 3.6f - 130) / 240.0f, a);
    float gs = s.grip * (1 + s.downforce * 1600), gn = n.grip * (1 + n.downforce * 1600);
    snprintf(a, sizeof a, "%.2f g", gn);
    stat_bar(60, y + 40.5f, "Aderencia", (gs - 0.8f) / 1.0f, (gn - 0.8f) / 1.0f, a);
    snprintf(a, sizeof a, "%.2f g", n.brake * n.grip);
    stat_bar(60, y + 54, "Frenagem", (s.brake * s.grip - 0.75f) / 1.35f, (n.brake * n.grip - 0.75f) / 1.35f, a);

}

static void ensure_show(int model, int paint)
{
    if (!G.show.body || G.show_model != model || G.show_paint != paint) {
        car_gfx_build(&G.show, model, paint);
        G.show_model = model; G.show_paint = paint;
    }
}

/* voiture affichée sur le plateau tournant : détermine quoi montrer */
static int shown_car(int *model, int *paint)
{
    Save *s = &G.save;
    int cur = G.cursor[G.st];
    State st = G.st == ST_AIDS ? ST_COUNT : G.st;
    switch (st) {
    case ST_CARSEL: *model = cur % NCARS; *paint = G.sel_paint; return 1;
    case ST_SETUP: *model = s->quick_car; *paint = s->quick_paint; return 1;
    case ST_CAREER: *model = s->car; *paint = s->paint[s->car]; return 1;
    case ST_DEALER: *model = cur % NCARS; *paint = G.sel_paint; return 1;
    case ST_GARAGE: *model = s->car; *paint = G.sel_paint; return 1;
    case ST_TUNING: *model = s->car; *paint = s->paint[s->car]; return 1;
    default: return 0;
    }
}

static void showroom(float eye, float yoff)
{
    p_mode2d();
    p_depth(false, false);
    d2_begin();
    d2_grad(0, 0, 400, 128, RGB(18, 22, 40), RGB(68, 82, 122));
    d2_grad(0, 128, 400, 112, RGB(52, 60, 86), RGB(6, 8, 14));
    for (int i = 0; i < 5; i++) d2_quad4(40 + i * 80, 0, 70 + i * 80, 0, 100 + i * 80, 128, 10 + i * 80, 128, RGBA(150, 180, 255, 14));
    d2_flush();
    p_mode3d(34, 0.5f, 100.0f, eye * 0.8f);
    p_fog(500, 600, 0);
    Mat34 view = m_lookat(v3(0, 2.7f, 8.8f), v3(0, yoff, 0));
    p_depth(true, true);
    p_draw_mesh(G.disc, 0, G.ndisc, &view, 0xFFFFFFFF);
    draw_car(&G.show, &view, v3(0, 0.02f, 0), G.t * 0.65f + 0.7f, 0, 0, 0.35f, 0, 0xFFFFFFFF, 0);
}

static void top_help(void)
{
    backdrop("Controles");
    static const char *k[][2] = {
        { "Analogico / Setas", "Virar" }, { "R (ou X no auto)", "Acelerar" }, { "L (ou Bolinha no auto)", "Frear e dar re" },
        { "Triangulo", "Freio de mao" }, { "X / Bolinha (manual)", "Subir / descer marcha" },
        { "Seta baixo", "Olhar para tras" }, { "Quadrado", "Mudar camera" }, { "SELECT", "Reposicionar carro" },
        { "START", "Pausa" }, { "Tela de toque", "Ajudas, radio (estrada)" }, { "Seta cima", "Proxima radio (estrada)" } };
    for (int i = 0; i < 11; i++) {
        float y = 44 + i * 17.5f;
        if (i & 1) d2_rect(8, y - 1, 384, 17, RGBA(255, 255, 255, 14));
        d2_text(16, y, FM, GOLD, k[i][0]);
        d2_text(196, y, FM, WHITE, k[i][1]);
    }
}

static void top_aids(void)
{
    static const char *txt[9][2] = {
        { "ABS", "Impede que as rodas travem ao frear : voce pode virar enquanto freia forte." },
        { "Controle de tracao", "Evita que as rodas patinem na aceleracao. Muito util com carros potentes." },
        { "Controle de estabilidade", "Segura o carro quando ele comeca a rodar na pista." },
        { "Linha ideal", "Marcacoes na pista. Verde : acelere. Amarelo : atencao. Vermelho : freie !" },
        { "Ajuda de freio", "O carro freia sozinho antes das curvas. Ideal para comecar." },
        { "Ajuda de direcao", "O carro ajuda a manter o tracado ideal. Voce continua no controle." },
        { "Cambio", "Auto : marchas trocam sozinhas. Manual : X para subir, Bolinha para descer." },
        { "Iniciante", "Ativa todas as ajudas, com cambio automatico." },
        { "Experiente", "Desliga todas as ajudas e usa cambio manual. Boa sorte !" } };
    backdrop("Ajudas de direcao");
    int c = G.cursor[ST_AIDS] % 9;
    d2_rect(20, 62, 360, 120, PANEL); d2_rect(20, 62, 4, 120, ACCENT);
    d2_text(36, 66, FB, GOLD, txt[c][0]);
    wrapped(36, 108, 330, FM, WHITE, txt[c][1]);
    d2_textc(200, 214, FS, GREY, "Durante a corrida, toque nos botoes na parte inferior.");
}

static void top_track(void)
{
    int ids[NTRACKS], nt = track_ids(ids);
    int id = ids[G.cursor[ST_TRACKSEL] % nt];
    const TrackDef *d = &track_defs[id];
    backdrop(d->name);
    d2_rect(184, 46, 208, 186, RGBA(0, 0, 0, 100));
    hud_outline(id, 196, 56, 184, 166, WHITE);
    d2_text(14, 52, FS, GREY, "CENARIO");
    wrapped(14, 66, 164, FM, WHITE, d->place);
    d2_text(14, 108, FS, GREY, "DIFICULDADE");
    d2_text(14, 122, FM, GOLD, d->level);
    char a[32], b[64];
    if (d->kind == TK_HIGHWAY) {
        int hi = HW_INDEX(id) % NHIGHWAYS;
        d2_text(14, 148, FS, GREY, "MELHOR PONTUACAO");
        if (G.save.record_ms[id]) {
            snprintf(a, sizeof a, "%u", (unsigned)G.save.record_ms[id]);
            d2_text(14, 162, FB, CYAN, a);
            snprintf(b, sizeof b, "%.1f km - %d finas", G.save.hw_dist[hi] / 1000.0f, (int)G.save.hw_near[hi]);
            d2_text(14, 196, FS, WHITE, b);
        } else d2_text(14, 162, FM, GREY, "Sem pontuacao ainda");
        return;
    }
    d2_text(14, 148, FS, GREY, "RECORDE");
    if (G.save.record_ms[id]) {
        format_time(a, sizeof a, G.save.record_ms[id] / 1000.0f);
        d2_text(14, 162, FB, CYAN, a);
        snprintf(b, sizeof b, "%s", car_models[G.save.record_car[id] % NCARS].name);
        d2_text(14, 196, FS, WHITE, b);
    } else d2_text(14, 162, FM, GREY, "Nenhum (contra o tempo)");
}

static void top_champs(void)
{
    int id = G.cursor[ST_CHAMPS] % NCHAMPS;
    const ChampDef *c = &champs[id];
    char a[96], m[32];
    backdrop(c->name);
    d2_text(14, 44, FM, WHITE, c->desc);
    if (c->pp_max > 1000) snprintf(a, sizeof a, "Potencia livre   -   Requisito : %s", c->licence ? licence_name(c->licence) : "nenhuma carteira");
    else snprintf(a, sizeof a, "Carro : %d PP maximo   -   Requisito : %s", c->pp_max, c->licence ? licence_name(c->licence) : "nenhuma carteira");
    d2_text(14, 64, FS, GOLD, a);
    for (int i = 0; i < c->n; i++) {
        snprintf(a, sizeof a, "%d. %s (%d voltas)", i + 1, track_defs[c->tracks[i]].name, c->laps[i]);
        d2_text(14, 86 + i * 16, FM, WHITE, a);
    }
    d2_rect(250, 86, 140, 96, PANEL);
    d2_text(258, 90, FS, GREY, "Premio por corrida");
    for (int i = 0; i < 3; i++) { money(m, sizeof m, c->prize[i]); snprintf(a, sizeof a, "%do : %s", i + 1, m); d2_text(258, 108 + i * 15, FS, WHITE, a); }
    d2_text(258, 156, FS, GREY, "Bonus do titulo");
    money(m, sizeof m, c->bonus); d2_text(258, 168, FS, GOLD, m);
    snprintf(a, sizeof a, "Seu carro : %s (PP %d)", car_models[G.save.car].name, owned_pp(G.save.car));
    d2_rect(8, 206, 384, 24, PANEL);
    d2_textc(200, 210, FM, owned_pp(G.save.car) <= c->pp_max ? GREEN : ACCENT, a);
}

static void standings(const int *pts, const Entrant *opp, float y0)
{
    int order[MAX_CARS];
    for (int i = 0; i < MAX_CARS; i++) order[i] = i;
    for (int i = 1; i < MAX_CARS; i++) {
        int k = order[i], j = i - 1;
        while (j >= 0 && pts[order[j]] < pts[k]) { order[j + 1] = order[j]; j--; }
        order[j + 1] = k;
    }
    for (int i = 0; i < MAX_CARS; i++) {
        int c = order[i];
        float y = y0 + i * 21;
        d2_rect(30, y, 340, 19, c == 0 ? RGBA(205, 38, 45, 220) : RGBA(0, 0, 0, 120));
        d2_textf(38, y + 1, FM, GOLD, "%d.", i + 1);
        d2_text(64, y + 1, FM, WHITE, c ? opp[c - 1].name : "VOCE");
        d2_text(180, y + 3, FS, GREY, car_models[c ? opp[c - 1].model : G.save.champ_car].name);
        d2_textf(318, y + 1, FM, WHITE, "%d pts", pts[c]);
    }
}

static void top_champ(void)
{
    int id = G.save.champ < 0 ? 0 : G.save.champ;
    Entrant opp[MAX_CARS - 1];
    champ_opponents(opp, id);
    int pts[MAX_CARS];
    for (int i = 0; i < MAX_CARS; i++) pts[i] = G.save.champ_pts[i];
    backdrop("Classificacao");
    standings(pts, opp, 48);
    d2_textf(30, 184, FM, CYAN, "Proxima corrida : %s", track_defs[champs[id].tracks[G.save.champ_race % champs[id].n]].name);
    d2_textf(30, 204, FS, GREY, "Carro inscrito : %s  (PP %d)   -   Dificuldade : %s", car_models[G.save.champ_car].name, owned_pp(G.save.champ_car), diff_name(G.save.difficulty & 3));}

static void top_champend(void)
{
    const ChampDef *c = &champs[G.champ_final_id];
    backdrop(c->name);
    standings(G.final_pts, G.final_opp, 44);
    char a[96], m[32];
    if (G.champ_final == 1) snprintf(a, sizeof a, "CAMPEAO !");
    else snprintf(a, sizeof a, "%do na classificacao final", G.champ_final);
    d2_text_big(200, 170, FB, 1.0f, G.champ_final == 1 ? GOLD : WHITE, a);
    if (G.champ_bonus) { money(m, sizeof m, G.champ_bonus); snprintf(a, sizeof a, "Bonus : %s", m); d2_textc(200, 208, FM, GREEN, a); }
}

static void top_licence(void)
{
    int id = G.cursor[ST_LICENCES] % NLICENCES;
    const LicenceDef *l = &licences[id];
    backdrop(l->name);
    d2_rect(16, 56, 368, 140, PANEL); d2_rect(16, 56, 4, 140, ACCENT);
    float y = wrapped(32, 66, 340, FM, WHITE, l->goal);
    d2_textf(32, y + 10, FM, CYAN, "Pista : %s", track_defs[l->track].name);
    d2_textf(32, y + 30, FM, CYAN, "Carro emprestado : %s", car_models[l->car].name);
    if (G.save.licences & (1 << id)) d2_text(32, y + 56, FM, GREEN, "Prova aprovada");
    else { char m[32]; money(m, sizeof m, l->reward); d2_textf(32, y + 56, FM, GOLD, "Recompensa : %s", m); }
    d2_textc(200, 210, FS, GREY, "As duas provas de um nivel liberam a carteira.");
}

static void top_results(void)
{
    const Race *r = &G.race;
    char a[64], t[24], m[32];
    if (r->set.mode == RM_LICENCE) {
        d2_rect(50, 46, 300, 130, PANEL);
        d2_text_big(200, 56, FB, 1.2f, r->lic_result == 1 ? GREEN : ACCENT, r->lic_result == 1 ? "APROVADO !" : "FALHOU");
        if (r->lic_result == 1) { format_time(t, sizeof t, r->lic_time); snprintf(a, sizeof a, "Tempo : %s", t); }
        else snprintf(a, sizeof a, "%s", r->lic_reason ? r->lic_reason : "");
        d2_textc(200, 104, FM, WHITE, a);
        snprintf(a, sizeof a, "Tempo limite : %.1f s", r->lic_limit);
        d2_textc(200, 126, FM, GREY, a);
        if (G.result_prize) { money(m, sizeof m, G.result_prize); snprintf(a, sizeof a, "+ %s", m); d2_textc(200, 150, FM, GOLD, a); }
        return;
    }
    if (r->set.mode == RM_HIGHWAY) {
        d2_rect(24, 22, 352, 198, PANEL);
        d2_rect(24, 22, 352, 34, RGBA(205, 38, 45, 230));
        d2_text_big(200, 22, FB, 1.0f, WHITE, G.hw_newrec ? "NOVO RECORDE !" : "Fim do trajeto");
        snprintf(a, sizeof a, "%d", r->hw_score);
        d2_text_big(200, 62, FB, 1.5f, GOLD, a);
        d2_textc(200, 100, FS, GREY, "pontos");
        d2_textf(40, 124, FM, WHITE, "Distancia : %.2f km", r->hw_dist / 1000.0f);
        d2_textf(40, 144, FM, WHITE, "Finas : %d  (combo max x%d)", r->hw_near, r->hw_combo_max);
        d2_textf(40, 164, FM, WHITE, "Velocidade max : %d km/h", (int)(r->hw_top * 3.6f + 0.5f));
        d2_textf(40, 184, FM, WHITE, "Batidas : %d   -   Duracao : %d min %02d s", r->hw_crashes, (int)(r->hw_time / 60), (int)r->hw_time % 60);
        int hi = HW_INDEX(r->set.track) % NHIGHWAYS;
        d2_textf(40, 202, FS, CYAN, "Recorde : %u pts", (unsigned)G.save.record_ms[r->set.track]);
        (void)hi;
        return;
    }
       d2_textc(200, 2, FB, GOLD, "RESULTADOS");
    d2_rect(24, 28, 352, 184, PANEL);
    d2_rect(24, 28, 352, 32, RGBA(205, 38, 45, 230));
    if (r->ncars > 1) snprintf(a, sizeof a, G.result_pos == 0 ? "VITORIA !" : "%do lugar", G.result_pos + 1);
    else snprintf(a, sizeof a, "Corrida concluida");
    d2_text_big(200, 28, FB, 1.0f, WHITE, a);
    for (int i = 0; i < G.nrows; i++) {
        const Row *o = &G.rows[i];
        float y = 64 + i * 19;
        if (o->car == 0) d2_rect(28, y, 344, 18, RGBA(255, 205, 60, 70));
        d2_textf(36, y + 1, FM, GOLD, "%d.", i + 1);
        d2_text(60, y + 1, FM, WHITE, o->name);
        d2_text(160, y + 3, FS, GREY, car_models[o->model].name);
        format_time(t, sizeof t, o->time);
        snprintf(a, sizeof a, "%s%s", o->est ? "~" : "", t);
        d2_textr(366, y + 1, FM, WHITE, a);
    }
    format_time(t, sizeof t, r->best_lap);
    d2_textf(36, 184, FS, CYAN, "Melhor volta : %s", t);
    if (G.result_prize) { money(m, sizeof m, G.result_prize); snprintf(a, sizeof a, "Premio : %s", m); d2_textr(366, 184, FM, GOLD, a); }

    d2_rect(12, 216, 120, 20, G.cursor[ST_RESULTS] == 0 ? RGB(205, 38, 45) : RGB(45, 55, 92));
    d2_textc(72, 219, FS, WHITE, "Continuar (X)");
       if (G.setup.mode != RM_CHAMP) {
        d2_rect(268, 216, 120, 20, G.cursor[ST_RESULTS] == 1 ? RGB(205, 38, 45) : RGB(45, 55, 92));
        d2_textc(328, 219, FS, WHITE, "Recomecar");
    }
}

static void render_top(float eye)
{
    int model, paint;
    int in_race = G.st == ST_RACE || G.st == ST_PAUSE || G.st == ST_RESULTS || (G.st == ST_AIDS && G.aids_back == ST_PAUSE);
    if ((G.st == ST_TITLE || G.st == ST_MAIN) && demo_loaded()) {
        race_render3d(&G.race, &G.save.aids, eye);
        p_mode2d(); p_depth(false, false); d2_begin();
        if (G.st == ST_TITLE) {
            logo(34, 1.0f);
    d2_text(6, 226, FS, WHITE, "PORT PSV BY VSM GAMMER-YT");
        //if (((int)(G.t * 2)) & 1) { d2_rect(96, 192, 208, 24, PANEL); d2_textc(200, 195, FM, WHITE, "Appuyez sur A pour jouer"); }
        } else {
            logo(4, 0.56f);
            d2_rect(6, 218, 150, 17, PANEL);
            d2_textf(12, 219, FS, WHITE, "● %s", G.track.def->name);
        }
        d2_flush();
        return;
    }
       if (in_race) {
        race_render3d(&G.race, &G.save.aids, eye);
        p_mode2d(); p_depth(false, false); d2_begin();
        if (G.st == ST_RESULTS) top_results();
        else if (G.st == ST_AIDS) { d2_rect(0, 0, 400, 240, RGBA(0, 0, 0, 140)); top_aids(); }
        else {
            hud_race_top(&G.race, &G.save, G.setup.mode == RM_TIME ? G.medals : NULL);
            if (G.st == ST_PAUSE) { d2_rect(0, 0, 400, 240, RGBA(0, 0, 10, 130)); d2_text_big(200, 98, FB, 1.5f, WHITE, "PAUSA"); }
        }
        if (tr_popup_t > 0.0f && tr_popup_id >= 0) {
            tr_popup_t -= 1.0f / 60.0f;
            d2_rect(104, 42, 192, 34, PANEL);
            draw_trophy_badge(108, 45, 28.0f, tr_popup_id, 1);
            d2_text(140, 46, FS, GOLD, "TROFEU LIBERADO");
            d2_text(140, 58, FS, WHITE, trophy_defs[tr_popup_id].name);
        }
        d2_flush();
        return;
    }

    if (shown_car(&model, &paint) && G.show.body) {
        showroom(eye, -0.12f);
        p_mode2d(); p_depth(false, false); d2_begin();
        Save *s = &G.save;
        if (G.st == ST_TUNING) {
            uint8_t next[UP_COUNT];
            memcpy(next, s->up[model], UP_COUNT);
            int c = G.cursor[ST_TUNING];
            if (c < UP_COUNT && next[c] < up_max[c]) next[c]++;
            car_sheet(model, s->up[model], next);
        } else if (G.st == ST_CARSEL || G.st == ST_SETUP) car_sheet(model, NULL, NULL);
        else car_sheet(model, s->owned[model] ? s->up[model] : NULL, NULL);
        if (G.st == ST_CAREER) {
            char m[32];
            money(m, sizeof m, s->credits);
            d2_rect(292, 46, 102, 52, PANEL);
            d2_textr(388, 48, FM, GOLD, m);
            d2_textr(388, 66, FS, CYAN, licence_name(licence_level(s)));
            int tr = 0;
            for (int i = 0; i < NCHAMPS; i++) tr += s->trophy[i] == 1;
            d2_textf(298, 80, FS, WHITE, "Titulos : %d/%d", tr, NCHAMPS);
        }
        if (G.st == ST_CARSEL || G.st == ST_DEALER) { d2_rect(284, 44, 110, 16, PANEL); d2_textc(339, 45, FS, WHITE, look_name(paint)); }
        d2_flush();
        return;
    }
    p_mode2d(); p_depth(false, false); d2_begin();
    switch (G.st) {
    case ST_TRACKSEL: top_track(); break;
    case ST_AIDS: top_aids(); break;
    case ST_HELP: top_help(); break;
    case ST_CHAMPS: top_champs(); break;
    case ST_CHAMP: top_champ(); break;
    case ST_CHAMPEND: top_champend(); break;
    case ST_LICENCES: top_licence(); break;
        case ST_OPTIONS:
        backdrop(tr(STR_OPTIONS));
        logo(66, 0.52f);
        d2_textc(200, 160, FM, WHITE, tr(STR_OPT_DESC));
        if (!p_audio_ok()) wrapped(24, 188, 352, FS, GOLD, tr(STR_UNAVAILABLE));
        break;
        case ST_FILES: {
        backdrop(tr(STR_CHOOSE_MP3));
        d2_rect(16, 56, 368, 168, PANEL); d2_rect(16, 56, 4, 168, ACCENT);
        d2_text(30, 58, FS, GREY, "Pasta :");
        { char dd[44]; const char *d = G.fb_dir; size_t n = strlen(d); if (n > 44) { d += n - 41; snprintf(dd, sizeof dd, "...%s", d); } else snprintf(dd, sizeof dd, "%s", d); d2_text(30, 74, FS, WHITE, dd); }
        float y = wrapped(30, 100, 340, FS, WHITE, tr(STR_MP3_HELP_1));
        y = wrapped(30, y + 4, 340, FS, WHITE, tr(STR_MP3_HELP_2));
        y = wrapped(30, y + 4, 340, FS, WHITE, tr(STR_MP3_HELP_3));
        y = wrapped(30, y + 4, 340, FS, WHITE, tr(STR_BACK));
        char c[64]; snprintf(c, sizeof c, music_mp3_count() == 1 ? tr(STR_MP3_READY_ONE) : tr(STR_MP3_READY_MANY), music_mp3_count());
        d2_text(30, 196, FM, GREEN, c);
        break;
    }
    case ST_IMPORT:
        backdrop(tr(STR_MP3_PREP_TITLE));
        d2_rect(16, 56, 368, 150, PANEL); d2_rect(16, 56, 4, 150, ACCENT);
        float y = wrapped(32, 66, 340, FM, WHITE, tr(STR_MP3_PREP_DESC1));
        wrapped(32, y + 4, 340, FM, WHITE, tr(STR_MP3_PREP_DESC2));
        d2_text(32, 128, FS, GREY, tr(STR_MP3_CURRENT));
        d2_text(32, 142, FM, GOLD, G.import_name);
        d2_textc(200, 176, FS, GREY, tr(STR_MP3_STOP_HINT));
        break;

    default:
        backdrop("Midnight Drive");
        break;
    }
     
             if (G.st == ST_TROPHIES) {
        char b[64];
        d2_rect(0, 0, 400, 240, RGB(14, 16, 26));
        snprintf(b, sizeof b, "TROFEUS  %d/%d", trophy_count(G.save.trophies), NTROPHIES);
        d2_textc(200, 8, FM, GOLD, b);
        for (int i = 0; i < NTROPHIES; i++) {
            int col = i & 3, row = i >> 2;
            float cx = 22.0f + col * 92.0f, cy = 30.0f + row * 38.0f;
            int unl = (G.save.trophies & (1u << i)) != 0;
            if (i == tr_sel) d2_rect(cx - 4, cy - 3, 86, 35, RGBA(255, 215, 70, 90));
            draw_trophy_badge(cx, cy, 29.0f, i, unl);
            d2_text(cx + 34.0f, cy + 8.0f, FS, unl ? WHITE : GREY, trophy_defs[i].badge);
        }
        int sel = tr_sel & 15;
        d2_rect(12, 184, 376, 30, PANEL);
        d2_text(20, 187, FS, GOLD, trophy_defs[sel].name);
        d2_text(20, 200, FS, WHITE, trophy_defs[sel].desc);
        d2_rect(12, 218, 92, 18, RGB(45, 55, 92));
        d2_textc(58, 220, FS, WHITE, tr(STR_BTN_BACK_VITA));
        d2_rect(296, 218, 92, 18, RGB(45, 55, 92));
        d2_textc(342, 220, FS, WHITE, tr(STR_BTN_BACK_VITA));
    }


    if (tr_popup_t > 0.0f && tr_popup_id >= 0) {
        tr_popup_t -= 1.0f / 60.0f;
        d2_rect(210, 8, 182, 38, PANEL);
        draw_trophy_badge(216, 13, 28.0f, tr_popup_id, 1);
        d2_text(250, 11, FS, GOLD, "TROFEU LIBERADO");
        d2_text(250, 24, FS, WHITE, trophy_defs[tr_popup_id].name);
    }
    d2_flush();
}

static void render_bottom(void)
{
    p_mode2d();
    p_depth(false, false);
    d2_begin();
        if (G.st == ST_TITLE) {
        d2_rect(70, 170, 180, 34, RGBA(190, 30, 40, 210));
        d2_textc(160, 178, FM, WHITE, tr(STR_PRESS_START));
    } else if (G.st == ST_RACE) {

        hud_race_bottom(&G.race, &G.save);
        } else if (G.st == ST_IMPORT) {
        d2_grad(0, 0, 320, 240, RGB(24, 31, 54), RGB(7, 9, 16));
        d2_text_big(160, 30, FB, 0.9f, WHITE, "Convertendo...");
        float k = G.import_total > 0 ? clampf(((float)G.import_done + music_import_fraction()) / G.import_total, 0, 1) : 0;
        d2_rect(30, 100, 260, 20, RGB(40, 46, 68));
        d2_rect(30, 100, 260 * k, 20, GREEN);
        { char c[24]; snprintf(c, sizeof c, "%d / %d", G.import_done, G.import_total); d2_textc(160, 126, FM, WHITE, c); }
        d2_textc(160, 170, FS, GREY, "Nao feche o jogo.");
        d2_rect(4, 215, 84, 22, RGB(45, 55, 92)); d2_textc(46, 219, FS, WHITE, "Parar (O)");
       } else if (G.st == ST_TROPHIES || G.st == ST_RESULTS) {
        /* desenhado em tela unica por render_top */
    } else {
        build_menu();
        menu_draw();
    }
    
    if (G.toast_t > 0) {
        float y = G.st == ST_RACE ? 150 : 213;
        d2_rect(8, y, 304, 24, RGBA(0, 0, 0, 235));
        d2_rect(8, y, 304, 2, GOLD);
        d2_textc(160, y + 5, FS, WHITE, G.toast);
    }
    d2_flush();
}

static void render_loading(void)
{
    p_mode2d(); p_depth(false, false); d2_begin();
    d2_grad(0, 0, 400, 240, RGB(24, 31, 54), RGB(7, 9, 16));
    d2_text_big(200, 88, FB, 1.0f, WHITE, "Carregando...");
    if (G.load_kind == LOAD_RACE) d2_textc(200, 132, FM, GOLD, track_defs[G.setup.track].name);
    d2_flush();
}

void game_render(float slider)
{
    float iod = slider > 0.03f ? slider * 0.22f : 0;
    int model, paint;
    if (!G.load_kind && shown_car(&model, &paint)) ensure_show(model, paint);
    p_begin_frame();
    for (int eye = 0; eye < (iod > 0 ? 2 : 1); eye++) {
        p_target(eye ? SCR_TOP_RIGHT : SCR_TOP_LEFT, RGB(0, 0, 0));
        if (G.load_kind) render_loading();
        else render_top(iod > 0 ? (eye ? iod : -iod) : 0);
    }
    p_target(SCR_BOTTOM, RGB(0, 0, 0));
    if (G.load_kind) { p_mode2d(); p_depth(false, false); d2_begin(); d2_grad(0, 0, 320, 240, RGB(24, 31, 54), RGB(7, 9, 16)); d2_textc(160, 110, FM, GREY, "Preparando pista..."); d2_flush(); }
    else render_bottom();
    p_end_frame();
}

int game_wants_quit(void) { return G.quit; }

void game_init(void)
{
    memset(&G, 0, sizeof G);
    tex_init();
    save_load(&G.save);
    p_set_perf_mode(G.save.perf_mode);

    {   /* logo : image brute 512x256 RGBA livrée avec le jeu */
        char path[300];
        snprintf(path, sizeof path, "%slogo.bin", p_data_dir());
        FILE *f = fopen(path, "rb");
        if (f) {
            uint8_t *buf = (uint8_t *)malloc(512 * 256 * 4);
            if (buf && fread(buf, 1, 512 * 256 * 4, f) == (size_t)(512 * 256 * 4)) logo_img = p_img_create(buf, 512, 256);
            free(buf);
            fclose(f);
        }
    }
    Builder b;
    b_init(&b);
    int n = 28;
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI_F / n, c = (i + 1) * 2 * PI_F / n, R = 3.25f;
        V3 p = v3(cosf(a) * R, -0.01f, sinf(a) * R), q = v3(cosf(c) * R, -0.01f, sinf(c) * R);
        b_tri(&b, v3(0, -0.01f, 0), p, q, (i & 1) ? RGB(96, 102, 125) : RGB(88, 94, 116));
        b_quad(&b, p, q, vadd(q, v3(0, -0.09f, 0)), vadd(p, v3(0, -0.09f, 0)), RGB(235, 40, 45));
        b_quad(&b, vadd(p, v3(0, -0.09f, 0)), vadd(q, v3(0, -0.09f, 0)), vadd(q, v3(0, -0.28f, 0)), vadd(p, v3(0, -0.28f, 0)), col_scale(RGB(55, 60, 80), 0.8f + 0.2f * sinf(a)));
    }
    G.disc = b_mesh(&b);
    G.ndisc = b.count;
    b_free(&b);
    G.st = ST_TITLE;
    G.confirm = -1;
    music_init();
    request_load(LOAD_DEMO, ST_TITLE);
}

void game_exit(void)
{
    /* fermeture rapide : seule la sauvegarde compte, la console récupère la mémoire en fermant le jeu */
    music_stop();
    save_write(&G.save);
}
int game_get_state(void) {
    return G.st;
}

