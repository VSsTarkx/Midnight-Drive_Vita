/* Atlas de textures procédurales du mode 3D (phares, vitres, jantes...), style jeux PS1 / PS2. */
#pragma once
#include "platform.h"

typedef struct { float u0, v0, u1, v1; } TexRect;

enum {
    TX_WHITE,        /* uni blanc : les sommets sans texture tombent ici (u = v = 0) */
    TX_GLASS,        /* pare-brise / lunette arrière */
    TX_GLASS_SIDE,   /* vitre latérale avec montant */
    TX_HEAD,         /* phare avant */
    TX_TAIL,         /* feu arrière */
    TX_GRILLE,       /* calandre */
    TX_PLATE,        /* plaque d'immatriculation */
    TX_WHEEL,        /* roue vue de côté : pneu, jante, rayons */
    TX_DOOR,         /* découpe de portière + poignée (fond transparent) */
    TX_ROUNDEL,      /* disque de course avec numéro */
    TX_SIGN,         /* panneau vert d'autoroute avec flèche */
    TX_COUNT
};

void tex_init(void);                 /* fabrique l'atlas et l'envoie à la console */
TexRect tex_rect(int id);            /* zone de l'atlas (avec une marge d'un demi-texel) */

#define NSPONSORS 10
TexRect tex_digit(int d);            /* chiffre 0..9, blanc sur transparent (se teinte par la couleur des sommets) */
TexRect tex_sponsor(int k);          /* autocollant de faux sponsor (rapport 4:1), couleurs d'origine */
const char *tex_sponsor_name(int k);
