#pragma once
#include "platform.h"

void game_init(void);
void game_exit(void);
void game_update(const Input *in, float dt);
void game_render(float slider);
int game_wants_quit(void);
/* le jeu doit-il être mis en pause (fermeture du couvercle, menu HOME) ? */
void game_suspend(void);
int game_get_state(void);
