/* Musique du jeu : thème du menu (synthétisé), 3 radios (Banjo, Rock, Techno : musiques fournies avec le jeu) et « Mes MP3 ». */
#pragma once
#include "platform.h"

/* pistes : 0 = thème du menu (hors radio) ; 1..MUS_RADIO = stations de la radio de l'autoroute */
enum { MUS_NONE = -1, MUS_MENU = 0, MUS_RADIO_FIRST = 1 };
#define MUS_RADIO 6   /* 1 Radio Banjo, 2 Radio Rock, 3 Radio Techno, 4 HCT, 5 RETROMIX 16 BIT, 6 Meus MP3 */

void music_init(void);                  /* au démarrage : crée le dossier musique si besoin, repère les morceaux importés */
void music_update(void);                /* à chaque image : remplit le flux (borné dans le temps) */
void music_play(int track);             /* MUS_MENU ou station 1..4 ; la même piste déjà en cours ne redémarre pas */
void music_stop(void);
int music_current(void);                /* piste en cours, MUS_NONE si arrêt */
void music_set_volume(float v);         /* 0..1 */
const char *music_title(int track);     /* nom d'affichage de la station */
const char *music_now_playing(void);    /* titre du morceau en cours */
int music_radio_next(int cur, int dir); /* station suivante (dir = +1 / -1), saute « Mes MP3 » s'il est vide */
void music_skip(void);                  /* morceau suivant dans la station en cours */
int music_mp3_count(void);              /* nombre de morceaux importés dans « Mes MP3 » */
const char *music_mp3_name(int i);      /* titre du morceau importé n° i */
int music_mp3_delete(int i);            /* supprime un morceau importé (1 = fait) */

/* ---- choisir ses fichiers sur la carte SD ---- */
typedef struct {
    char name[256];                     /* nom exact du fichier ou du dossier */
    unsigned char dir, done;            /* dossier ? ; fichier déjà importé ? */
    unsigned size_kb;
} MusEntry;
/* liste un dossier : dossiers d'abord, puis les fichiers .mp3 / .wav, par ordre alphabétique. dir se termine par « / ». */
int music_browse(const char *dir, MusEntry *out, int max);
/* met un fichier en attente d'importation ; renvoie 1 si ajouté, 0 s'il est déjà importé / déjà en attente / introuvable */
int music_import_add(const char *dir, const char *name);

/* Importation : les fichiers en attente (choisis ou déposés dans le dossier musique de la carte SD) sont convertis une fois en
   fichiers .gtm (ADPCM 22050 Hz stéréo, 4 fois plus petits que du PCM). Le travail est découpé en petites tranches. */
int music_import_pending(void);         /* nombre de fichiers à convertir */
/* fait ~10 ms de travail. Renvoie 1 tant qu'il reste du travail, 0 quand tout est fini. name = fichier en cours. */
int music_import_step(int *done, int *total, char *name, int namesz);
float music_import_fraction(void);      /* avancement du fichier en cours, 0..1 */
void music_import_cancel(void);         /* abandonne ce qui reste (les fichiers déjà convertis sont gardés) */
int music_import_failed(void);          /* nombre de fichiers illisibles lors de cette importation */
const char *music_music_dir(void);      /* dossier des morceaux importés (pour la notice) */
