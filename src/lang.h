// Traductions du panneau DRONE.
// La langue est lue dans le reglage du jeu (settings.machine.toml : language = "xx").
// Langue inconnue -> anglais.
//
// Pour ajouter une langue : une entree de plus dans kLangs.
// Les etiquettes (ALTITUDE...) sont en MAJUSCULES comme celles du jeu.
// Les touches (key_*) font 15 octets maximum (UTF-8).
#pragma once

struct LangText {
    const char* code;      // code du jeu ("fr", "zh-CN"...) ; compare sur le debut
    const char* title;     // titre du panneau (remplace CAMERA)
    const char* altitude;  // ligne 1 : altitude du drone
    const char* ground;    // ligne 2 : altitude du sol sous le drone
    const char* height;    // ligne 3 : hauteur au-dessus du sol
    const char* state;     // ligne 4 : etat
    const char* flying;    // valeur de la ligne 4
    const char* act_updown;
    const char* act_move;
    const char* key_fast;  // nom de la touche Maj/Shift
    const char* act_fast;
    const char* act_land;
    const char* act_launch; // indication dans le panneau CAMERA : F7 lancer le drone
    const char* mode_stab;  // mode de vol : drone photo stabilise
    const char* mode_fpv;   // mode de vol : FPV (acro)
    const char* act_mode;   // touche : changer de mode
    const char* act_throttle;
    const char* act_tilt;
    const char* act_yaw;
    const char* speed;      // etiquette : vitesse
    const char* fast;       // etiquette : mode rapide
    const char* on;         // valeur d'une ligne d'etat active (verte)
    const char* off;        // valeur d'une ligne d'etat inactive
};

static const LangText kLangs[] = {
    {"en", "DRONE", "ALTITUDE", "GROUND", "HEIGHT", "DRONE", "flying",
           "down/up", "move", "Shift", "fast", "land", "drone", "STABILIZED", "FPV", "mode", "throttle", "tilt", "yaw", "SPEED", "FAST", "on", "off"},
    {"fr", "DRONE", "ALTITUDE", "SOL", "HAUTEUR", "DRONE", "en vol",
           "descendre/monter", "déplacer", "Maj", "vite", "ranger", "drone", "STABILISÉ", "FPV", "mode", "gaz", "incliner", "pivoter", "VITESSE", "RAPIDE", "activé", "désactivé"},
    {"de", "DROHNE", "HÖHE", "BODEN", "ÜBER BODEN", "DROHNE", "fliegt",
           "runter/hoch", "bewegen", "Umschalt", "schnell", "landen", "Drohne", "STABILISIERT", "FPV", "Modus", "Gas", "neigen", "drehen", "TEMPO", "SCHNELL", "an", "aus"},
    {"es", "DRON", "ALTITUD", "SUELO", "ALTURA", "DRON", "en vuelo",
           "bajar/subir", "mover", "Mayús", "rápido", "aterrizar", "dron", "ESTABILIZADO", "FPV", "modo", "acelerador", "inclinar", "girar", "VELOCIDAD", "RÁPIDO", "activado", "desactivado"},
    {"it", "DRONE", "ALTITUDINE", "SUOLO", "ALTEZZA", "DRONE", "in volo",
           "giù/su", "muovi", "Maiusc", "veloce", "atterra", "drone", "STABILIZZATO", "FPV", "modalità", "gas", "inclina", "ruota", "VELOCITÀ", "VELOCE", "attivo", "disattivo"},
    {"pt", "DRONE", "ALTITUDE", "SOLO", "ALTURA", "DRONE", "em voo",
           "descer/subir", "mover", "Shift", "rápido", "pousar", "drone", "ESTABILIZADO", "FPV", "modo", "acelerador", "inclinar", "girar", "VELOCIDADE", "RÁPIDO", "ativado", "desativado"},
    {"pl", "DRON", "WYSOKOŚĆ", "TEREN", "NAD TERENEM", "DRON", "w locie",
           "w dół/w górę", "ruch", "Shift", "szybko", "ląduj", "dron", "STABILIZACJA", "FPV", "tryb", "gaz", "przechył", "obrót", "PRĘDKOŚĆ", "SZYBKO", "wł.", "wył."},
    {"cs", "DRON", "VÝŠKA", "TERÉN", "NAD TERÉNEM", "DRON", "letí",
           "dolů/nahoru", "pohyb", "Shift", "rychle", "přistát", "dron", "STABILIZACE", "FPV", "režim", "plyn", "náklon", "otočit", "RYCHLOST", "RYCHLE", "zap.", "vyp."},
    {"ru", "ДРОН", "ВЫСОТА", "ЗЕМЛЯ", "НАД ЗЕМЛЁЙ", "ДРОН", "в полёте",
           "вниз/вверх", "движение", "Shift", "быстрее", "посадка", "дрон", "СТАБИЛИЗАЦИЯ", "FPV", "режим", "газ", "наклон", "поворот", "СКОРОСТЬ", "БЫСТРО", "вкл.", "выкл."},
    {"uk", "ДРОН", "ВИСОТА", "ЗЕМЛЯ", "НАД ЗЕМЛЕЮ", "ДРОН", "у польоті",
           "вниз/вгору", "рух", "Shift", "швидше", "посадка", "дрон", "СТАБІЛІЗАЦІЯ", "FPV", "режим", "газ", "нахил", "поворот", "ШВИДКІСТЬ", "ШВИДКО", "увімк.", "вимк."},
    {"ja", "ドローン", "高度", "地面", "対地高度", "ドローン", "飛行中",
           "下降/上昇", "移動", "Shift", "高速", "着陸", "ドローン", "安定", "FPV", "モード", "スロットル", "傾き", "旋回", "速度", "高速", "オン", "オフ"},
    {"ko", "드론", "고도", "지면", "지면 위", "드론", "비행 중",
           "하강/상승", "이동", "Shift", "빠르게", "착륙", "드론", "안정화", "FPV", "모드", "스로틀", "기울기", "회전", "속도", "빠르게", "켜짐", "꺼짐"},
    {"zh-TW", "無人機", "高度", "地面", "離地", "無人機", "飛行中",
              "下降/上升", "移動", "Shift", "加速", "降落", "無人機", "穩定", "FPV", "模式", "油門", "傾斜", "轉向", "速度", "加速", "開啟", "關閉"},
    {"zh", "无人机", "高度", "地面", "离地", "无人机", "飞行中",
           "下降/上升", "移动", "Shift", "加速", "降落", "无人机", "稳定", "FPV", "模式", "油门", "倾斜", "转向", "速度", "加速", "开启", "关闭"},
};

// Choisit la traduction pour un code de langue du jeu (ex. "fr", "pt-BR", "zh-CN").
static const LangText* FindLang(const char* code)
{
    if (code && *code) {
        for (const LangText& l : kLangs) {           // d'abord le code exact (zh-TW)
            if (_stricmp(code, l.code) == 0) return &l;
        }
        for (const LangText& l : kLangs) {           // puis le prefixe (pt-BR -> pt, zh-CN -> zh)
            size_t n = strlen(l.code);
            if (_strnicmp(code, l.code, n) == 0 && (code[n] == 0 || code[n] == '-' || code[n] == '_'))
                return &l;
        }
    }
    return &kLangs[0];
}
