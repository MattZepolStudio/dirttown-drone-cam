// Drone Cam - plugin Dirt Town. Copyright (c) 2026 MattZepolStudio. Licence MIT (voir LICENSE).
// Charge par le runtime RaresKeY (version.dll), ABI v1, ou par DirtTownModLoader 2.0.3+.
// Builds Steam 27184849 et 27290801 (adresses ci-dessous : 27184849 ; table kBuilds pour les deux).
//
// Utilisation (detail des commandes : README.md) :
// - Sortir l'appareil photo (outil 8), puis F7 / L3+R3 : le drone decolle ; idem pour le ranger.
// - F3 / View : mode stabilise (drone photo) <-> FPV (acro). H / croix haut : HUD du jeu.
// - P / RB : photo de la vue du drone, enregistree par le jeu comme ses propres photos.
// - Pendant le vol, les touches et boutons du drone sont retires au jeu : le personnage
//   reste immobile. Le drone reste au-dessus du sol.
// - Pendant le vol, le panneau CAMERA du jeu devient DRONE (meme style que les outils).
//
// Adresses (RVA, build 27184849), trouvees par desassemblage de dirttown.exe :
// - Camera de la partie : objet de jeu + 0x34A80, meme format que la camera libre :
//     +0x00 x, +0x08 y, +0x10 z (double) | +0x20 yaw, +0x24 pitch, +0x28 fov, +0x2C roll (float)
// - 0x7C9336 : appel, a chaque image, de la mise a jour de cette camera (0x7A1160).
// - 0x7EAE60 : deplacement de camera libre : CamMove(cam, vel[3], dt).
// - 0xC96270 : hauteur du sol : float GroundHeight(monde, x, z).
// - Panneau d'outil (0x12C6240 / 0x12B8190) :
//     0x134D3B0 traduit un texte ; appele en 0x12C7043 pour le titre "CAMERA".
//     0x12B4E50 ligne a etiquette de couleur (##aim en 0x12BBB3A, ##shot en 0x12BBE73).
//     0x12B4890 ligne a etiquette grise (##zoom en 0x12BBFDE, ##hide en 0x12BC0D6).
//     Touches : vector<{std::string touche; const char* action}> (0x28 octets par touche).
// - Interface ImGui de secours et lecture clavier : reprises du mod ingame-control (RaresKeY).

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <intrin.h>
#include "dt_mod_api.h"     // loader RaresKeY (dt_mod_init)
#include "modloader.h"     // DirtTownModLoader de veilednet, 2.0.3+ (MLBind / HookCall)
#include "lang.h"

namespace {

constexpr char kTag[] = "drone-cam";
constexpr char kVersion[] = "1.4.1";
// --- Adresses du jeu, une table par build (RVA dans dirttown.exe) ---
struct Build {
    const char* id;
    const char* sha256;                 // loader RaresKeY
    uint32_t pe_time, pe_size, pe_sum;  // loader veilednet : en-tete PE
    uint32_t stock_render;
    uint32_t render_sites[4];
    uint32_t async_key_iat;
    uint32_t available, font_size, modal_setup, begin_window, end_window, begin_card, end_card, header;
    uint32_t get_io, set_next_win_pos;
    uint32_t play_cam_update, play_cam_site;
    uint32_t ground;            // hauteur du sol (voir ground_query)
    bool ground_query;          // faux : float(monde, x, z) ; vrai : float(monde, x, z, y, float normale[4])
    uint32_t translate, title_site;     // Translate("CAMERA") du panneau de l'appareil
    uint32_t row_color;                 // ligne a etiquette de couleur (##aim, ##shot)
    uint32_t row_color_sites[2];
    uint32_t row_grey;                  // ligne grise (##zoom, ##hide) ; == row_color : meme signature
    uint32_t row_zoom_site, row_hide_site;
    uint32_t xinput_slot;               // XInputGetState range par SDL
    uint32_t main_ret, photo_folder, photo_name, str_move, free_fn;
    uint32_t off_cam_on;                // pile principale : appareil en main (0 = lu dans la lambda)
    uint32_t off_shoot_ctx;             // pile principale : lambda du declencheur
    uint32_t look_at_site, look_at;
    uint32_t units_begin, local_slot, first_walker, cam_state;
};

constexpr Build kBuilds[] = {
    {"27184849", "7de2c8575898322ab337147cba25dfff372b83295862123b93fe945a0c8ca140",
     0x6B157F54u, 0x27F5000u, 0x1EFAAD3u,
     0x18152F0u, {0x7BF612u, 0x7CB05Au, 0x82FF5Eu, 0x842363u}, 0x27B86E8u,
     0x17E2930u, 0x17DC9F0u, 0x12D8120u, 0x1803750u, 0x1810070u, 0x1306BF0u, 0x1307AC0u, 0x12DDD50u,
     0x17D8D20u, 0x17DC790u,
     0x7A1160u, 0x7C9336u, 0xC96270u, false,
     0x134D3B0u, 0x12C7043u, 0x12B4E50u, {0x12BBB3Au, 0x12BBE73u}, 0x12B4890u, 0x12BBFDEu, 0x12BC0D6u,
     0x27A3350u,
     0x7C933Bu, 0x6494A0u, 0x7ABC60u, 0x796FC0u, 0x1B43BE0u, 0xA3Eu, 0x1880u,
     0x7C959Cu, 0xB8DE0u,
     0x14EE0u, 0x153B4u, 0x14E10u, 0x1688u},
    {"27290801", "669f09a3627b38e7ca06119b6f39a6220142ea0dd7d417cf2765d531291c73e1",
     0x6B1ABB12u, 0x2173000u, 0x1F44D8Du,
     0x178DBF0u, {0x889AE9u, 0x8A7616u, 0x90BA63u, 0x922AD0u}, 0x2134898u,
     0x175B230u, 0x17552F0u, 0x1263590u, 0x177C050u, 0x1788970u, 0x128B780u, 0x128C640u, 0x12680B0u,
     0x1751620u, 0x1755090u,
     0x88A920u, 0x8A2628u, 0xC541A0u, true,
     0x12CBD70u, 0x125C1DFu, 0x12513A0u, {0x1255445u, 0x125571Du}, 0x12513A0u, 0x1255880u, 0x125597Eu,
     0x211D5F0u,
     0x8A262Du, 0x7314C0u, 0x88E780u, 0x87FE40u, 0x1B95CE0u, 0u, 0x1980u,
     0x8A288Au, 0xDF9E0u,
     0x15770u, 0x15C14u, 0x156A0u, 0x18A8u},
};
Build B = kBuilds[0];   // build en cours, choisi au demarrage

constexpr double   kMinClearance     = 1.5;   // metres au-dessus du sol

// Vitesses (m/s)
constexpr float kSpeed     = 8.0f;
constexpr float kFastSpeed = 30.0f;

struct Point { float x, y; };

struct Cam {
    double x, y, z;     // +0x00
    double pad;         // +0x18
    float yaw;          // +0x20
    float pitch;        // +0x24
    float fov;          // +0x28
    float roll;         // +0x2C
};

// std::string du jeu (libstdc++) : pointeur, longueur, tampon local de 16 octets.
struct GameStr {
    char* p;
    uint64_t len;
    char buf[16];
};
// Une touche du panneau : "LMB" + "prendre".
struct Chip {
    GameStr key;
    const char* action;
};
static_assert(sizeof(Chip) == 0x28, "Chip doit faire 0x28 octets");
struct ChipVec {
    Chip* begin;
    Chip* end;
    Chip* cap;
};

using PlayCamUpdateFn = uint64_t (*)(void*, void*, Cam*, void*, float, void*, int);
using GroundHeightFn = float (*)(void*, float, float);
using QueryTerrainFn = float (*)(void*, float, float, float, float*);
using TranslateFn = const char* (*)(const char*);
using RowColorFn = void (*)(void*, const char*, const char*, uint8_t, const char*, uint16_t, ChipVec*);
using RowGreyFn = void (*)(void*, const char*, const char*, const char*, uint16_t, ChipVec*);

const DtHostApi* g_api = nullptr;   // loader RaresKeY
const MLApi* g_ml = nullptr;        // loader veilednet
constexpr char kMlName[] = "drone_cam";   // nom du dossier du mod chez veilednet (mods\drone_cam)
uint8_t* g_base = nullptr;          // dirttown.exe en memoire
HANDLE g_log = INVALID_HANDLE_VALUE;

int16_t (* const* async_key_state)(int32_t);
void (*render_chain[4])();
Point (*available)();
float (*font_size)();
uint32_t (*modal_setup)();
bool (*begin_window)(const char*, bool*, uint32_t);
void (*end_window)();
void (*begin_card)(void*, uint32_t, float, uint8_t, uint8_t);
void (*end_card)(void*);
void (*header)(const char*, float, const char*, uint32_t, float, uint32_t);

GroundHeightFn ground_old = nullptr;      // 27184849
QueryTerrainFn query_terrain = nullptr;   // 27290801 : bilineaire, ecrit aussi la normale

float ground_height(void* world, float x, float z)
{
    if (query_terrain) {
        alignas(16) float normal[4];
        return query_terrain(world, x, z, 0.0f, normal);
    }
    return ground_old(world, x, z);
}
PlayCamUpdateFn play_cam_chain = nullptr;
TranslateFn title_chain = nullptr;
RowColorFn row_color_chain[2] = {};
RowGreyFn row_zoom_chain = nullptr;
RowGreyFn row_hide_chain = nullptr;
RowColorFn row_zoom_color_chain = nullptr;   // 27290801
RowColorFn row_hide_color_chain = nullptr;

bool g_ready = false;
bool g_cam_hooked = false;
bool g_panel_hooked = false;   // panneau de l'appareil photo pris en charge
bool g_deployed = false;       // demande du joueur (F7)
bool g_flying = false;         // le drone a pris sa position de depart
bool g_f7_down = false;
bool g_fpv = false;            // mode de vol actuel : FPV (acro) ou stabilise
bool g_fpv_request = false;    // mode demande (F3 / bouton View)
bool g_mode_down = false;
int g_hud_toggles = 0;          // appuis sur H pendant le vol (pair = HUD comme au decollage)
int g_hud_restore = 0;          // 2 = envoyer H enfonce, 1 = envoyer H relache
double g_dx = 0, g_dy = 0, g_dz = 0;   // position du drone
double g_ground = 0;                    // hauteur du sol sous le drone
Cam g_last_cam{};                       // derniere camera vue (pour l'affichage)
uint32_t g_cam_calls = 0;
ULONGLONG g_cam_panel_tick = 0;         // dernier affichage du panneau CAMERA
LARGE_INTEGER g_freq{}, g_prev{};

void Log(uint32_t level, const char* fmt, ...)
{
    char buf[512];
    va_list args;
    va_start(args, fmt);
    _vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, args);
    va_end(args);
    if (g_api && g_api->log) g_api->log(level, kTag, buf);
    else if (g_ml) g_ml->Log(kMlName, "%s", buf);
    if (g_log != INVALID_HANDLE_VALUE) {
        static const char* lv[] = {"INFO ", "WARN ", "ERROR"};
        char line[600];
        SYSTEMTIME t; GetLocalTime(&t);
        int n = _snprintf_s(line, sizeof(line), _TRUNCATE, "%02d:%02d:%02d [%s] %s\r\n",
                            t.wHour, t.wMinute, t.wSecond, lv[level < 3 ? level : 0], buf);
        DWORD w;
        if (n > 0) WriteFile(g_log, line, (DWORD)n, &w, nullptr);
    }
}

