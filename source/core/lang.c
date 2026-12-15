#include "lang.h"

int cur_lang = LANG_EN;

void lang_set(int lang) {
    if (lang >= 0 && lang < LANG_COUNT) {
        cur_lang = lang;
    } else {
        cur_lang = LANG_EN;
    }
}

static const char *TABLE[STR_COUNT][LANG_COUNT] = {
    /*                     FR                         PT                        EN                     ES */
    [STR_PRESS_START] = { "Touchez pour commencer",  "Aperte Start",            "Press Start",         "Pulsa Start" },
    [STR_MAIN_MENU]   = { "Menu principal",          "Menu principal",          "Main menu",           "Menu principal" },
    [STR_QUICK_RACE]  = { "Course rapide",           "Corrida rapida",          "Quick race",          "Carrera rapida" },
    [STR_HIGHWAY]     = { "Autoroute infinie",       "Autoestrada infinita",    "Endless highway",     "Autopista infinita" },
    [STR_CAREER]      = { "Mode Carriere",           "Modo Carreira",           "Career Mode",         "Modo Carrera" },
    [STR_TIME_TRIAL]  = { "Contre-la-montre",        "Contra o tempo",          "Time Trial",          "Contrarreloj" },
    [STR_OPTIONS]     = { "Options et aides",        "Opcoes e ajudas",         "Options & assists",   "Opciones y ayudas" },
    [STR_CONTROLS]    = { "Commandes",               "Controles",               "Controls",            "Controles" },
    [STR_QUIT]        = { "Quitter le jeu",          "Sair do jogo",            "Quit game",           "Salir del juego" },
    [STR_BACK]        = { "Retour (O)",              "Voltar (O)",              "Back (O)",            "Volver (O)" },
    [STR_CONFIRM]     = { "Valider (X)",             "Confirmar (X)",           "Confirm (X)",         "Confirmar (X)" },
    [STR_NEW]         = { "NOUVEAU",                 "NOVO",                    "NEW",                 "NUEVO" },
    [STR_LANGUAGE]    = { "Langue",                  "Idioma",                  "Language",            "Idioma" },
    [STR_LANG_NAME]   = { "Francais",                "Portugues",               "English",             "Espanol" },

    /* Garagem / Pistas */
    [STR_CHOOSE_CAR]  = { "Choisir une voiture",     "Escolher carro",          "Choose a car",        "Elegir coche" },
    [STR_CHOOSE_TRACK]= { "Choisir un circuit",      "Escolher pista",          "Choose a track",      "Elegir circuito" },
    [STR_POWER]       = { "Puissance",               "Potencia",                "Power",               "Potencia" },
    [STR_LIGHTNESS]   = { "Legerete",                "Leveza",                  "Lightness",           "Ligereza" },
    [STR_TOP_SPEED]   = { "Vitesse max",             "Velocidade max",          "Top speed",           "Velocidad max" },
    [STR_GRIP]        = { "Adherence",               "Aderencia",               "Grip",                "Adherencia" },
    [STR_BRAKING]     = { "Freinage",                "Frenagem",                "Braking",             "Frenado" },
    [STR_SCENERY]     = { "DECOR",                   "CENARIO",                 "SCENERY",             "ESCENARIO" },
    [STR_DIFFICULTY]  = { "DIFFICULTE",              "DIFICULDADE",             "DIFFICULTY",          "DIFICULTAD" },
    [STR_EASY]        = { "Facile",                  "Facil",                   "Easy",                "Facil" },
    [STR_MEDIUM]      = { "Moyen",                   "Medio",                   "Medium",              "Medio" },
    [STR_HARD]        = { "Difficile",               "Dificil",                 "Hard",                "Dificil" },

    /* HUD e Corrida */
    [STR_POSITION]    = { "POSITION",                "POSICAO",                 "POSITION",            "POSICION" },
    [STR_LAP]         = { "Tour",                    "Volta",                   "Lap",                 "Vuelta" },
    [STR_BEST]        = { "Meilleur",                "Melhor",                  "Best",                "Mejor" },
    [STR_TOTAL]       = { "Total",                   "Total",                   "Total",               "Total" },
    [STR_DISTANCE]    = { "DISTANCE",                "DISTANCIA",               "DISTANCE",            "DISTANCIA" },
    [STR_SCORE]       = { "SCORE",                   "PONTOS",                  "SCORE",               "PUNTOS" },
    [STR_NEAR_MISSES] = { "FROLEMENTS",              "FINAS",                   "NEAR MISSES",         "ROCES" },
    [STR_NEAR_MISS]   = { "FROLEMENT",               "FINA",                    "NEAR MISS",           "ROCE" },
    [STR_COMBO]       = { "COMBO",                   "COMBO",                   "COMBO",               "COMBO" },
    [STR_MAX]         = { "MAX",                     "MAX",                     "MAX",                 "MAX" },
    [STR_PAUSE]       = { "PAUSE",                   "PAUSA",                   "PAUSE",               "PAUSA" },
    [STR_RESUME]      = { "Reprendre",               "Continuar",               "Resume",              "Reanudar" },
    [STR_RESTART]     = { "Recommencer",             "Reiniciar",               "Restart",             "Reiniciar" },
    [STR_EXIT_RACE]   = { "Quitter la course",       "Sair da corrida",         "Quit race",           "Salir de carrera" },
    [STR_FINISH]      = { "ARRIVEE",                 "CHEGADA",                 "FINISH",              "META" },
    /*                     FR                     PT                     EN                 ES */
    [STR_RADIO_OFF]     = { "Radio coupee",        "Radio desligado",     "Radio off",       "Radio apagada" },
    [STR_TIME_LEFT]     = { "TEMPS RESTANT",       "TEMPO RESTANTE",      "TIME LEFT",       "TIEMPO RESTANTE" },
    [STR_STOP_ZONE]     = { "ZONE D'ARRET",        "ZONA DE PARADA",      "STOP ZONE",       "ZONA DE PARADA" },
    [STR_PREP_BRAKE]    = { "Preparez-vous a freiner", "Prepare-se para frear", "Prepare to brake", "Preparate para frenar" },
    [STR_STOP_NOW]      = { "Arretez-vous !",      "Pare agora!",         "Stop!",           "Detente!" },
    [STR_EXIT_RIGHT]    = { "SORTIE A DROITE",     "SAIDA A DIREITA",     "EXIT RIGHT",      "SALIDA A DERECHA" },
    [STR_EXIT_LEFT]     = { "SORTIE A GAUCHE",     "SAIDA A ESQUERDA",    "EXIT LEFT",       "SALIDA A IZQUIERDA" },
    [STR_ROLLING_START] = { "Lancement",           "Lancamento",          "Rolling start",   "Salida lanzada" },
    [STR_LAP_FMT]       = { "Tour %d",             "Volta %d",            "Lap %d",          "Vuelta %d" },
    [STR_LAP_OF_FMT]    = { "Tour %d/%d",          "Volta %d/%d",         "Lap %d/%d",       "Vuelta %d/%d" },
    [STR_RECORD]        = { "Record",              "Recorde",             "Record",          "Record" },
    [STR_SHIFT_UP]      = { "Passez (R) !",        "Suba marcha (R)!",    "Shift up (R)!",   "Sube marcha (R)!" },
    [STR_READY]         = { "Pret ?",              "Pronto?",             "Ready?",          "Listo?" },
    [STR_WRONG_WAY]     = { "SENS INTERDIT !",     "SENTIDO CONTRARIO!",  "WRONG WAY!",      "SENTIDO CONTRARIO!" },
    [STR_NEXT]          = { "Suivant",             "Proxima",             "Next",            "Siguiente" },
    [STR_LAP_TIMES]     = { "TEMPS AU TOUR",       "TEMPOS DE VOLTA",     "LAP TIMES",       "TIEMPOS DE VUELTA" },
    [STR_NONE_YET]      = { "aucun pour l'instant","nenhum por enquanto", "none yet",        "ninguno aun" },
    [STR_AID_LINE]      = { "LIGNE",               "LINHA",               "LINE",            "LINEA" },
    [STR_AID_BRAKE]     = { "FREIN",               "FREIO",               "BRAKE",           "FRENO" },
    [STR_AID_STEER]     = { "DIR.",                "DIR.",                "STEER",           "DIR." },
    [STR_BTN_CAM]       = { "Camera (X)",          "Camera (X)",          "Camera (X)",      "Camara (X)" },
    [STR_BTN_RESET]     = { "Replacer (SELECT)",   "Reposicionar (SELECT)","Reset (SELECT)", "Recolocar (SELECT)" },
    [STR_BTN_PAUSE]     = { "Pause (START)",       "Pausa (START)",       "Pause (START)",   "Pausa (START)" },
    /* Opções, MP3 e Botões PS Vita */
    [STR_DRIVING_AIDS]   = { "Aides a la conduite",     "Ajudas de direcao",       "Driving aids",        "Ayudas de conduccion" },
    [STR_CAMERA]         = { "Camera",                  "Camera",                  "Camera",              "Camara" },
    [STR_SOUND]          = { "Son",                     "Som",                     "Sound",               "Sonido" },
    [STR_MENU_MUSIC]     = { "Musique des menus",       "Musica dos menus",        "Menu music",          "Musica de menus" },
    [STR_MUSIC_VOL]      = { "Volume de la musique",    "Volume da musica",        "Music volume",        "Volumen de musica" },
    [STR_IMPORT_MP3]     = { "Mes MP3 : choisir",       "Meus MP3 : escolher",     "My MP3s : choose",    "Mis MP3 : elegir" },
    [STR_DELETE_MP3]     = { "Effacer mes MP3 importes", "Apagar MP3s importados",  "Delete imported MP3s","Borrar MP3 importados" },
    [STR_ERASE_SAVE]     = { "Effacer la sauvegarde",   "Apagar save do jogo",     "Erase save data",     "Borrar partida" },
    [STR_YES]            = { "Oui",                     "Sim",                     "Yes",                 "Si" },
    [STR_NO]             = { "Non",                     "Nao",                     "No",                  "No" },
    [STR_UNAVAILABLE]    = { "Indisponible",            "Indisponivel",            "Unavailable",         "No disponible" },
    [STR_CHOOSE_MP3]     = { "Choisir mes MP3",         "Escolher meus MP3",       "Choose my MP3s",      "Elegir mis MP3" },
    [STR_PREV_FOLDER]    = { "Dossier precedent",       "Pasta anterior",          "Previous folder",     "Carpeta anterior" },
    [STR_MP3_READY_ONE]  = { "1 morceau pret",          "1 musica pronta",         "1 track ready",       "1 pista lista" },
    [STR_MP3_READY_MANY] = { "%d morceaux prets",       "%d musicas prontas",      "%d tracks ready",     "%d pistas listas" },
    [STR_MP3_NONE]       = { "Aucun morceau importe",   "Nenhuma musica importada","No tracks imported",  "Ninguna pista importada" },
    [STR_MP3_PREP_TITLE] = { "Preparation des MP3",     "Preparando os MP3",       "Preparing MP3s",      "Preparando MP3" },
    [STR_MP3_PREP_DESC1] = { "Vos fichiers MP3 sont prepares pour la radio. Cela", "Seus arquivos MP3 estao sendo preparados para a radio.", "Your MP3 files are being prepared for the radio.", "Tus archivos MP3 se estan preparando para la radio." },
    [STR_MP3_PREP_DESC2] = { "prend un peu de temps, une seule fois par fichier.", "Isso leva um pouco de tempo, apenas uma vez por arquivo.", "This takes a little time, once per file.", "Esto lleva un poco de tiempo, solo una vez por archivo." },
    [STR_MP3_CURRENT]    = { "Fichier en cours :",       "Arquivo atual :",         "Current file :",      "Archivo actual :" },
    [STR_MP3_CONVERTING] = { "Conversion...",           "Convertendo...",          "Converting...",       "Convirtiendo..." },
    [STR_MP3_STOP_HINT]  = { "Appuyez sur O pour arreter.", "Aperte O para parar.", "Press O to stop.",   "Pulsa O para detener." },
    [STR_MP3_NO_CLOSE]   = { "Ne fermez pas la console.", "Nao desligue o console.", "Do not close console.", "No apagues la consola." },
    [STR_MP3_HELP_1]     = { "X : ouvrir un dossier, ou cocher un fichier.", "X : abrir uma pasta ou marcar um arquivo.", "X : open a folder or check a file.", "X : abrir carpeta o marcar archivo." },
    [STR_MP3_HELP_2]     = { "[] : tout cocher dans ce dossier.", "[] : marcar todos nesta pasta.", "[] : check all in this folder.", "[] : marcar todo en esta carpeta." },
    [STR_MP3_HELP_3]     = { "TRIANGLE : importer les fichiers coches.", "TRIANGULO : importar arquivos marcados.", "TRIANGLE : import checked files.", "TRIANGULO : importar archivos marcados." },
    [STR_BTN_IMPORT]     = { "Importer (TRIANGLE)",     "Importar (TRIANGULO)",    "Import (TRIANGLE)",   "Importar (TRIANGULO)" },
    [STR_BTN_CANCEL]     = { "Annuler (O)",             "Cancelar (O)",            "Cancel (O)",          "Cancelar (O)" },
    [STR_OPT_DESC]       = { "Reglez le jeu comme vous l'aimez.", "Configure o jogo do seu jeito.", "Customize the game as you like.", "Configura el juego a tu gusto." },
    [STR_MEILLEUR_SCORE] = { "MEILLEUR SCORE",          "MELHOR PONTUACAO",        "BEST SCORE",          "MEJOR PUNTUACION" },
    [STR_LIBRE]          = { "Libre",                   "Livre",                   "Free",                "Libre" },
};

const char *tr(int id) {
    if (id < 0 || id >= STR_COUNT) return "";
    if (cur_lang < 0 || cur_lang >= LANG_COUNT) return TABLE[id][LANG_EN];
    return TABLE[id][cur_lang];
}
