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
    const char* photo;      // etiquette : photo (RB / P)
    const char* saved;      // valeur juste apres une photo
    const char* act_photo;  // touche : prendre une photo
    const char* toast;      // notification du jeu apres une photo
};

static const LangText kLangs[] = {
    {"en", "DRONE", "ALTITUDE", "GROUND", "HEIGHT", "DRONE", "flying",
           "down/up", "move", "Shift", "fast", "land", "drone", "STABILIZED", "FPV", "mode", "throttle", "tilt", "yaw", "SPEED", "FAST", "on", "off", "PHOTO", "saved", "photo", "Drone photo saved"},
    {"fr", "DRONE", "ALTITUDE", "SOL", "HAUTEUR", "DRONE", "en vol",
           "descendre/monter", "déplacer", "Maj", "vite", "ranger", "drone", "STABILISÉ", "FPV", "mode", "gaz", "incliner", "pivoter", "VITESSE", "RAPIDE", "activé", "désactivé", "PHOTO", "enregistrée", "photo", "Photo du drone enregistrée"},
    {"de", "DROHNE", "HÖHE", "BODEN", "ÜBER BODEN", "DROHNE", "fliegt",
           "runter/hoch", "bewegen", "Umschalt", "schnell", "landen", "Drohne", "STABILISIERT", "FPV", "Modus", "Gas", "neigen", "drehen", "TEMPO", "SCHNELL", "an", "aus", "FOTO", "gespeichert", "Foto", "Drohnenfoto gespeichert"},
    {"es", "DRON", "ALTITUD", "SUELO", "ALTURA", "DRON", "en vuelo",
           "bajar/subir", "mover", "Mayús", "rápido", "aterrizar", "dron", "ESTABILIZADO", "FPV", "modo", "acelerador", "inclinar", "girar", "VELOCIDAD", "RÁPIDO", "activado", "desactivado", "FOTO", "guardada", "foto", "Foto del dron guardada"},
    {"it", "DRONE", "ALTITUDINE", "SUOLO", "ALTEZZA", "DRONE", "in volo",
           "giù/su", "muovi", "Maiusc", "veloce", "atterra", "drone", "STABILIZZATO", "FPV", "modalità", "gas", "inclina", "ruota", "VELOCITÀ", "VELOCE", "attivo", "disattivo", "FOTO", "salvata", "foto", "Foto del drone salvata"},
    {"pt", "DRONE", "ALTITUDE", "SOLO", "ALTURA", "DRONE", "em voo",
           "descer/subir", "mover", "Shift", "rápido", "pousar", "drone", "ESTABILIZADO", "FPV", "modo", "acelerador", "inclinar", "girar", "VELOCIDADE", "RÁPIDO", "ativado", "desativado", "FOTO", "salva", "foto", "Foto do drone salva"},
    {"pl", "DRON", "WYSOKOŚĆ", "TEREN", "NAD TERENEM", "DRON", "w locie",
           "w dół/w górę", "ruch", "Shift", "szybko", "ląduj", "dron", "STABILIZACJA", "FPV", "tryb", "gaz", "przechył", "obrót", "PRĘDKOŚĆ", "SZYBKO", "wł.", "wył.", "ZDJĘCIE", "zapisane", "zdjęcie", "Zdjęcie z drona zapisane"},
    {"cs", "DRON", "VÝŠKA", "TERÉN", "NAD TERÉNEM", "DRON", "letí",
           "dolů/nahoru", "pohyb", "Shift", "rychle", "přistát", "dron", "STABILIZACE", "FPV", "režim", "plyn", "náklon", "otočit", "RYCHLOST", "RYCHLE", "zap.", "vyp.", "FOTKA", "uloženo", "fotka", "Fotka z dronu uložena"},
    {"ru", "ДРОН", "ВЫСОТА", "ЗЕМЛЯ", "НАД ЗЕМЛЁЙ", "ДРОН", "в полёте",
           "вниз/вверх", "движение", "Shift", "быстрее", "посадка", "дрон", "СТАБИЛИЗАЦИЯ", "FPV", "режим", "газ", "наклон", "поворот", "СКОРОСТЬ", "БЫСТРО", "вкл.", "выкл.", "ФОТО", "сохранено", "фото", "Фото с дрона сохранено"},
    {"uk", "ДРОН", "ВИСОТА", "ЗЕМЛЯ", "НАД ЗЕМЛЕЮ", "ДРОН", "у польоті",
           "вниз/вгору", "рух", "Shift", "швидше", "посадка", "дрон", "СТАБІЛІЗАЦІЯ", "FPV", "режим", "газ", "нахил", "поворот", "ШВИДКІСТЬ", "ШВИДКО", "увімк.", "вимк.", "ФОТО", "збережено", "фото", "Фото з дрона збережено"},
    {"ja", "ドローン", "高度", "地面", "対地高度", "ドローン", "飛行中",
           "下降/上昇", "移動", "Shift", "高速", "着陸", "ドローン", "安定", "FPV", "モード", "スロットル", "傾き", "旋回", "速度", "高速", "オン", "オフ", "写真", "保存しました", "写真", "ドローン写真を保存しました"},
    {"ko", "드론", "고도", "지면", "지면 위", "드론", "비행 중",
           "하강/상승", "이동", "Shift", "빠르게", "착륙", "드론", "안정화", "FPV", "모드", "스로틀", "기울기", "회전", "속도", "빠르게", "켜짐", "꺼짐", "사진", "저장됨", "사진", "드론 사진 저장됨"},
    {"zh-TW", "無人機", "高度", "地面", "離地", "無人機", "飛行中",
              "下降/上升", "移動", "Shift", "加速", "降落", "無人機", "穩定", "FPV", "模式", "油門", "傾斜", "轉向", "速度", "加速", "開啟", "關閉", "照片", "已儲存", "拍照", "無人機照片已儲存"},
    {"zh", "无人机", "高度", "地面", "离地", "无人机", "飞行中",
           "下降/上升", "移动", "Shift", "加速", "降落", "无人机", "稳定", "FPV", "模式", "油门", "倾斜", "转向", "速度", "加速", "开启", "关闭", "照片", "已保存", "拍照", "无人机照片已保存"},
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

// --- Section DRONE de la page Commandes du jeu : une ligne par commande (ordre de BindId),
// nom puis description courte. Meme ordre de langues que kLangs.
constexpr int kBindRows = 13;
struct BindText {
    const char* label[kBindRows];
    const char* desc[kBindRows];
    const char* count;   // "%d commandes", comme les sections du jeu
    const char* fixed;   // case non modifiable (texte du jeu)
};

static const BindText kBindLangs[] = {
    {{"Launch or land", "Stabilized / FPV", "Take a photo", "Hide or show the HUD", "Fast", "Forward", "Back",
      "Left", "Right", "Up", "Down", "Turn left", "Turn right"},
     {"Hold the camera first.", "Switch the flight mode.", "Saved like the game's photos.",
      "Keyboard: the game's own key.", "Stabilized mode, hold.", "FPV: nose down.", "FPV: nose up.",
      "FPV: roll left.", "FPV: roll right.", "FPV: more throttle.", "FPV: less throttle.", "FPV mode.", "FPV mode."},
     "%d controls", "This binding is fixed."},
    {{"Faire décoller ou ranger", "Stabilisé / FPV", "Prendre une photo", "Masquer ou afficher l’interface",
      "Rapide", "Avancer", "Reculer", "Gauche", "Droite", "Monter", "Descendre", "Pivoter à gauche",
      "Pivoter à droite"},
     {"Sortez d’abord l’appareil photo.", "Change le mode de vol.", "Enregistrée comme les photos du jeu.",
      "Clavier : la touche du jeu.", "Mode stabilisé, maintenir.", "FPV : piquer.", "FPV : cabrer.",
      "FPV : incliner à gauche.", "FPV : incliner à droite.", "FPV : plus de gaz.", "FPV : moins de gaz.",
      "Mode FPV.", "Mode FPV."},
     "%d commandes", "Cette affectation est fixe."},
    {{"Starten oder landen", "Stabilisiert / FPV", "Foto aufnehmen", "HUD aus- oder einblenden", "Schnell",
      "Vorwärts", "Rückwärts", "Links", "Rechts", "Hoch", "Runter", "Nach links drehen", "Nach rechts drehen"},
     {"Zuerst die Kamera nehmen.", "Flugmodus wechseln.", "Gespeichert wie die Fotos des Spiels.",
      "Tastatur: die Taste des Spiels.", "Stabilisiert, halten.", "FPV: Nase runter.", "FPV: Nase hoch.",
      "FPV: nach links rollen.", "FPV: nach rechts rollen.", "FPV: mehr Gas.", "FPV: weniger Gas.",
      "FPV-Modus.", "FPV-Modus."},
     "%d Steuerungen", "Diese Belegung ist fest."},
    {{"Despegar o aterrizar", "Estabilizado / FPV", "Hacer una foto", "Ocultar o mostrar la interfaz", "Rápido",
      "Adelante", "Atrás", "Izquierda", "Derecha", "Subir", "Bajar", "Girar a la izquierda",
      "Girar a la derecha"},
     {"Saca antes la cámara.", "Cambia el modo de vuelo.", "Se guarda como las fotos del juego.",
      "Teclado: la tecla del juego.", "Modo estabilizado, mantener.", "FPV: morro abajo.", "FPV: morro arriba.",
      "FPV: alabear a la izquierda.", "FPV: alabear a la derecha.", "FPV: más gas.", "FPV: menos gas.",
      "Modo FPV.", "Modo FPV."},
     "%d controles", "Esta asignación es fija."},
    {{"Decolla o atterra", "Stabilizzato / FPV", "Scatta una foto", "Nascondi o mostra l’interfaccia",
      "Veloce", "Avanti", "Indietro", "Sinistra", "Destra", "Su", "Giù", "Ruota a sinistra", "Ruota a destra"},
     {"Prima prendi la fotocamera.", "Cambia la modalità di volo.", "Salvata come le foto del gioco.",
      "Tastiera: il tasto del gioco.", "Stabilizzato, tieni premuto.", "FPV: muso in giù.", "FPV: muso in su.",
      "FPV: rollio a sinistra.", "FPV: rollio a destra.", "FPV: più gas.", "FPV: meno gas.",
      "Modalità FPV.", "Modalità FPV."},
     "%d comandi", "Questa assegnazione è fissa."},
    {{"Descolar ou aterrar", "Estabilizado / FPV", "Tirar uma foto", "Ocultar ou mostrar a interface", "Rápido",
      "Frente", "Trás", "Esquerda", "Direita", "Subir", "Descer", "Girar à esquerda", "Girar à direita"},
     {"Pegue a câmera primeiro.", "Muda o modo de voo.", "Salva como as fotos do jogo.",
      "Teclado: a tecla do jogo.", "Modo estabilizado, segurar.", "FPV: bico para baixo.",
      "FPV: bico para cima.", "FPV: rolar à esquerda.", "FPV: rolar à direita.", "FPV: mais aceleração.",
      "FPV: menos aceleração.", "Modo FPV.", "Modo FPV."},
     "%d controles", "Esta atribuição é fixa."},
    {{"Start lub lądowanie", "Stabilizowany / FPV", "Zrób zdjęcie", "Ukryj lub pokaż interfejs", "Szybko",
      "Do przodu", "Do tyłu", "W lewo", "W prawo", "W górę", "W dół", "Obrót w lewo", "Obrót w prawo"},
     {"Najpierw wyjmij aparat.", "Zmienia tryb lotu.", "Zapisane jak zdjęcia z gry.",
      "Klawiatura: klawisz gry.", "Tryb stabilizowany, przytrzymaj.", "FPV: nos w dół.", "FPV: nos w górę.",
      "FPV: przechył w lewo.", "FPV: przechył w prawo.", "FPV: więcej gazu.", "FPV: mniej gazu.",
      "Tryb FPV.", "Tryb FPV."},
     "%d sterowań", "To przypisanie jest stałe."},
    {{"Vzlétnout nebo přistát", "Stabilizovaný / FPV", "Vyfotit", "Skrýt nebo zobrazit rozhraní", "Rychle",
      "Dopředu", "Dozadu", "Doleva", "Doprava", "Nahoru", "Dolů", "Otočit doleva", "Otočit doprava"},
     {"Nejdřív vytáhněte fotoaparát.", "Přepne režim letu.", "Uloží se jako fotky ze hry.",
      "Klávesnice: klávesa hry.", "Stabilizovaný režim, držet.", "FPV: nos dolů.", "FPV: nos nahoru.",
      "FPV: náklon doleva.", "FPV: náklon doprava.", "FPV: víc plynu.", "FPV: míň plynu.",
      "Režim FPV.", "Režim FPV."},
     "%d ovládání", "Toto přiřazení je pevné."},
    {{"Взлёт или посадка", "Стабилизация / FPV", "Сделать фото", "Скрыть или показать интерфейс", "Быстро",
      "Вперёд", "Назад", "Влево", "Вправо", "Вверх", "Вниз", "Поворот влево", "Поворот вправо"},
     {"Сначала возьмите камеру.", "Меняет режим полёта.", "Сохраняется как фото игры.",
      "Клавиатура: клавиша игры.", "Режим стабилизации, удерживать.", "FPV: нос вниз.", "FPV: нос вверх.",
      "FPV: крен влево.", "FPV: крен вправо.", "FPV: больше газа.", "FPV: меньше газа.",
      "Режим FPV.", "Режим FPV."},
     "Управление: %d", "Это назначение нельзя изменить."},
    {{"Зліт або посадка", "Стабілізація / FPV", "Зробити фото", "Сховати або показати інтерфейс", "Швидко",
      "Уперед", "Назад", "Ліворуч", "Праворуч", "Угору", "Униз", "Поворот ліворуч", "Поворот праворуч"},
     {"Спершу візьміть камеру.", "Змінює режим польоту.", "Зберігається як фото гри.",
      "Клавіатура: клавіша гри.", "Режим стабілізації, утримувати.", "FPV: ніс униз.", "FPV: ніс угору.",
      "FPV: крен ліворуч.", "FPV: крен праворуч.", "FPV: більше газу.", "FPV: менше газу.",
      "Режим FPV.", "Режим FPV."},
     "Керування: %d", "Це призначення не можна змінити."},
    {{"離陸・着陸", "安定 / FPV", "写真を撮る", "UIの表示切替", "高速", "前進", "後退", "左", "右", "上昇", "下降",
      "左旋回", "右旋回"},
     {"先にカメラを持ちます。", "飛行モードを切り替えます。", "ゲームの写真と同じく保存されます。",
      "キーボード：ゲームのキー。", "安定モード、長押し。", "FPV：機首下げ。", "FPV：機首上げ。", "FPV：左にロール。",
      "FPV：右にロール。", "FPV：スロットル上げ。", "FPV：スロットル下げ。", "FPVモード。", "FPVモード。"},
     "%d 件の操作", "この割り当ては固定です。"},
    {{"이륙 또는 착륙", "안정 / FPV", "사진 찍기", "UI 숨기기/표시", "빠르게", "앞으로", "뒤로", "왼쪽", "오른쪽",
      "상승", "하강", "왼쪽 회전", "오른쪽 회전"},
     {"먼저 카메라를 드세요.", "비행 모드를 바꿉니다.", "게임 사진처럼 저장됩니다.", "키보드: 게임의 키.",
      "안정 모드, 누르고 있기.", "FPV: 기수 내리기.", "FPV: 기수 올리기.", "FPV: 왼쪽 롤.", "FPV: 오른쪽 롤.",
      "FPV: 스로틀 증가.", "FPV: 스로틀 감소.", "FPV 모드.", "FPV 모드."},
     "조작 %d개", "이 할당은 고정되어 있습니다."},
    {{"起飛或降落", "穩定 / FPV", "拍照", "隱藏或顯示介面", "快速", "前進", "後退", "向左", "向右", "上升", "下降",
      "向左旋轉", "向右旋轉"},
     {"請先拿出相機。", "切換飛行模式。", "與遊戲照片一樣儲存。", "鍵盤：遊戲的按鍵。", "穩定模式，按住。", "FPV：機頭向下。",
      "FPV：機頭向上。", "FPV：向左滾轉。", "FPV：向右滾轉。", "FPV：加油門。", "FPV：減油門。", "FPV 模式。",
      "FPV 模式。"},
     "%d 項操作", "此按鍵配置為固定。"},
    {{"起飞或降落", "稳定 / FPV", "拍照", "隐藏或显示界面", "快速", "前进", "后退", "向左", "向右", "上升", "下降",
      "向左旋转", "向右旋转"},
     {"请先拿出相机。", "切换飞行模式。", "与游戏照片一样保存。", "键盘：游戏的按键。", "稳定模式，按住。", "FPV：机头向下。",
      "FPV：机头向上。", "FPV：向左滚转。", "FPV：向右滚转。", "FPV：加油门。", "FPV：减油门。", "FPV 模式。",
      "FPV 模式。"},
     "%d 项操作", "此按键配置为固定。"},
};
static_assert(sizeof(kBindLangs) / sizeof(kBindLangs[0]) == sizeof(kLangs) / sizeof(kLangs[0]),
              "kBindLangs : une entree par langue de kLangs");
