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

    /* Extras do HUD */
    STR_RADIO_OFF,
    STR_TIME_LEFT,
    STR_STOP_ZONE,
    STR_PREP_BRAKE,
    STR_STOP_NOW,
    STR_EXIT_RIGHT,
    STR_EXIT_LEFT,
    STR_ROLLING_START,
    STR_LAP_FMT,
    STR_LAP_OF_FMT,
    STR_RECORD,
    STR_SHIFT_UP,
    STR_READY,
    STR_WRONG_WAY,
    STR_NEXT,
    STR_LAP_TIMES,
    STR_NONE_YET,
    STR_AID_LINE,
    STR_AID_BRAKE,
    STR_AID_STEER,
    STR_BTN_CAM,
    STR_BTN_RESET,
    STR_BTN_PAUSE,

    STR_COUNT
};

extern int cur_lang;

void lang_set(int lang);
const char *tr(int id);
