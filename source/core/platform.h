/* Interface entre le jeu (portable) et la console (ou le banc de test PC). */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "math3d.h"

typedef struct { float x, y, z, u, v; uint8_t r, g, b, a; } Vertex;
typedef struct Mesh Mesh;

enum { SCR_TOP_LEFT, SCR_TOP_RIGHT, SCR_BOTTOM };

/* boutons */
enum {
    K_A = 1 << 0, K_B = 1 << 1, K_X = 1 << 2, K_Y = 1 << 3,
    K_L = 1 << 4, K_R = 1 << 5, K_START = 1 << 6, K_SELECT = 1 << 7,
    K_UP = 1 << 8, K_DOWN = 1 << 9, K_LEFT = 1 << 10, K_RIGHT = 1 << 11,
    K_CUP = 1 << 12, K_CDOWN = 1 << 13, K_CLEFT = 1 << 14, K_CRIGHT = 1 << 15
};

typedef struct {
    uint32_t held, down;
    float stick_x, stick_y;       /* -1..1 */
    bool touch_held, touch_down;
    int tx, ty;
    float slider;                 /* curseur 3D, 0..1 */
} Input;

void p_begin_frame(void);
void p_end_frame(void);
void p_target(int screen, uint32_t clear);
void p_mode3d(float fovy, float znear, float zfar, float eye);   /* eye : décalage stéréo */
void p_fog(float start, float end, uint32_t color);
void p_mode2d(void);
void p_depth(bool test, bool write);
Mesh *p_mesh_create(const Vertex *v, int count);
void p_mesh_free(Mesh *m);
void p_draw_mesh(const Mesh *m, int first, int count, const Mat34 *modelview, uint32_t tint);
void p_draw_stream(const Vertex *v, int count, const Mat34 *modelview, uint32_t tint);
/* Atlas de textures du mode 3D (RGBA, w et h = puissances de 2, <= 256). Envoyé une seule fois au démarrage.
   Convention : (u,v) = (0,0) est le coin haut-gauche de l'image, v croît vers le bas.
   Les sommets sans texture (u=v=0) doivent tomber sur un texel BLANC : le coin 8x8 en haut à gauche de l'atlas est blanc. */
void p_tex_set(const uint8_t *rgba, int w, int h);

/* Images couleur 2D (logo) : rgba w×h (puissances de 2, <= 512). Renvoie un numéro, ou -1 si impossible.
   p_img_draw : rectangle plein, en mode 2D ; tint = RGBA (alpha = opacité, 0xFFFFFFFF = tel quel). */
int p_img_create(const uint8_t *rgba, int w, int h);
void p_img_draw(int img, float x, float y, float w, float h, uint32_t tint);

/* son */
bool p_audio_ok(void);
void p_audio_engine(float pitch, float volume, int electric);
void p_audio_skid(float volume);
void p_audio_beep(float freq, float seconds, float volume);
/* Flux musical stéréo, 22050 Hz, 16 bits. Le jeu demande l'espace libre puis écrit des trames G,D,G,D... */
bool p_stream_ok(void);
int p_stream_space(void);                              /* trames qu'on peut écrire maintenant */
void p_stream_write(const int16_t *lr, int frames);
void p_stream_rate(int hz);                            /* fréquence du flux (8000..48000), 22050 par défaut ; à régler après un p_stream_flush */
void p_stream_volume(float v);                         /* 0..1 */
void p_stream_flush(void);                             /* coupe et vide (changement de morceau) */

/* dossier de sauvegarde (terminé par /) */
const char *p_save_dir(void);
/* nombre variable d'une fois à l'autre (graine du réseau d'autoroutes) */
uint32_t p_random_seed(void);
/* fichiers livrés avec le jeu (romfs:/ sur la console), terminé par / */
const char *p_data_dir(void);
/* racine de la carte SD (sdmc:/), terminée par / : point de départ pour choisir ses MP3 */
const char *p_sd_root(void);
void p_mirror_begin(int x, int y, int w, int h);
void p_mirror_end(void);

