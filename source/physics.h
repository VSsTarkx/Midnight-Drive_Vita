#pragma once
#include "track.h"

typedef struct {
    float throttle, brake, steer;       /* steer : -1 gauche .. +1 droite */
    int handbrake, shift_up, shift_down;
} Controls;

typedef struct {
    uint8_t abs, tcs, esp, brake_aid, steer_aid, line, auto_gear;
} Aids;

typedef struct {
    V3 pos;
    float yaw, vx, vz, yaw_rate;
    int gear;                            /* 0..gears-1, -1 = marche arrière */
    float rpm, shift_timer;
    int seg;
    float s, lat;
    float vf, vl, slip;
    int spinning, abs_on, tcs_on, esp_on, aid_brake_on, offroad, kerb;
    float wall_hit;
    float wheel_angle, steer_vis, pitch, roll;
    float throttle_vis, brake_vis;
} Car;

void car_reset(Car *c, const Track *t, float s, float lat);
void car_step(Car *c, const CarSpec *sp, const Track *t, const Controls *in, const Aids *aids, const float *profile, float dt);
/* force motrice (N) à la vitesse v dans un rapport donné */
float car_engine_force(const CarSpec *sp, float v, int gear);
int car_best_gear(const CarSpec *sp, float v);
