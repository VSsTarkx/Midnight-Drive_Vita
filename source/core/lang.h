#pragma once

enum {
    LANG_FR = 0,
    LANG_PT,
    LANG_EN,
    LANG_ES,
    LANG_COUNT
};

enum {
    STR_PRESS_START = 0,
    STR_MAIN_MENU,
    STR_QUICK_RACE,
    STR_HIGHWAY,
    STR_CAREER,
    STR_TIME_TRIAL,
    STR_OPTIONS,
    STR_CONTROLS,
    STR_QUIT,
    STR_BACK,
    STR_CONFIRM,
    STR_NEW,
    STR_LANGUAGE,
    STR_LANG_NAME,

    /* Garagem / Concessionária / Pistas */
    STR_CHOOSE_CAR,
    STR_CHOOSE_TRACK,
    STR_POWER,
    STR_LIGHTNESS,
    STR_TOP_SPEED,
    STR_GRIP,
    STR_BRAKING,
    STR_SCENERY,
    STR_DIFFICULTY,
    STR_EASY,
    STR_MEDIUM,
    STR_HARD,

    /* HUD e Corrida */
    STR_POSITION,
    STR_LAP,
    STR_BEST,
    STR_TOTAL,
    STR_DISTANCE,
    STR_SCORE,
    STR_NEAR_MISSES,
    STR_NEAR_MISS,
    STR_COMBO,
    STR_MAX,
    STR_PAUSE,
    STR_RESUME,
    STR_RESTART,
    STR_EXIT_RACE,
    STR_FINISH,

    STR_COUNT
};

extern int cur_lang;

void lang_set(int lang);
const char *tr(int id);
