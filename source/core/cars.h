#pragma once
#include "draw.h"

/* Conduite « arcade » (comme NFS ou Forza) : la voiture adhère bien plus que dans la réalité.
   PACE_GRIP : adhérence que les aides et les pilotes automatiques exploitent ; elle reste
   inférieure à ARCADE_GRIP, ce qui laisse de la marge au joueur dans les virages. */
#define ARCADE_GRIP 1.30f
#define PACE_GRIP 1.14f

/* NCARS : voitures que le joueur peut choisir ; NMODELS : + camionnette et camion (circulation seulement) */
#define NCARS 10
#define NMODELS 12
#define NPAINTS 10
#define NLIV 10                 /* livrées de course : sponsors, numéros, bandes */
#define NLOOKS (NPAINTS + NLIV) /* aspects au choix : 10 couleurs unies, puis 10 livrées */
enum { DRIVE_FWD, DRIVE_RWD, DRIVE_AWD };
enum { UP_ENGINE, UP_TIRES, UP_WEIGHT, UP_BRAKES, UP_AERO, UP_COUNT };

typedef struct {
    const char *name, *kind;
    float power_kw, mass, grip, brake, vmax_kmh, downforce;
    int gears, drive, electric, price, paint;
    /* silhouette */
    float len, half_w, nose_h, belt_h, roof_h;
    float cab_rear, roof_rear, roof_front, cab_front; /* fractions de longueur */
    float wing, wheel_r;
    int stripe, style;
    float wbase;                      /* demi-empattement en fraction de la longueur (0 = 0.31) */
} CarModel;

typedef struct {
    float power, mass, grip, brake, vmax, downforce, cd, crr;
    int gears, drive, electric;
    float gear_top[8];
} CarSpec;

typedef struct { Mesh *body, *wheel; int nbody, nwheel; float wx, wz, wr; } CarGfx;

extern const CarModel car_models[NMODELS];
extern const uint32_t paints[NPAINTS];
extern const char *paint_names[NPAINTS];
const char *look_name(int look);       /* nom d'une couleur ou d'une livrée */
uint32_t look_color(int look);         /* couleur principale (carte, tableau de bord) */
int look_is_livery(int look);
extern const char *up_names[UP_COUNT];
extern const int up_max[UP_COUNT];

void car_spec(int model, const uint8_t *up, CarSpec *out);
int car_pp(const CarSpec *s);
int car_base_pp(int model);
int up_price(int model, int type, int next_level);
const char *drive_name(int d);
void car_gfx_build(CarGfx *g, int model, int paint);
void car_gfx_free(CarGfx *g);
