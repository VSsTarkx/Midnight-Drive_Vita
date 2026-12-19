#pragma once
#include <stdint.h>
#include "draw.h"

#define NTROPHIES 16

enum { TR_BRONZE = 0, TR_SILVER = 1, TR_GOLD = 2, TR_PLATINUM = 3 };
enum {
    TI_SPEED = 0,
    TI_NEAR = 1,
    TI_DIST = 2,
    TI_RAIN = 3,
    TI_WIN = 4,
    TI_TIME = 5,
    TI_LIC = 6,
    TI_PLAT = 7
};

typedef struct {
    const char *badge;   /* texto curto ao lado do quadradinho */
    const char *name;
    const char *desc;
    uint8_t tier;
    uint8_t icon;
} TrophyDef;

static const TrophyDef trophy_defs[NTROPHIES] = {
    { "250", "Pe na Tabua",             "Atinja 250 km/h",                              TR_BRONZE,   TI_SPEED },
    { "300", "Quebrando o Vento",       "Atinja 300 km/h",                              TR_BRONZE,   TI_SPEED },
    { "F1",  "Primeira Fina",           "Faca 1 fina no trafego",                       TR_BRONZE,   TI_NEAR  },
    { "x5",  "Mestre do Zig-Zag",       "Alcance combo x5 de finas",                    TR_BRONZE,   TI_NEAR  },
    { "5KM", "Pe de Chumbo",            "Rode 5 km na autoestrada",                     TR_BRONZE,   TI_DIST  },
    { "3KM", "Sob a Garoa",             "Rode 3 km na Autoestrada Chuva",               TR_BRONZE,   TI_RAIN  },
    { "1o",  "Primeira Vitoria",        "Venca uma corrida em 1o lugar",                TR_BRONZE,   TI_WIN   },
    { "340", "Foguete de Asfalto",      "Atinja 340 km/h",                              TR_SILVER,   TI_SPEED },
    { "x10", "Combo Implacavel",        "Alcance combo x10 de finas",                   TR_SILVER,   TI_NEAR  },
    { "15K", "Viagem Longa",            "Rode 15 km na autoestrada",                    TR_SILVER,   TI_DIST  },
    { "5KT", "Olho no Trovao",          "Rode 5 km na Tempestade Noturna",              TR_SILVER,   TI_RAIN  },
    { "10K", "Piloto Limpo",            "Faca 10.000 pts na autoestrada sem bater",     TR_SILVER,   TI_WIN   },
    { "25K", "Rei da Madrugada",        "Faca 25.000 pts em uma sessao na autoestrada", TR_GOLD,     TI_WIN   },
    { "REC", "Relogio Suico",           "Bata o recorde no Contra o Tempo",             TR_GOLD,     TI_TIME  },
    { "S-2", "Carteira Assinada",       "Conclua a licenca S-2 Volta perfeita",         TR_GOLD,     TI_LIC   },
    { "PLT", "Lenda de Midnight Drive", "Conquiste todos os outros 15 trofeus",         TR_PLATINUM, TI_PLAT  },
};

static inline uint32_t trophy_tier_color(int tier)
{
    switch (tier) {
    case TR_BRONZE:   return RGB(205, 127, 68);
    case TR_SILVER:   return RGB(206, 214, 226);
    case TR_GOLD:     return RGB(246, 200, 56);
    default:          return RGB(92, 228, 248);
    }
}

static inline uint32_t trophy_tier_dark(int tier)
{
    switch (tier) {
    case TR_BRONZE:   return RGB(120, 68, 32);
    case TR_SILVER:   return RGB(122, 130, 144);
    case TR_GOLD:     return RGB(156, 114, 22);
    default:          return RGB(38, 132, 156);
    }
}

static inline int trophy_count(uint16_t mask)
{
    int n = 0;
    for (int i = 0; i < NTROPHIES; i++)
        if (mask & (1u << i)) n++;
    return n;
}

