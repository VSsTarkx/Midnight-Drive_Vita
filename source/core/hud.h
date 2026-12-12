#pragma once
#include "save.h"

void format_time(char *buf, int len, float s);
/* carte d'un circuit chargé, avec les voitures si race != NULL */
void hud_map(const Track *t, const Race *race, float x, float y, float w, float h);
/* carte d'un circuit non chargé */
void hud_outline(int track, float x, float y, float w, float h, uint32_t col);
void hud_race_top(const Race *r, const Save *s, const float *medals);
void hud_race_bottom(const Race *r, const Save *s);
/* 0 rien, 1..6 aides, 7 caméra, 8 replacer, 9 pause, 10 radio précédente, 11 radio suivante, 12 morceau suivant */
int hud_touch(int tx, int ty);

/* radio affichée pendant l'autoroute (remplie par game.c à chaque image) : station 0 = radio coupée */
typedef struct { int station; const char *name, *title; } HudRadio;
extern HudRadio hud_radio;