void OpenOwnLog(const char* mod_dir)
{
    if (!mod_dir) return;
    char path[MAX_PATH];
    _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\drone_cam.log", mod_dir);
    g_log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                        FILE_ATTRIBUTE_NORMAL, nullptr);
}

template<typename T>
T Resolve(uint32_t rva) { return reinterpret_cast<T>(g_base + rva); }

// Accroche d'un appel E8 du jeu, par le loader present (les deux verifient les octets).
bool HostHook(uint32_t site, uint32_t target, void* fn, void** orig)
{
    if (g_api) return g_api->hook_call(site, target, fn, orig) == DT_MOD_OK;
    if (g_ml) return g_ml->HookCall(kMlName, site, target, fn, orig) != 0;
    return false;
}

template<typename T>
bool Hook(uint32_t site, uint32_t target, T replacement, T* chain, const char* what)
{
    const bool ok = HostHook(site, target, reinterpret_cast<void*>(replacement), reinterpret_cast<void**>(chain));
    Log(ok ? DT_LOG_INFO : DT_LOG_ERROR, "accroche %s (%06X) : %s", what, site, ok ? "ok" : "refusee");
    return ok;
}

// --- Langue ---
// Le jeu range ses reglages dans %APPDATA%\Dirt Town\<compte Steam>\settings.machine.toml
// avec une ligne : language = "fr". On prend le fichier modifie le plus recemment
// (plusieurs comptes Steam possibles sur le meme PC).
const LangText* g_lang = &kLangs[0];
char g_lang_code[16] = "";

void LoadGameLanguage()
{
    wchar_t base[MAX_PATH];
    DWORD len = GetEnvironmentVariableW(L"APPDATA", base, MAX_PATH);
    if (len == 0 || len >= MAX_PATH - 40) return;
    wcscat_s(base, L"\\Dirt Town\\");

    wchar_t pattern[MAX_PATH];
    _snwprintf_s(pattern, MAX_PATH, _TRUNCATE, L"%s*", base);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    wchar_t best[MAX_PATH] = L"";
    FILETIME best_time{};
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
        wchar_t path[MAX_PATH];
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s%s\\settings.machine.toml", base, fd.cFileName);
        WIN32_FILE_ATTRIBUTE_DATA a;
        if (GetFileAttributesExW(path, GetFileExInfoStandard, &a) &&
            CompareFileTime(&a.ftLastWriteTime, &best_time) > 0) {
            best_time = a.ftLastWriteTime;
            wcscpy_s(best, path);
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    if (!best[0]) return;

    HANDLE f = CreateFileW(best, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    char buf[4096];
    DWORD got = 0;
    ReadFile(f, buf, sizeof(buf) - 1, &got, nullptr);
    CloseHandle(f);
    buf[got] = 0;

    // Cherche : language = "xx" en debut de ligne
    for (char* p = buf; (p = strstr(p, "language")) != nullptr; p += 8) {
        if (p != buf && p[-1] != '\n') continue;
        char* q = p + 8;
        while (*q == ' ' || *q == '\t') ++q;
        if (*q++ != '=') continue;
        while (*q == ' ' || *q == '\t') ++q;
        if (*q != '"' && *q != '\'') continue;
        const char quote = *q++;
        size_t n = 0;
        while (q[n] && q[n] != quote && n < sizeof(g_lang_code) - 1) ++n;
        char code[sizeof(g_lang_code)];
        memcpy(code, q, n);
        code[n] = 0;
        g_lang = FindLang(code);
        if (strcmp(code, g_lang_code) != 0) {
            strcpy_s(g_lang_code, code);
            Log(DT_LOG_INFO, "langue du jeu : \"%s\" -> panneau en \"%s\"", code, g_lang->code);
        }
        return;
    }
}

bool Key(int vk) { return ((*async_key_state)(vk) & 0x8000) != 0; }

// L'appareil photo est en main si son panneau a ete dessine il y a moins d'une demi-seconde.
bool CameraToolHeld() { return GetTickCount64() - g_cam_panel_tick < 500; }

// --- Touches du panneau ---
// key doit rester valable pendant l'affichage (texte fixe ou tampon static) :
// au-dela de 15 octets, la chaine pointe directement dessus (comme un std::string long).
void SetChip(Chip& c, const char* key, const char* action)
{
    const size_t n = strlen(key);
    if (n <= 15) {
        memcpy(c.key.buf, key, n + 1);
        c.key.p = c.key.buf;
    } else {
        c.key.p = const_cast<char*>(key);
        const uint64_t cap = n;
        memcpy(c.key.buf, &cap, sizeof(cap));   // libstdc++ : capacite a la place du tampon
    }
    c.key.len = n;
    c.action = action;
}

// --- Clavier : memes touches physiques que le personnage ---
// Positions physiques (codes de balayage) : W A S D en QWERTY = Z Q S D en AZERTY.
// Espace monte, Ctrl gauche descend. Pendant le vol, ces touches sont retirees des
// messages de la fenetre du jeu (SDL lit WM_KEYDOWN) : le personnage ne bouge pas.
constexpr UINT kScFwd = 0x11, kScLeft = 0x1E, kScBack = 0x1F, kScRight = 0x20;
constexpr UINT kScUp = 0x39, kScDown = 0x1D;
constexpr UINT kScYawL = 0x10, kScYawR = 0x12;   // FPV : A/E en AZERTY, Q/E en QWERTY
constexpr UINT kScPhoto = 0x19;                  // P (meme place en AZERTY et QWERTY)
constexpr UINT kBlockedSc[] = {kScFwd, kScLeft, kScBack, kScRight, kScUp, kScDown, kScYawL, kScYawR, kScPhoto};

bool KeySc(UINT sc) { return Key(int(MapVirtualKeyW(sc, MAPVK_VSC_TO_VK))); }

HWND g_game_wnd = nullptr;
WNDPROC g_wndproc_orig = nullptr;

bool IsBlockedKey(LPARAM lp)
{
    const UINT sc = UINT(lp >> 16) & 0xFF;
    const bool extended = (lp >> 24) & 1;
    if (extended) return false;   // Ctrl droit, fleches... restent au jeu
    for (UINT b : kBlockedSc) if (sc == b) return true;
    return false;
}

LRESULT CALLBACK GameWndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    if (g_deployed && msg == WM_KEYDOWN && wp == 'H' && !(lp & (LPARAM(1) << 30)))
        ++g_hud_toggles;   // H au clavier pendant le vol
    if (g_deployed && (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) && IsBlockedKey(lp))
        return 0;   // le relachement (WM_KEYUP) passe toujours : aucune touche bloquee enfoncee
    return CallWindowProcW(g_wndproc_orig, h, msg, wp, lp);
}

BOOL CALLBACK FindGameWnd(HWND h, LPARAM out)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    wchar_t cls[32];
    if (pid == GetCurrentProcessId() && GetClassNameW(h, cls, 32) && wcscmp(cls, L"SDL_app") == 0 &&
        IsWindowVisible(h)) {
        *reinterpret_cast<HWND*>(out) = h;
        return FALSE;
    }
    return TRUE;
}

