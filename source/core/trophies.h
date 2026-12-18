#pragma once
#include <stdint.h>
#include "draw.h"

#define NTROPHIES 16

enum { TR_BRONZE = 0, TR_SILVER = 1, TR_GOLD = 2, TR_PLATINUM = 3 };

typedef struct {
    const char *badge;   /* texto curto desenhado dentro do quadradinho */
    const char *name;
    const char *desc;
    uint8_t tier;
} TrophyDef;

static const TrophyDef trophy_defs[NTROPHIES] = {
    { "250", "Pe na Tabua",             "Atinja 250 km/h",                              TR_BRONZE },
    { "300", "Quebrando o Vento",       "Atinja 300 km/h",                              TR_BRONZE },
    { "F1",  "Primeira Fina",           "Faca 1 fina no trafego",                       TR_BRONZE },
    { "x5",  "Mestre do Zig-Zag",       "Alcance combo x5 de finas",                    TR_BRONZE },
    { "5KM", "Pe de Chumbo",            "Rode 5 km na autoestrada",                     TR_BRONZE },
    { "3KM", "Sob a Garoa",             "Rode 3 km na Autoestrada Chuva",               TR_BRONZE },
    { "1o",  "Primeira Vitoria",        "Venca uma corrida em 1o lugar",                TR_BRONZE },
    { "340", "Foguete de Asfalto",      "Atinja 340 km/h",                              TR_SILVER },
    { "x10", "Combo Implacavel",        "Alcance combo x10 de finas",                   TR_SILVER },
    { "15K", "Viagem Longa",            "Rode 15 km na autoestrada",                    TR_SILVER },
    { "5KT", "Olho no Trovao",          "Rode 5 km na Tempestade Noturna",              TR_SILVER },
    { "10K", "Piloto Limpo",            "Faca 10.000 pts na autoestrada sem bater",     TR_SILVER },
    { "25K", "Rei da Madrugada",        "Faca 25.000 pts em uma sessao na autoestrada", TR_GOLD },
    { "REC", "Relogio Suico",           "Bata o recorde no Contra o Tempo",             TR_GOLD },
    { "S-2", "Carteira Assinada",       "Conclua a licenca S-2 Volta perfeita",         TR_GOLD },
    { "PLT", "Lenda de Midnight Drive", "Conquiste todos os outros 15 trofeus",         TR_PLATINUM },
};

static inline uint32_t trophy_tier_color(int tier)
{
    switch (tier) {
    case TR_BRONZE:   return RGB(196, 122, 68);
    case TR_SILVER:   return RGB(196, 206, 220);
    case TR_GOLD:     return RGB(242, 198, 56);
    default:          return RGB(92, 224, 245);
    }
}

static inline int trophy_count(uint16_t mask)
{
    int n = 0;
    for (int i = 0; i < NTROPHIES; i++)
        if (mask & (1u << i)) n++;
    return n;
}

/* desenha o quadradinho da raridade com o selo curto centralizado */
static inline void draw_trophy_badge(float x, float y, float sz, int id, int unlocked)
{
    const TrophyDef *td = &trophy_defs[id];
    uint32_t fill = unlocked ? trophy_tier_color(td->tier) : RGB(44, 48, 62);
    uint32_t edge = unlocked ? RGB(250, 250, 255) : RGB(82, 86, 102);
    uint32_t ink  = unlocked ? RGB(16, 18, 24) : RGB(125, 130, 145);
    d2_rect(x - 1, y - 1, sz + 2, sz + 2, edge);
    d2_rect(x, y, sz, sz, fill);
    d2_textc(x + sz * 0.5f, y + (sz - 10.0f) * 0.5f, FS, ink, unlocked ? td->badge : "---");
}
