/* Météo : la pluie n'agit QUE sur l'image (aucun effet sur la conduite ni sur l'IA). */
#pragma once
#include "draw.h"

typedef struct Weather {
    int rain;            /* 0 = soleil, 1 = pluie */
    float t, wiper, flash, fx[8];   /* état d'animation (le sous-agent MÉTÉO peut ajouter des champs) */
    unsigned seed;       /* générateur PROPRE à la météo : n'utilise jamais le hasard de la simulation */
    float drops[48][4];  /* gouttes sur le pare-brise : x, y, taille, vie */
} Weather;

void weather_init(Weather *w, int rain, unsigned seed);
/* dt en secondes ; speed en m/s ; steer -1..1 ; view = numéro de la caméra choisie dans race.c */
void weather_update(Weather *w, float dt, float speed, float steer, int view);
/* assombrit et grise une couleur (ciel, brouillard, horizon) quand il pleut ; renvoie c si soleil */
uint32_t weather_dim(const Weather *w, uint32_t c);
float weather_fog_mul(const Weather *w);   /* facteur sur les distances de brouillard (<= 1 sous la pluie) */
float weather_light(const Weather *w);     /* facteur de luminosité (0.7..1) à mettre dans la teinte des maillages */
/* dessin 2D sur l'écran du haut (400x240), après le rendu 3D : traînées, gouttes, essuie-glace, éclair doux.
   eye : -1 œil gauche, +1 œil droit, 0 sans relief (sert au décalage des traînées proches) */
void weather_draw(const Weather *w, float eye);