void InstallKeyFilter()
{
    if (g_game_wnd) return;
    HWND h = nullptr;
    EnumWindows(&FindGameWnd, reinterpret_cast<LPARAM>(&h));
    if (!h) return;
    g_game_wnd = h;
    g_wndproc_orig = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(h, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&GameWndProc)));
    Log(DT_LOG_INFO, "clavier : filtre des touches de deplacement installe");
}

// Envoie une touche au jeu comme si elle venait du clavier.
void SendGameKey(UINT vk, bool down)
{
    if (!g_game_wnd || !g_wndproc_orig) return;
    const UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    LPARAM lp = LPARAM(1) | (LPARAM(sc) << 16);
    if (!down) lp |= (LPARAM(1) << 30) | (LPARAM(1) << 31);
    CallWindowProcW(g_wndproc_orig, g_game_wnd, down ? WM_KEYDOWN : WM_KEYUP, vk, lp);
}
bool g_hud_down = false;

// Au decollage : le jeu voit relacher les touches deja enfoncees (sinon le personnage
// continuerait de marcher).
void ReleaseBlockedKeys()
{
    if (!g_game_wnd || !g_wndproc_orig) return;
    for (UINT sc : kBlockedSc) {
        if (!KeySc(sc)) continue;
        const WPARAM vk = MapVirtualKeyW(sc, MAPVK_VSC_TO_VK);
        const LPARAM lp = LPARAM(1) | (LPARAM(sc) << 16) | (LPARAM(1) << 30) | (LPARAM(1) << 31);
        CallWindowProcW(g_wndproc_orig, g_game_wnd, WM_KEYUP, vk, lp);
    }
}

// Noms des touches selon la disposition du clavier : "ZQSD" ou "WASD", "Espace/Ctrl"...
char g_key_move[8] = "WASD";
char g_key_yaw[8] = "Q/E";
char g_key_updown[64] = "Ctrl/Space";

void KeyName(UINT sc, char* out, int size)
{
    wchar_t w[32];
    if (!GetKeyNameTextW(LONG(sc << 16), w, 32)) w[0] = 0;
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, size, nullptr, nullptr)) out[0] = 0;
}

void UpdateKeyNames()
{
    const UINT move[4] = {kScFwd, kScLeft, kScBack, kScRight};
    for (int i = 0; i < 4; ++i) {
        const UINT ch = MapVirtualKeyW(MapVirtualKeyW(move[i], MAPVK_VSC_TO_VK), MAPVK_VK_TO_CHAR) & 0x7FFF;
        g_key_move[i] = (ch > 32 && ch < 127) ? char(ch) : "WASD"[i];
    }
    g_key_move[4] = 0;
    const UINT yl = MapVirtualKeyW(MapVirtualKeyW(kScYawL, MAPVK_VSC_TO_VK), MAPVK_VK_TO_CHAR) & 0x7FFF;
    const UINT yr = MapVirtualKeyW(MapVirtualKeyW(kScYawR, MAPVK_VSC_TO_VK), MAPVK_VK_TO_CHAR) & 0x7FFF;
    g_key_yaw[0] = (yl > 32 && yl < 127) ? char(yl) : 'Q';
    g_key_yaw[1] = '/';
    g_key_yaw[2] = (yr > 32 && yr < 127) ? char(yr) : 'E';
    g_key_yaw[3] = 0;
    char down[24], up[24];
    KeyName(kScDown, down, sizeof(down));
    KeyName(kScUp, up, sizeof(up));
    _snprintf_s(g_key_updown, sizeof(g_key_updown), _TRUNCATE, "%s/%s",
                down[0] ? down : "Ctrl", up[0] ? up : "Space");
}

struct ChipList {
    Chip items[6];
    ChipVec vec;
    void Set(size_t count) { vec.begin = items; vec.end = items + count; vec.cap = items + count; }
};

// --- Manette Xbox (XInput) ---
// SDL (dans le jeu) charge XInputGetState depuis XInput1_4.dll et range son adresse
// dans une variable globale (0x27A3350, cf. 0x1646EF3). On remplace cette adresse par
// PadGetState : on garde l'etat reel de la manette pour le drone, et pendant le vol
// on renvoie au jeu un joystick gauche au neutre et sans les boutons du drone,
// pour que le personnage ne bouge pas.
struct PadState {               // = XINPUT_STATE (les 16 premiers octets suffisent)
    DWORD packet;
    WORD buttons;
    BYTE lt, rt;
    SHORT lx, ly, rx, ry;
};
constexpr WORD kPadUp    = 0x0001;   // croix haut
constexpr WORD kPadDown  = 0x0002;   // croix bas
constexpr WORD kPadL3    = 0x0040;   // clic joystick gauche
constexpr WORD kPadR3    = 0x0080;   // clic joystick droit
constexpr WORD kPadB     = 0x2000;   // B : rangerait l'appareil photo (et le panneau DRONE)
constexpr WORD kPadY     = 0x8000;   // Y : change d'outil
constexpr WORD kPadLeft  = 0x0004;   // croix gauche/droite : changent d'outil
constexpr WORD kPadRight = 0x0008;
constexpr WORD kPadView  = 0x0020;   // View : change le mode de vol
constexpr WORD kPadA     = 0x1000;   // A : saut du personnage
constexpr WORD kPadLB    = 0x0100;   // LB/RB : changent d'outil ; RB = photo du drone
constexpr WORD kPadRB    = 0x0200;
constexpr WORD kPadDroneButtons = kPadL3 | kPadR3 | kPadA | kPadB | kPadY | kPadLeft | kPadRight | kPadView | kPadUp |
                                  kPadLB | kPadRB;
constexpr float kStickDeadZone = 0.20f;

using XInputGetStateFn = DWORD (WINAPI*)(DWORD, PadState*);
XInputGetStateFn g_xinput_orig = nullptr;
XInputGetStateFn* g_xinput_slot = nullptr;
PadState g_pad{};               // dernier etat reel (premiere manette connectee)
volatile LONG g_pad_ok = 0;
volatile LONG g_pad_index = -1;
ULONGLONG g_pad_last_use = 0;   // derniere utilisation de la manette (pour les touches affichees)