/* desenha a taca na cor da categoria + mini icone da conquista */
static inline void draw_trophy_badge(float x, float y, float sz, int id, int unlocked)
{
    const TrophyDef *td = &trophy_defs[id];
    uint32_t tier_col = trophy_tier_color(td->tier);
    uint32_t tier_shd = trophy_tier_dark(td->tier);
    uint32_t bg   = unlocked ? RGB(26, 30, 44) : RGB(22, 26, 38);
    uint32_t edge = unlocked ? tier_col : tier_shd;
    uint32_t cup  = unlocked ? tier_col : RGB(62, 68, 84);
    uint32_t cupd = unlocked ? tier_shd : RGB(44, 48, 60);
    uint32_t sym  = unlocked ? RGB(18, 20, 28) : tier_shd;

    /* moldura do quadrado com a cor da categoria */
    d2_rect(x - 1, y - 1, sz + 2, sz + 2, edge);
    d2_rect(x, y, sz, sz, bg);

    /* taca do trofeu centralizada (alcas, bojo, haste e base) */
    float cx = x + sz * 0.5f;
    float ty = y + 4.0f;
    d2_rect(cx - 10.0f, ty + 2.0f, 3.0f, 6.0f, cupd);  /* alca esquerda */
    d2_rect(cx + 7.0f,  ty + 2.0f, 3.0f, 6.0f, cupd);  /* alca direita */
    d2_rect(cx - 7.0f,  ty,        14.0f, 11.0f, cup); /* corpo da taca */
    d2_rect(cx - 5.0f,  ty + 11.0f, 10.0f, 3.0f, cupd);/* funil */
    d2_rect(cx - 2.0f,  ty + 14.0f, 4.0f,  4.0f, cup); /* haste */
    d2_rect(cx - 6.0f,  ty + 18.0f, 12.0f, 3.0f, cupd);/* pedestal */

    /* mini icone tematico gravado no centro da taca */
    float ix = cx - 4.0f;
    float iy = ty + 2.0f;
    switch (td->icon) {
    case TI_SPEED: /* ponteiro de velocimetro */
        d2_rect(ix, iy + 5.0f, 8.0f, 2.0f, sym);
        d2_rect(ix + 3.0f, iy + 3.0f, 2.0f, 2.0f, sym);
        d2_rect(ix + 5.0f, iy + 1.0f, 2.0f, 2.0f, sym);
        break;
    case TI_NEAR: /* setas duplas de fina / zig-zag */
        d2_rect(ix, iy + 1.0f, 5.0f, 2.0f, sym);
        d2_rect(ix + 3.0f, iy + 4.0f, 5.0f, 2.0f, sym);
        break;
    case TI_DIST: /* pista com faixa central tracejada */
        d2_rect(ix, iy, 2.0f, 7.0f, sym);
        d2_rect(ix + 6.0f, iy, 2.0f, 7.0f, sym);
        d2_rect(ix + 3.0f, iy + 1.0f, 2.0f, 2.0f, sym);
        d2_rect(ix + 3.0f, iy + 4.0f, 2.0f, 2.0f, sym);
        break;
    case TI_RAIN: /* nuvem e gotas de chuva */
        d2_rect(ix + 1.0f, iy, 6.0f, 3.0f, sym);
        d2_rect(ix + 1.0f, iy + 4.0f, 2.0f, 3.0f, sym);
        d2_rect(ix + 5.0f, iy + 4.0f, 2.0f, 3.0f, sym);
        break;
    case TI_WIN: /* coroa de vitoria */
        d2_rect(ix, iy + 1.0f, 2.0f, 4.0f, sym);
        d2_rect(ix + 3.0f, iy, 2.0f, 5.0f, sym);
        d2_rect(ix + 6.0f, iy + 1.0f, 2.0f, 4.0f, sym);
        d2_rect(ix, iy + 5.0f, 8.0f, 2.0f, sym);
        break;
    case TI_TIME: /* cronometro */
        d2_rect(ix + 2.0f, iy, 4.0f, 1.0f, sym);
        d2_rect(ix + 1.0f, iy + 2.0f, 6.0f, 5.0f, sym);
        d2_rect(ix + 3.0f, iy + 3.0f, 2.0f, 2.0f, cup);
        break;
    case TI_LIC: /* carteira de piloto */
        d2_rect(ix, iy + 1.0f, 8.0f, 5.0f, sym);
        d2_rect(ix + 1.0f, iy + 2.0f, 2.0f, 3.0f, cup);
        d2_rect(ix + 4.0f, iy + 2.0f, 3.0f, 1.0f, cup);
        break;
    default: /* estrela de platina */
        d2_rect(ix + 3.0f, iy, 2.0f, 7.0f, sym);
        d2_rect(ix, iy + 2.0f, 8.0f, 3.0f, sym);
        break;
    }
}