DWORD WINAPI PadGetState(DWORD index, PadState* s)
{
    const DWORD r = g_xinput_orig ? g_xinput_orig(index, s) : ERROR_DEVICE_NOT_CONNECTED;
    if (r != ERROR_SUCCESS || !s) return r;
    // On suit la premiere manette qui repond (index 0 a 3).
    if (g_pad_index < 0) g_pad_index = LONG(index);
    if (LONG(index) == g_pad_index) {
        g_pad = *s;
        g_pad_ok = 1;
        const bool moved = s->lx > 8000 || s->lx < -8000 || s->ly > 8000 || s->ly < -8000 ||
                           s->rx > 8000 || s->rx < -8000 || s->ry > 8000 || s->ry < -8000 ||
                           s->buttons != 0 || s->lt > 40 || s->rt > 40;
        if (moved) g_pad_last_use = GetTickCount64();
    }
    if (g_flying) {
        s->lx = 0;
        s->ly = 0;
        s->lt = 0;   // gachettes = descendre/monter du drone
        s->rt = 0;
        if (g_fpv) { s->rx = 0; s->ry = 0; }   // FPV : le joystick droit pilote le drone
        s->buttons &= ~kPadDroneButtons;
        s->packet ^= 0x80000000u;   // SDL ignore un paquet inchange : on le marque comme nouveau
    }
    return r;
}

// --- Appareil photo du jeu (lecture seule) ---
// Joueur local, comme 0xCAE950 (27184849) : vec [monde+units_begin, +8], indice [monde+local_slot] + [monde+first_walker].
void* g_world = nullptr;   // memorise par PlayCamHook

uint8_t* LocalPlayer(void* world)
{
    if (!world) return nullptr;
    auto* w = static_cast<uint8_t*>(world);
    __try {
        uint8_t** begin = *reinterpret_cast<uint8_t***>(w + B.units_begin);
        uint8_t** end = *reinterpret_cast<uint8_t***>(w + B.units_begin + 8);
        if (!begin || end <= begin) return nullptr;
        const int64_t i = int64_t(*reinterpret_cast<int32_t*>(w + B.local_slot)) + *reinterpret_cast<int64_t*>(w + B.first_walker);
        if (i < 0 || i >= end - begin) return nullptr;
        return begin[i];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

int CameraState(void* world)   // 0 range .. 4 leve .. 7 declenchement ; -1 inconnu
{
    uint8_t* p = LocalPlayer(world);
    if (!p) return -1;
    __try {
        const int s = *reinterpret_cast<int32_t*>(p + B.cam_state);
        return (s >= 0 && s <= 7) ? s : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -1;
    }
}

// --- Photo depuis le drone (RB / P) ---
// La boucle principale du jeu (0x7C18B0) garde l'appareil photo dans sa pile :
//   rsp+0xA3E  appareil en main ;
//   rsp+0x1880 lambda du declencheur 0x7AD4E0 (A / clic gauche, appelee en 0x7B334A et 0x7D31E0).
// PlayCamHook est appele par cette boucle (0x7C9336) : on retrouve sa pile par l'adresse de retour.
// Le declencheur prepare le fichier (0x6494A0 dossier, 0x7ABC60 nom, 0x796FC0 range le chemin dans
// l[3]) puis anime l'appareil (Shutter). On ne fait que la premiere partie : le jeu enregistre l'image
// affichee, sans lever l'appareil ni animer le personnage, et sans l'effet de declencheur.
uint8_t* g_main_rsp = nullptr;   // pile de la boucle principale (validee a chaque image)
const uint8_t* g_cam_on = nullptr;   // octet "appareil en main", capture [0] de la lambda
bool g_photo_request = false;
bool g_photo_down = false;
ULONGLONG g_photo_flash = 0;

// La lambda du declencheur capture {&rsp+0xA3E, monde} : verification de la pile trouvee.
bool CheckMainFrame(uint8_t* rsp, void* world)
{
    __try {
        auto** l = reinterpret_cast<void***>(rsp + B.off_shoot_ctx);
        void** cap = l[2];
        if (!cap || cap[1] != world) return false;
        auto* c0 = static_cast<uint8_t*>(cap[0]);
        if (B.off_cam_on ? c0 != rsp + B.off_cam_on : (c0 < rsp || c0 >= rsp + B.off_shoot_ctx)) return false;
        g_cam_on = c0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

uint8_t* FindMainFrame(void** ret_slot, void* world)
{
    void* const want = g_base + B.main_ret;
    // Les relais des loaders et d'autres mods (Grade Control) peuvent etre entre le jeu et nous.
    __try {
        for (int i = 0; i < 2048; ++i)
            if (ret_slot[i] == want) {
                auto* rsp = reinterpret_cast<uint8_t*>(ret_slot + i + 1);
                if (CheckMainFrame(rsp, world)) return rsp;
            }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return nullptr;
}

// Appareil leve a la main en vol (clic droit) : juste apres PlayCamHook, la boucle (0x7C93C8) ramene
// la camera sur l'oeil du personnage, puis l'oriente avec LookAt(cam, cible) en 0x7C959C (0xB8DE0).
// Pendant le vol, on remet a la place la position et l'orientation du drone (le zoom du jeu reste).
using LookAtFn = void (*)(Cam*, const double*);
LookAtFn look_at_chain = nullptr;

void LookAtHook(Cam* cam, const double* target)
{
    if (!g_flying || !cam) {
        look_at_chain(cam, target);
        return;
    }
    cam->x = g_dx; cam->y = g_dy; cam->z = g_dz;
    cam->yaw = g_last_cam.yaw;
    cam->pitch = g_last_cam.pitch;
    cam->roll = g_last_cam.roll;
    // Point vise (cam+0x80, ecrit par la boucle juste avant) : devant le drone.
    auto* aim = reinterpret_cast<double*>(reinterpret_cast<uint8_t*>(cam) + 0x80);
    const float sy = sinf(cam->yaw), cy = cosf(cam->yaw), sp = sinf(cam->pitch), cp = cosf(cam->pitch);
    aim[0] = g_dx + sy * cp;
    aim[1] = g_dy + sp;
    aim[2] = g_dz - cy * cp;
}

// Chemin de la prochaine photo, comme le declencheur 0x7AD4E0 (branche "photo").
bool QueueStill(void** l)
{
    __try {
        const auto* pending = static_cast<const GameStr*>(l[3]);
        if (pending->len != 0 || *static_cast<const uint8_t*>(l[4]) != 0) return false;   // photo en cours
        const void* folder = reinterpret_cast<const void* (*)()>(g_base + B.photo_folder)();
        GameStr s{};
        reinterpret_cast<void (*)(GameStr*, void*, const void*)>(g_base + B.photo_name)(&s, l[6], folder);
        reinterpret_cast<void (*)(void*, GameStr*)>(g_base + B.str_move)(l[3], &s);
        if (s.p != s.buf) {
            uint64_t cap;
            memcpy(&cap, s.buf, sizeof(cap));
            reinterpret_cast<void (*)(void*, uint64_t)>(g_base + B.free_fn)(s.p, cap + 1);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Une fois par image, depuis PlayCamHook (fil principal, dans la boucle du jeu).
// Photo pas encore capturee : le chemin en attente (l[3]) n'est pas encore vide.
bool PhotoPending(void** l)
{
    __try {
        return static_cast<const GameStr*>(l[3])->len != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

int g_photo_wait = 0;   // > 0 : notification a montrer une fois la capture faite

void PhotoStep()
{
    uint8_t* rsp = g_main_rsp;
    // La notification attend la capture, puis 3 images de plus : elle ne doit pas etre sur la photo.
    if (g_photo_wait > 0 && rsp) {
        if (PhotoPending(reinterpret_cast<void**>(rsp + B.off_shoot_ctx))) {
            g_photo_wait = 4;
        } else if (--g_photo_wait == 0) {
            g_photo_flash = GetTickCount64();
        }
    }
    if (!g_photo_request) return;
    g_photo_request = false;
    if (!rsp || !g_cam_on || !*g_cam_on) {
        Log(DT_LOG_WARN, "photo impossible : appareil photo du jeu introuvable");
        return;
    }
    if (QueueStill(reinterpret_cast<void**>(rsp + B.off_shoot_ctx))) {
        g_photo_flash = 0;   // une notification encore affichee ne doit pas etre capturee
        g_photo_wait = 4;
        Log(DT_LOG_INFO, "photo prise depuis le drone");
    } else {
        Log(DT_LOG_WARN, "photo refusee (une autre photo est en cours ?)");
    }
}

// SDL peut (re)charger XInput a tout moment : on verifie a chaque image.
void InstallPadHook()
{
    if (!g_xinput_slot) return;
    XInputGetStateFn cur = *g_xinput_slot;
    if (!cur || cur == &PadGetState) return;
    g_xinput_orig = cur;
    InterlockedExchangePointer(reinterpret_cast<void* volatile*>(g_xinput_slot),
                               reinterpret_cast<void*>(&PadGetState));
    Log(DT_LOG_INFO, "manette : lecture XInput accrochee");
}

float TriggerAxis(BYTE v)
{
    constexpr int kDead = 30;   // = XINPUT_GAMEPAD_TRIGGER_THRESHOLD
    return v <= kDead ? 0.0f : float(v - kDead) / float(255 - kDead);
}

bool PadInUse() { return g_pad_ok && GetTickCount64() - g_pad_last_use < 5000; }

float StickAxis(SHORT v)
{
    float f = v / 32767.0f;
    if (f > 1) f = 1;
    if (f < -1) f = -1;
    if (f > -kStickDeadZone && f < kStickDeadZone) return 0;
    // Zone morte retiree : la vitesse repart de 0 au bord de la zone.
    return (f > 0 ? f - kStickDeadZone : f + kStickDeadZone) / (1 - kStickDeadZone);
}

// --- Physique du drone ---
// Repere du jeu : y vers le haut. Camera (cf. CamMove 0x7EAE60, angles en radians) :
//   avant  = (sin lacet * cos tangage, sin tangage, -cos lacet * cos tangage)
//   droite = cos roulis * R0 + sin roulis * U0,  R0 = (cos lacet, 0, sin lacet),
//            U0 = (-sin lacet * sin tangage, cos tangage, cos lacet * sin tangage)
struct V3 { float x, y, z; };
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Len(V3 a) { return sqrtf(Dot(a, a)); }
V3 Norm(V3 a) { const float l = Len(a); return l > 1e-6f ? a * (1.0f / l) : a; }
float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
constexpr float kG = 9.81f;
constexpr float kDeg = 0.017453293f;

V3 g_vel{};          // vitesse (m/s, monde)
V3 g_tilt{};         // stabilise : acceleration horizontale produite par l'inclinaison
V3 g_integ{};        // stabilise : correction integrale (tient la position face au vent)
float g_time = 0;    // pour le vent
V3 g_bf{0, 0, -1}, g_br{1, 0, 0}, g_bu{0, 1, 0};   // FPV : axes du drone (avant, droite, haut)
float g_throttle = 0;          // FPV : gaz appliques (0..1)
float g_kb_throttle = 0;       // FPV : niveau des gaz au clavier
bool g_kb_last = true;         // FPV : dernier appareil utilise pour les gaz = clavier
float g_kpitch = 0, g_kroll = 0, g_kyaw = 0;   // FPV : touches lissees
bool g_crashed = false;
bool g_fast = false;           // mode rapide tenu (pour le panneau)

// Vent : rafales lentes de 0 a ~2,5 m/s.
V3 Wind(float t)
{
    return {1.2f * sinf(0.13f * t) + 0.8f * sinf(0.37f * t + 1.0f), 0,
            1.0f * sinf(0.11f * t + 2.0f) + 0.6f * sinf(0.29f * t)};
}

struct DroneInput {
    float fwd, side, up;        // stabilise : -1..1
    bool fast;
    float pitch, roll, yaw;     // FPV : -1..1 (pitch > 0 = nez vers le bas)
    float throttle;             // FPV : 0..1
};

float KeyAxis(float& state, bool pos, bool neg, float dt)
{
    // Touche lissee : 0 -> 1 en 0,15 s, comme un manche qu'on pousse.
    const float target = float(pos) - float(neg);
    const float k = dt * 7.0f;
    state += Clamp(target - state, -k, k);
    return state;
}

DroneInput ReadInput(float dt)
{
    DroneInput in{};
    const PadState pad = g_pad_ok ? g_pad : PadState{};
    const bool kf = KeySc(kScFwd), kb = KeySc(kScBack), kr = KeySc(kScRight), kl = KeySc(kScLeft);
    const bool ku = KeySc(kScUp), kd = Key(VK_LCONTROL);
    in.fast = Key(VK_SHIFT) || (pad.buttons & kPadL3);
    g_fast = in.fast;
    // Stabilise : joystick gauche / touches de marche, RT-LT / Espace-Ctrl.
    in.fwd = Clamp(float(kf) - float(kb) + StickAxis(pad.ly), -1, 1);
    in.side = Clamp(float(kr) - float(kl) + StickAxis(pad.lx), -1, 1);
    in.up = Clamp(float(ku) - float(kd) + TriggerAxis(pad.rt) - TriggerAxis(pad.lt), -1, 1);
    // FPV : joystick droit = tangage/roulis, joystick gauche X = lacet, RT = gaz.
    //       Clavier : Z/S tangage, Q/D roulis, A/E lacet, Espace/Ctrl = gaz +/-.
    const float kp = KeyAxis(g_kpitch, kf, kb, dt);
    const float kr2 = KeyAxis(g_kroll, kr, kl, dt);
    const float ky = KeyAxis(g_kyaw, KeySc(kScYawR), KeySc(kScYawL), dt);
    in.pitch = Clamp(kp + StickAxis(pad.ry), -1, 1);
    in.roll = Clamp(kr2 + StickAxis(pad.rx), -1, 1);
    in.yaw = Clamp(ky + StickAxis(pad.lx), -1, 1);
    if (ku || kd) {
        g_kb_last = true;
        g_kb_throttle = Clamp(g_kb_throttle + (float(ku) - float(kd)) * 0.6f * dt, 0, 1);
    }
    const float rt = TriggerAxis(pad.rt);
    if (rt > 0) g_kb_last = false;
    in.throttle = g_kb_last ? g_kb_throttle : rt;
    return in;
}

// Mode stabilise (drone photo) : la consigne est une vitesse ; le drone s'incline
// pour accelerer (inclinaison max 28 deg, 35 en rapide), avec un temps de reponse,
// la trainee de l'air et le vent. Une correction integrale le ramene face au vent.
constexpr float kStabDrag = 0.25f;
void StabStep(float h, const DroneInput& in, float yaw, float ground)
{
    const float sy = sinf(yaw), cy = cosf(yaw);
    const V3 fwd{sy, 0, -cy}, right{cy, 0, sy};
    const float vmax = in.fast ? 18.0f : 8.0f;
    const V3 vh{g_vel.x, 0, g_vel.z};
    const V3 err = fwd * (in.fwd * vmax) + right * (in.side * vmax) - vh;
    g_integ = g_integ + err * (0.6f * h);
    const float il = Len(g_integ);
    if (il > 3.0f) g_integ = g_integ * (3.0f / il);
    V3 acmd = err * 2.2f + g_integ + vh * kStabDrag;
    const float amax = kG * tanf((in.fast ? 35.0f : 28.0f) * kDeg);
    const float al = Len(acmd);
    if (al > amax) acmd = acmd * (amax / al);
    g_tilt = g_tilt + (acmd - g_tilt) * (1.0f - expf(-h / 0.18f));   // le drone met du temps a s'incliner
    const V3 a = g_tilt - (vh - Wind(g_time)) * kStabDrag;
    g_vel.x += a.x * h;
    g_vel.z += a.z * h;
    const float vzt = in.up * (in.up > 0 ? (in.fast ? 6.0f : 4.0f) : (in.fast ? 5.0f : 3.0f));
    g_vel.y += Clamp(3.5f * (vzt - g_vel.y), -6.0f, 6.0f) * h;
    g_dx += g_vel.x * h; g_dy += g_vel.y * h; g_dz += g_vel.z * h;
    if (g_dy < ground + kMinClearance) {   // jamais sous le sol
        g_dy = ground + kMinClearance;
        if (g_vel.y < 0) g_vel.y = 0;
    }
}

// Mode FPV (acro) : la poussee suit l'axe haut du drone, le pilote commande les
// vitesses de rotation. Poussee max 3,2 g (vol stationnaire vers 31 % des gaz).
constexpr float kFpvThrust = 3.2f * kG;
constexpr float kFpvUptilt = 20.0f * kDeg;   // camera inclinee vers le haut, comme un vrai FPV
constexpr float kFpvClearance = 0.4f;

void FpvReset(float yaw)
{
    const float sy = sinf(yaw), cy = cosf(yaw);
    g_bf = {sy, 0, -cy};
    g_br = {cy, 0, sy};
    g_bu = {0, 1, 0};
    g_kb_throttle = g_throttle = 1.0f / 3.2f;   // demarre en vol stationnaire
    g_kb_last = true;
    g_kpitch = g_kroll = g_kyaw = 0;
    g_crashed = false;
}

V3 Rotate(V3 v, V3 axis, float ang)   // Rodrigues, axe unitaire
{
    const float c = cosf(ang), s = sinf(ang);
    return v * c + Cross(axis, v) * s + axis * (Dot(axis, v) * (1 - c));
}

float Rate(float x, float max_deg) { return x * (0.35f + 0.65f * x * x) * max_deg * kDeg; }

void FpvStep(float h, const DroneInput& in, float ground)
{
    // Rotation : nez en bas = rotation negative autour de droite, roulis a droite =
    // positive autour de l'avant, lacet a droite = negative autour du haut.
    const V3 w = g_br * -Rate(in.pitch, 550) + g_bf * Rate(in.roll, 550) + g_bu * -Rate(in.yaw, 350);
    const float wl = Len(w);
    if (wl > 1e-5f) {
        const V3 axis = w * (1.0f / wl);
        g_bf = Rotate(g_bf, axis, wl * h);
        g_br = Rotate(g_br, axis, wl * h);
    }
    g_bf = Norm(g_bf);
    g_br = Norm(g_br - g_bf * Dot(g_br, g_bf));
    g_bu = Cross(g_br, g_bf);
    // Les moteurs ne changent pas de regime instantanement.
    g_throttle += (in.throttle - g_throttle) * (1.0f - expf(-h / 0.05f));
    const V3 air = g_vel - Wind(g_time);
    const float drag = 0.05f + 0.035f * Len(air);   // trainee lineaire + quadratique
    const V3 a = g_bu * (g_throttle * kFpvThrust) - V3{0, kG, 0} - air * drag;
    g_vel = g_vel + a * h;
    g_dx += g_vel.x * h; g_dy += g_vel.y * h; g_dz += g_vel.z * h;
    if (g_dy < ground + kFpvClearance) {
        g_dy = ground + kFpvClearance;
        const float impact = -g_vel.y;
        if (impact > 7.0f || Len(g_vel) > 14.0f) {   // crash : le drone est remis a plat, a l'arret
            if (!g_crashed) Log(DT_LOG_INFO, "FPV : crash a %.1f m/s", Len(g_vel));
            g_crashed = true;
            g_vel = {};
            const float yaw = atan2f(g_bf.x, -g_bf.z);
            const V3 keep_fwd = Norm(V3{g_bf.x, 0, g_bf.z});
            FpvReset(Len(keep_fwd) > 0.1f ? atan2f(keep_fwd.x, -keep_fwd.z) : yaw);
            g_kb_throttle = 0;
            g_crashed = true;
        } else {                                     // pose : frottement au sol
            if (g_vel.y < 0) g_vel.y = 0;
            const float f = expf(-6.0f * h);
            g_vel.x *= f; g_vel.z *= f;
            if (g_bu.y < 0.5f) FpvReset(atan2f(g_bf.x, -g_bf.z));
        }
    } else if (g_throttle > 0.05f) {
        g_crashed = false;
    }
}

// Orientation du drone -> angles de la camera du jeu.
void FpvCamera(Cam* cam)
{
    const V3 cf = g_bf * cosf(kFpvUptilt) + g_bu * sinf(kFpvUptilt);
    const float yaw = atan2f(cf.x, -cf.z);
    const float pitch = asinf(Clamp(cf.y, -1, 1));
    const float sy = sinf(yaw), cy = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch);
    const V3 r0{cy, 0, sy}, u0{-sy * sp, cp, cy * sp};
    cam->yaw = yaw;
    cam->pitch = pitch;
    cam->roll = atan2f(Dot(g_br, u0), Dot(g_br, r0));
}

// --- Camera de la partie ---
uint64_t PlayCamHook(void* world, void* input, Cam* cam, void* a4, float a5, void* a6, int a7)
{
    const uint64_t r = play_cam_chain(world, input, cam, a4, a5, a6, a7);
    g_world = world;
    g_main_rsp = FindMainFrame(static_cast<void**>(_AddressOfReturnAddress()), world);
    if (!cam) return r;
    ++g_cam_calls;

    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    float dt = g_prev.QuadPart ? float(double(now.QuadPart - g_prev.QuadPart) / double(g_freq.QuadPart)) : 0.0f;
    g_prev = now;
    if (dt > 0.1f) dt = 0.1f;   // pause, chargement...

    if (g_deployed && !g_flying) {
        g_dx = cam->x; g_dy = cam->y + 3.0; g_dz = cam->z;   // decollage : 3 m au-dessus de la vue
        g_flying = true;
        g_vel = {};
        g_tilt = {};
        g_integ = {};
        if (g_fpv) FpvReset(cam->yaw);
        Log(DT_LOG_INFO, "decollage depuis (%.1f, %.1f, %.1f), mode %s", cam->x, cam->y, cam->z,
            g_fpv ? "FPV" : "stabilise");
    } else if (!g_deployed && g_flying) {
        g_flying = false;
        cam->roll = 0;
        Log(DT_LOG_INFO, "drone range a (%.1f, %.1f, %.1f)", g_dx, g_dy, g_dz);
    }
    if (g_flying) {
        // Changement de mode demande (F3 / View) : on garde la vitesse.
        if (g_fpv_request != g_fpv) {
            g_fpv = g_fpv_request;
            if (g_fpv) {
                FpvReset(cam->yaw);
            } else {
                g_tilt = {};
                g_integ = {};
            }
            Log(DT_LOG_INFO, "mode %s", g_fpv ? "FPV" : "stabilise");
        }
        const DroneInput in = ReadInput(dt);
        g_ground = ground_height(world, float(g_dx), float(g_dz));
        // Pas de calcul fixes (1/240 s) : vol stable quel que soit le nombre d'images.
        const int steps = dt > 0 ? int(ceilf(dt * 240.0f)) : 0;
        const float h = steps ? dt / float(steps) : 0;
        for (int i = 0; i < steps; ++i) {
            g_time += h;
            if (g_fpv) FpvStep(h, in, float(g_ground));
            else StabStep(h, in, cam->yaw, float(g_ground));
        }
        cam->x = g_dx; cam->y = g_dy; cam->z = g_dz;
        if (g_fpv) {
            FpvCamera(cam);
        } else {
            // Nacelle stabilisee : l'horizon reste presque droit, un leger roulis suit le drone.
            const float sy = sinf(cam->yaw), cy = cosf(cam->yaw);
            const float side = g_tilt.x * cy + g_tilt.z * sy;   // acceleration vers la droite
            cam->roll = -0.12f * atanf(side / kG);
        }
        PhotoStep();
    }
    g_last_cam = *cam;
    return r;
}

// --- Panneau de l'appareil photo ---
const char* TitleHook(const char* en)
{
    const char* r = title_chain(en);
    g_cam_panel_tick = GetTickCount64();
    return (g_flying && g_panel_hooked) ? g_lang->title : r;
}

// ##aim et ##shot : masquees pendant le vol.
template<size_t I>
void RowColorHook(void* ctx, const char* id, const char* label, uint8_t flag, const char* value,
                  uint16_t w, ChipVec* chips)
{
    if (g_flying && g_panel_hooked) return;
    row_color_chain[I](ctx, id, label, flag, value, w, chips);
}

// ##zoom : masquee pendant le vol.
void RowZoomHook(void* ctx, const char* id, const char* label, const char* value, uint16_t w,
                 ChipVec* chips)
{
    if (g_flying && g_panel_hooked) return;
    row_zoom_chain(ctx, id, label, value, w, chips);
}

// Ligne grise du panneau : 27184849 a sa propre fonction ; 27290801 passe par la ligne de couleur
// avec le drapeau 0.
void GreyRow(void* ctx, const char* id, const char* label, const char* value, uint16_t w, ChipVec* chips)
{
    if (row_hide_color_chain) row_hide_color_chain(ctx, id, label, 0, value, w, chips);
    else row_hide_chain(ctx, id, label, value, w, chips);
}

// ##hide (derniere ligne) : pendant le vol, on dessine nos 4 lignes a la place ;
// sinon, on ajoute la touche F7 "drone" a la ligne d'origine.
void RowHideHook(void* ctx, const char* id, const char* label, const char* value, uint16_t w,
                 ChipVec* chips)
{
    if (!g_panel_hooked) {
        GreyRow(ctx, id, label, value, w, chips);
        return;
    }
    if (!g_flying) {
        ChipList l;
        size_t n = 0;
        if (chips)
            for (Chip* c = chips->begin; c != chips->end && n < 5; ++c)
                l.items[n++] = *c;   // copie simple : les textes restent ceux du jeu
        SetChip(l.items[n++], PadInUse() ? "L3+R3" : "F7", g_lang->act_launch);
        l.Set(n);
        GreyRow(ctx, id, label, value, w, &l.vec);
        return;
    }

    const LangText* t = g_lang;
    static char alt[32], gnd[32], hgt[32];
    _snprintf_s(alt, sizeof(alt), _TRUNCATE, "%.1f m", g_last_cam.y);
    _snprintf_s(gnd, sizeof(gnd), _TRUNCATE, "%.1f m", g_ground);
    _snprintf_s(hgt, sizeof(hgt), _TRUNCATE, "%.1f m", g_last_cam.y - g_ground);

    // Touches affichees : celles de la manette si elle a servi recemment, sinon le clavier.
    const bool pad = PadInUse();
    ChipList a, b, c, d, e, f, none;
    none.Set(0);
    static char speed[32], fpv_val[48];
    _snprintf_s(speed, sizeof(speed), _TRUNCATE, "%.0f km/h", Len(g_vel) * 3.6f);
    _snprintf_s(fpv_val, sizeof(fpv_val), _TRUNCATE, "%s %d %%", t->act_throttle,
                int(g_throttle * 100.0f + 0.5f));
    if (g_fpv) {
        SetChip(a.items[0], pad ? "RT" : g_key_updown, t->act_throttle);
        SetChip(b.items[0], pad ? "RS" : g_key_move, t->act_tilt);
        SetChip(c.items[0], pad ? "LS" : g_key_yaw, t->act_yaw);
    } else {
        SetChip(a.items[0], pad ? "LT/RT" : g_key_updown, t->act_updown);
        SetChip(b.items[0], pad ? "LS" : g_key_move, t->act_move);
        SetChip(c.items[0], pad ? "L3" : t->key_fast, t->act_fast);
    }
    a.Set(1); b.Set(1); c.Set(1);
    SetChip(d.items[0], pad ? "L3+R3" : "F7", t->act_land);
    SetChip(d.items[1], pad ? "D-pad up" : "H", "HUD");
    d.Set(2);
    SetChip(e.items[0], pad ? "View" : "F3", t->act_mode); e.Set(1);
    SetChip(f.items[0], pad ? "View" : "F3", t->act_mode); f.Set(1);
    ChipList ph;
    SetChip(ph.items[0], pad ? "RB" : "P", t->act_photo); ph.Set(1);
    const bool flash = g_photo_flash && GetTickCount64() - g_photo_flash < 1500;

    // Lignes grises : mesures. Lignes d'etat : vertes si actives (comme AUTO des engins).
    GreyRow(ctx, "##drone_alt", t->altitude, alt, 0, &a.vec);
    GreyRow(ctx, "##drone_ground", t->ground, gnd, 0, &b.vec);
    GreyRow(ctx, "##drone_height", t->height, hgt, 0, g_fpv ? &c.vec : &none.vec);
    GreyRow(ctx, "##drone_speed", t->speed, speed, 0, &d.vec);
    row_color_chain[0](ctx, "##drone_stab", t->mode_stab, uint8_t(!g_fpv), g_fpv ? t->off : t->on, 0,
                       g_fpv ? &e.vec : &none.vec);
    row_color_chain[0](ctx, "##drone_fpv", t->mode_fpv, uint8_t(g_fpv), g_fpv ? fpv_val : t->off, 0,
                       g_fpv ? &none.vec : &f.vec);
    if (!g_fpv)
        row_color_chain[0](ctx, "##drone_fast", t->fast, uint8_t(g_fast), g_fast ? t->on : t->off, 0,
                           &c.vec);
    row_color_chain[0](ctx, "##drone_photo", t->photo, uint8_t(flash), flash ? t->saved : "-", 0, &ph.vec);
}

// 27290801 : memes accroches, signature de la ligne de couleur (drapeau 0 pour ces lignes grises).
void RowZoomColorHook(void* ctx, const char* id, const char* label, uint8_t flag, const char* value,
                      uint16_t w, ChipVec* chips)
{
    if (g_flying && g_panel_hooked) return;
    row_zoom_color_chain(ctx, id, label, flag, value, w, chips);
}

void RowHideColorHook(void* ctx, const char* id, const char* label, uint8_t flag, const char* value,
                      uint16_t w, ChipVec* chips)
{
    if (flag) {   // jamais vu : on laisse la ligne du jeu telle quelle
        row_hide_color_chain(ctx, id, label, flag, value, w, chips);
        return;
    }
    RowHideHook(ctx, id, label, value, w, chips);
}

// --- Fenetre de secours (si le panneau de l'appareil photo n'a pas pu etre accroche) ---
void DrawFallbackPanel()
{
    if (!begin_window("dt_drone_cam", nullptr, modal_setup())) {
        end_window();
        return;
    }
    static char text[512];
    _snprintf_s(text, sizeof(text), _TRUNCATE,
        "%s %.1f m  |  %s %.1f m  |  %s %.1f m\n%s  %s  %s  F7",
        g_lang->altitude, g_last_cam.y, g_lang->ground, g_ground,
        g_lang->height, g_last_cam.y - g_ground, g_key_move, g_key_updown, g_lang->key_fast);
    alignas(16) unsigned char card[64]{};
    begin_card(card, 0, 0.6f, 1, 0);
    const float unit = font_size();
    header(g_lang->title, available().x, text, 0, unit * 1.2f, 4);
    end_card(card);
    end_window();
}

// Notification apres une photo : petite carte en haut de l'ecran, style du jeu (les toasts du jeu
// ne s'affichent pas en mode photo). ImGui du jeu : 0x17D8D20 GetIO (taille de l'ecran en +8),
// 0x17DC790 SetNextWindowPos(pos, cond, pivot), comme 0x12D8120.
constexpr uint32_t kToastFlags    = 0xE7u | 0x200u | 0x1000u | 0x30000u;   // + pas de souris/focus/nav
constexpr ULONGLONG kToastMs      = 2000;

void DrawPhotoToast()
{
    if (!g_photo_flash || GetTickCount64() - g_photo_flash > kToastMs) return;
    const auto* io = reinterpret_cast<const uint8_t*>(reinterpret_cast<void* (*)()>(g_base + B.get_io)());
    const Point screen = *reinterpret_cast<const Point*>(io + 8);
    const Point pos{screen.x * 0.5f, screen.y * 0.08f}, pivot{0.5f, 0.0f};
    reinterpret_cast<void (*)(const Point*, int, const Point*)>(g_base + B.set_next_win_pos)(&pos, 1, &pivot);
    if (begin_window("##dt_drone_photo", nullptr, kToastFlags)) {
        alignas(16) unsigned char card[64]{};
        begin_card(card, 0, 0.6f, 1, 0);
        const float unit = font_size();
        header(g_lang->photo, unit * 16.0f, g_lang->toast, 0, unit * 1.2f, 4);
        end_card(card);
    }
    end_window();
}

template<size_t Site>
void RenderHook()
{
    if (g_ready) {
        InstallPadHook();
        InstallKeyFilter();
        // F7 au clavier, ou clic des deux joysticks (L3 + R3) a la manette.
        const bool pad_toggle = g_pad_ok && (g_pad.buttons & (kPadL3 | kPadR3)) == (kPadL3 | kPadR3);
        const bool f7 = Key(VK_F7) || pad_toggle;
        if (f7 && !g_f7_down) {
            if (g_deployed) {
                g_deployed = false;
                if (g_hud_toggles & 1) g_hud_restore = 2;   // HUD cache pendant le vol : on le remet
                g_hud_toggles = 0;
                Log(DT_LOG_INFO, "F7 : drone range");
            } else if (!g_panel_hooked || CameraToolHeld()) {
                LoadGameLanguage();   // suit un changement de langue en cours de partie
                UpdateKeyNames();
                g_deployed = true;
                ReleaseBlockedKeys();
                Log(DT_LOG_INFO, "F7 : drone deploye (camera mise a jour %u fois)", g_cam_calls);
            } else {
                Log(DT_LOG_INFO, "F7 ignore : sortir d'abord l'appareil photo");
            }
        }
        g_f7_down = f7;
        // F3 ou View : drone stabilise <-> FPV (pendant le vol).
        const bool mode = Key(VK_F3) || (g_pad_ok && (g_pad.buttons & kPadView));
        if (mode && !g_mode_down && g_deployed) g_fpv_request = !g_fpv_request;
        g_mode_down = mode;
        // RB ou P pendant le vol : photo avec l'appareil du jeu (PhotoStep).
        const bool photo = g_deployed && (KeySc(kScPhoto) || (g_pad_ok && (g_pad.buttons & kPadRB)));
        if (photo && !g_photo_down && g_flying) g_photo_request = true;
        g_photo_down = photo;
        if (g_hud_restore) {   // H enfonce puis relache a l'image suivante
            SendGameKey('H', g_hud_restore == 2);
            --g_hud_restore;
        }
        // Croix haut pendant le vol : touche H du jeu (afficher/masquer le HUD).
        const bool hud = g_deployed && g_pad_ok && (g_pad.buttons & kPadUp);
        if (hud != g_hud_down) {
            SendGameKey('H', hud);
            if (hud) ++g_hud_toggles;
        }
        g_hud_down = hud;
        if (g_deployed && !g_panel_hooked)
            DrawFallbackPanel();
        if (g_deployed) DrawPhotoToast();
    }
    render_chain[Site]();
}

// Choix de la table : SHA-256 (loader RaresKeY) ou en-tete PE en memoire (veilednet, sans SHA).
bool SelectBuildBySha(const char* sha)
{
    if (!sha) return false;
    for (const Build& b : kBuilds)
        if (_stricmp(sha, b.sha256) == 0) { B = b; return true; }
    return false;
}

bool SelectBuildInMemory()
{
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(g_base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    for (const Build& b : kBuilds)
        if (nt->FileHeader.TimeDateStamp == b.pe_time && nt->OptionalHeader.SizeOfImage == b.pe_size &&
            nt->OptionalHeader.CheckSum == b.pe_sum) { B = b; return true; }
    return false;
}

// Partie commune aux deux loaders : adresses + accroches. false = rien n'est actif.
bool Start()
{
    Log(DT_LOG_INFO, "adresses du build %s", B.id);
    async_key_state = Resolve<decltype(async_key_state)>(B.async_key_iat);
    available     = Resolve<decltype(available)>(B.available);
    font_size     = Resolve<decltype(font_size)>(B.font_size);
    modal_setup   = Resolve<decltype(modal_setup)>(B.modal_setup);
    begin_window  = Resolve<decltype(begin_window)>(B.begin_window);
    end_window    = Resolve<decltype(end_window)>(B.end_window);
    begin_card    = Resolve<decltype(begin_card)>(B.begin_card);
    end_card      = Resolve<decltype(end_card)>(B.end_card);
    header        = Resolve<decltype(header)>(B.header);
    if (B.ground_query) query_terrain = Resolve<QueryTerrainFn>(B.ground);
    else ground_old = Resolve<GroundHeightFn>(B.ground);
    g_xinput_slot = Resolve<XInputGetStateFn*>(B.xinput_slot);

    constexpr void (*rhooks[])() = {RenderHook<0>, RenderHook<1>, RenderHook<2>, RenderHook<3>};
    for (size_t i = 0; i < 4; ++i) {
        if (!HostHook(B.render_sites[i], B.stock_render, reinterpret_cast<void*>(rhooks[i]),
                      reinterpret_cast<void**>(&render_chain[i]))) {
            Log(DT_LOG_ERROR, "accroche du rendu %u refusee", (unsigned)i);
            return false;
        }
    }
    g_ready = true;

    g_cam_hooked = Hook(B.play_cam_site, B.play_cam_update, &PlayCamHook, &play_cam_chain, "camera de la partie");
    Hook(B.look_at_site, B.look_at, &LookAtHook, &look_at_chain, "vue de l'appareil leve");

    // Panneau : toutes les accroches doivent passer, sinon on garde la fenetre de secours.
    bool ok;
    if (B.row_grey == B.row_color) {   // 27290801 : une seule fonction de ligne, drapeau 0 pour les grises
        ok = Hook(B.row_hide_site, B.row_color, &RowHideColorHook, &row_hide_color_chain, "ligne ##hide");
        ok = ok && Hook(B.row_zoom_site, B.row_color, &RowZoomColorHook, &row_zoom_color_chain, "ligne ##zoom");
    } else {
        ok = Hook(B.row_hide_site, B.row_grey, &RowHideHook, &row_hide_chain, "ligne ##hide");
        ok = ok && Hook(B.row_zoom_site, B.row_grey, &RowZoomHook, &row_zoom_chain, "ligne ##zoom");
    }
    ok = ok && Hook(B.row_color_sites[0], B.row_color, &RowColorHook<0>, &row_color_chain[0], "ligne ##aim");
    ok = ok && Hook(B.row_color_sites[1], B.row_color, &RowColorHook<1>, &row_color_chain[1], "ligne ##shot");
    ok = ok && Hook(B.title_site, B.translate, &TitleHook, &title_chain, "titre CAMERA");
    g_panel_hooked = ok;
    if (!ok)
        Log(DT_LOG_WARN, "panneau de l'appareil photo non accroche : fenetre de secours");

    Log(DT_LOG_INFO, "pret : appareil photo en main, puis F7");
    return true;
}

void CommonInit(const char* mod_dir)
{
    g_base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    OpenOwnLog(mod_dir);
    QueryPerformanceFrequency(&g_freq);
    LoadGameLanguage();
}

} // namespace

// --- Loader RaresKeY : appelle dt_mod_init ---
extern "C" __declspec(dllexport) uint32_t dt_mod_init(const DtHostApi* api)
{
    if (!api || api->api_version != DT_HOST_API_VERSION || !api->log || !api->hook_call)
        return DT_MOD_ERR_INVALID_ARG;
    if (g_ml) return DT_MOD_OK;   // deja demarre par l'autre loader
    g_api = api;
    CommonInit(api->mod_dir);
    Log(DT_LOG_INFO, "Drone Cam %s charge par le loader RaresKeY (build %s)", kVersion,
        api->build_id ? api->build_id : "?");
    if (!SelectBuildBySha(api->exe_sha256)) {
        Log(DT_LOG_WARN, "build non supporte, plugin desactive");
        return DT_MOD_ERR_UNSUPPORTED_BUILD;
    }
    return Start() ? DT_MOD_OK : DT_MOD_ERR_UNSUPPORTED_BUILD;
}

// --- Loader veilednet (DirtTownModLoader 2.0.3+) : rien n'est appele, on se lie dans DllMain ---
// (sous le loader RaresKeY, MLBind ne trouve pas ModLoaderApi et ne fait rien)
BOOL WINAPI DllMain(HINSTANCE self, DWORD why, LPVOID)
{
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    const MLApi* ml = MLBind();
    if (!ml) return TRUE;
    if (ml->version < 2) {
        ml->Log(kMlName, "Drone Cam needs Dirt Town Mod Loader 2.0.3 or newer (HookCall)");
        return TRUE;
    }
    g_ml = ml;
    char dir[MAX_PATH];
    DWORD n = GetModuleFileNameA(self, dir, MAX_PATH);
    while (n && dir[n - 1] != '\\' && dir[n - 1] != '/') --n;
    dir[n ? n - 1 : 0] = 0;
    CommonInit(dir);
    Log(DT_LOG_INFO, "Drone Cam %s charge par Dirt Town Mod Loader %s", kVersion,
        ml->loader_version ? ml->loader_version : "?");
    if (!SelectBuildInMemory()) {
        Log(DT_LOG_WARN, "build du jeu non supporte (27184849 ou 27290801 attendu), plugin desactive");
        return TRUE;
    }
    Start();
    return TRUE;
}