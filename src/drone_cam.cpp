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
// - Touches par defaut ci-dessus : modifiables dans Parametres > Commandes du jeu, section DRONE
//   (dessinee par le mod apres MODE PHOTO), enregistrees dans %APPDATA%\Dirt Town\drone_cam.ini.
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
constexpr char kVersion[] = "1.4.2";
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
    // Page Commandes du jeu (section DRONE) ; ctl_footer_site = 0 : pas de section sur ce build.
    uint32_t ctl_footer_site, ctl_footer;   // appel du bas de page "Dirt Town (version)"
    uint32_t text_style;                    // style de texte du jeu (police, taille, couleur)
    uint32_t calc_text_a;                   // ImFont::CalcTextSizeA
    uint32_t cursor_screen, dummy, window_draw_list, add_rect_filled, add_line, poly_fill, add_text_font;
    uint32_t io_mouse;                      // ImGuiIO : MousePos (MouseDown[0] 8 octets plus loin)
    uint32_t ctl_count_site, ctl_count;     // "{0} controls" d'une section affichee
    uint32_t ctl_section_index;             // pile de la page : numero de la section (0..9)
    uint32_t ctl_photo_section;             // numero de MODE PHOTO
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
     0x14EE0u, 0x153B4u, 0x14E10u, 0x1688u,
     0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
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
     0x15770u, 0x15C14u, 0x156A0u, 0x18A8u,
     0x11E6FCDu, 0x1268A40u, 0x1267990u, 0x17C8D30u,
     0x175A6D0u, 0x17EA9D0u, 0x1755290u, 0x17B4720u, 0x17B4510u, 0x17B1D10u, 0x17C9DF0u, 0xF8u,
     0x11E6D9Cu, 0x11D80A0u, 0xF8u, 9u},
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

// Appel E8 deja detourne par un autre loader ou un autre mod (les deux loaders a la fois, par un
// chargeur en chaine) : la cible est hors de l'image de dirttown.exe, sur leur relais. On s'accroche
// alors par-dessus ce relais, qui appelle ensuite la vraie fonction. Une cible dans l'image qui n'est
// pas la bonne reste refusee (autre build du jeu).
uint32_t CurrentCallTarget(uint32_t site, uint32_t target)
{
    const uint8_t* p = g_base + site;
    if (p[0] != 0xE8) return target;
    const intptr_t cur = intptr_t(site) + 5 + *reinterpret_cast<const int32_t*>(p + 1);
    if (cur == intptr_t(target)) return target;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(g_base + reinterpret_cast<const IMAGE_DOS_HEADER*>(g_base)->e_lfanew);
    if (cur >= 0 && cur < intptr_t(nt->OptionalHeader.SizeOfImage)) return target;   // autre build : refus
    if (cur < 0 || cur > 0xFFFFFFFFll) return target;
    Log(DT_LOG_INFO, "appel %06X detourne par un autre loader (relais +0x%llX) : accroche par-dessus", site, (long long)cur);
    return uint32_t(cur);
}

// Accroche d'un appel E8 du jeu, par le loader present (les deux verifient les octets).
bool HostHook(uint32_t site, uint32_t target, void* fn, void** orig)
{
    auto call = [&](uint32_t t) {
        if (g_api) return g_api->hook_call(site, t, fn, orig) == DT_MOD_OK;
        if (g_ml) return g_ml->HookCall(kMlName, site, t, fn, orig) != 0;
        return false;
    };
    if (call(target)) return true;   // cas normal, et chaine geree par le meme loader
    const uint32_t relay = CurrentCallTarget(site, target);
    return relay != target && call(relay);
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

// --- Affectations du drone : section DRONE de la page Commandes du jeu, gardees dans drone_cam.ini ---
// Clavier : code de balayage (position physique : W A S D en QWERTY = Z Q S D en AZERTY), +0x100 pour
// une touche etendue (fleches, Ctrl droit...), 0 = aucune. Manette : boutons XInput, tous enfonces
// ensemble (L3+R3), 0 = aucun. Pendant le vol, les touches de deplacement et de photo sont retirees
// des messages de la fenetre du jeu (SDL lit WM_KEYDOWN) : le personnage ne bouge pas.
enum BindId { kBLaunch, kBMode, kBPhoto, kBHud, kBFast, kBFwd, kBBack, kBLeft, kBRight, kBUp, kBDown, kBYawL,
              kBYawR, kBCount };
static_assert(kBCount == kBindRows, "une ligne de texte par affectation");
struct BindDef {
    const char* ini;
    uint16_t key;
    uint16_t pad;
    bool key_fixed;          // clavier non modifiable (H : touche du jeu lui-meme)
    const char* pad_fixed;   // manette non modifiable : joystick ou gachette
};
constexpr BindDef kBindDefs[kBCount] = {
    {"launch", 0x41, 0x00C0, false, nullptr},   // F7 ; L3 + R3
    {"mode", 0x3D, 0x0020, false, nullptr},     // F3 ; View
    {"photo", 0x19, 0x0200, false, nullptr},    // P ; RB
    {"hud", 0x23, 0x0001, true, nullptr},       // H (le jeu) ; croix haut
    {"fast", 0x2A, 0x0040, false, nullptr},     // Maj ; L3
    {"forward", 0x11, 0, false, "LS / RS"},
    {"back", 0x1F, 0, false, "LS / RS"},
    {"left", 0x1E, 0, false, "LS / RS"},
    {"right", 0x20, 0, false, "LS / RS"},
    {"up", 0x39, 0, false, "RT"},               // Espace
    {"down", 0x1D, 0, false, "LT"},             // Ctrl gauche
    {"yaw_left", 0x10, 0, false, "LS"},         // A en AZERTY, Q en QWERTY
    {"yaw_right", 0x12, 0, false, "LS"},
};
constexpr int kBlockedBinds[] = {kBFwd, kBBack, kBLeft, kBRight, kBUp, kBDown, kBYawL, kBYawR, kBPhoto};
uint16_t g_bind_key[kBCount];
uint16_t g_bind_pad[kBCount];
char g_ini[MAX_PATH] = "";
volatile LONG g_bind_capture = 0;   // page Commandes : 1 touche du clavier attendue, 2 bouton de la manette
ULONGLONG g_ctl_seen = 0;          // derniere image de la page Commandes
volatile LONG g_swallow_vk = 0;    // touche qui vient d'etre affectee : ses repetitions ne vont pas au jeu

UINT BindVk(uint16_t k)
{
    if (!k) return 0;
    return (k & 0x100) ? MapVirtualKeyW(0xE000u | (k & 0xFF), MAPVK_VSC_TO_VK_EX) : MapVirtualKeyW(k & 0xFF, MAPVK_VSC_TO_VK);
}
bool BindKey(int b) { const UINT vk = BindVk(g_bind_key[b]); return vk && Key(int(vk)); }
bool BindPad(int b, WORD buttons) { const WORD m = g_bind_pad[b]; return m && (buttons & m) == m; }
bool KeyCodeDown(uint16_t k) { const UINT vk = BindVk(k); return vk && Key(int(vk)); }

void BindsLoad()
{
    for (int b = 0; b < kBCount; ++b) {
        g_bind_key[b] = kBindDefs[b].key;
        g_bind_pad[b] = kBindDefs[b].pad;
        if (!g_ini[0]) continue;
        if (!kBindDefs[b].key_fixed)
            g_bind_key[b] = uint16_t(GetPrivateProfileIntA("keys", kBindDefs[b].ini, kBindDefs[b].key, g_ini) & 0x1FF);
        if (!kBindDefs[b].pad_fixed)
            g_bind_pad[b] = uint16_t(GetPrivateProfileIntA("pad", kBindDefs[b].ini, kBindDefs[b].pad, g_ini));
    }
}

void BindsSave()
{
    if (!g_ini[0]) return;
    char v[16];
    for (int b = 0; b < kBCount; ++b) {
        if (!kBindDefs[b].key_fixed) {
            _snprintf_s(v, sizeof(v), _TRUNCATE, "%u", unsigned(g_bind_key[b]));
            WritePrivateProfileStringA("keys", kBindDefs[b].ini, v, g_ini);
        }
        if (!kBindDefs[b].pad_fixed) {
            _snprintf_s(v, sizeof(v), _TRUNCATE, "%u", unsigned(g_bind_pad[b]));
            WritePrivateProfileStringA("pad", kBindDefs[b].ini, v, g_ini);
        }
    }
}

HWND g_game_wnd = nullptr;
WNDPROC g_wndproc_orig = nullptr;

bool IsBlockedKey(LPARAM lp)
{
    const uint16_t k = uint16_t((lp >> 16) & 0xFF) | (((lp >> 24) & 1) ? 0x100 : 0);
    for (int b : kBlockedBinds) if (g_bind_key[b] && g_bind_key[b] == k) return true;
    return false;
}

LRESULT CALLBACK GameWndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    // Page Commandes : pendant une affectation, aucune touche pour le jeu (Echap ne ferme pas le menu) ;
    // la touche affectee reste au mod jusqu'a son relachement.
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        if (g_bind_capture) return 0;
        if (g_swallow_vk && LONG(wp) == g_swallow_vk) return 0;
    } else if ((msg == WM_KEYUP || msg == WM_SYSKEYUP) && g_swallow_vk && LONG(wp) == g_swallow_vk) {
        InterlockedExchange(&g_swallow_vk, 0);
    }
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
    for (int b : kBlockedBinds) {
        if (!BindKey(b)) continue;
        const uint16_t k = g_bind_key[b];
        const WPARAM vk = BindVk(k);
        const LPARAM lp = LPARAM(1) | (LPARAM(k & 0xFF) << 16) | (LPARAM((k >> 8) & 1) << 24) | (LPARAM(1) << 30) |
                          (LPARAM(1) << 31);
        CallWindowProcW(g_wndproc_orig, g_game_wnd, WM_KEYUP, vk, lp);
    }
}

// Noms des touches selon la disposition du clavier ("ZQSD" ou "WASD", "Espace"...) et des boutons,
// pour le panneau DRONE et la page Commandes. Recalcules a chaque changement d'affectation.
char g_key_move[64] = "WASD";
char g_key_yaw[48] = "Q/E";
char g_key_updown[64] = "Ctrl/Space";
char g_key_name[kBCount][32];   // nom de chaque touche du clavier ("" : aucune)
char g_pad_name[kBCount][32];   // nom de chaque combinaison de la manette

void KeyName(uint16_t k, char* out, int size)
{
    wchar_t w[32];
    if (!k || !GetKeyNameTextW(LONG(k & 0xFF) << 16 | ((k & 0x100) ? (1L << 24) : 0), w, 32)) w[0] = 0;
    if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, out, size, nullptr, nullptr)) out[0] = 0;
}

void PadName(uint16_t m, char* out, int size)
{
    static const struct { WORD bit; const char* name; } kNames[] = {
        {0x0040, "L3"}, {0x0080, "R3"}, {0x0100, "LB"}, {0x0200, "RB"}, {0x1000, "A"}, {0x2000, "B"},
        {0x4000, "X"}, {0x8000, "Y"}, {0x0020, "View"}, {0x0010, "Menu"}, {0x0001, "D-pad up"},
        {0x0002, "D-pad down"}, {0x0004, "D-pad left"}, {0x0008, "D-pad right"}};
    out[0] = 0;
    for (const auto& n : kNames) {
        if (!(m & n.bit)) continue;
        if (out[0]) strncat_s(out, size, "+", _TRUNCATE);
        strncat_s(out, size, n.name, _TRUNCATE);
    }
}

// Lettre de la touche si c'est un caractere simple, sinon son nom.
void KeyShort(uint16_t k, char* out, int size)
{
    const UINT ch = k ? MapVirtualKeyW(BindVk(k), MAPVK_VK_TO_CHAR) & 0x7FFF : 0;
    if (ch > 32 && ch < 127) _snprintf_s(out, size, _TRUNCATE, "%c", char(ch));
    else KeyName(k, out, size);
    if (!out[0]) _snprintf_s(out, size, _TRUNCATE, "-");
}

void UpdateKeyNames()
{
    for (int b = 0; b < kBCount; ++b) {
        KeyName(g_bind_key[b], g_key_name[b], sizeof(g_key_name[b]));
        PadName(g_bind_pad[b], g_pad_name[b], sizeof(g_pad_name[b]));
    }
    char f[16], l[16], bk[16], r[16];
    KeyShort(g_bind_key[kBFwd], f, sizeof(f));
    KeyShort(g_bind_key[kBLeft], l, sizeof(l));
    KeyShort(g_bind_key[kBBack], bk, sizeof(bk));
    KeyShort(g_bind_key[kBRight], r, sizeof(r));
    if (!f[1] && !l[1] && !bk[1] && !r[1]) _snprintf_s(g_key_move, sizeof(g_key_move), _TRUNCATE, "%s%s%s%s", f, l, bk, r);
    else _snprintf_s(g_key_move, sizeof(g_key_move), _TRUNCATE, "%s/%s/%s/%s", f, l, bk, r);
    KeyShort(g_bind_key[kBYawL], l, sizeof(l));
    KeyShort(g_bind_key[kBYawR], r, sizeof(r));
    _snprintf_s(g_key_yaw, sizeof(g_key_yaw), _TRUNCATE, "%s/%s", l, r);
    char down[24], up[24];
    KeyName(g_bind_key[kBDown], down, sizeof(down));
    KeyName(g_bind_key[kBUp], up, sizeof(up));
    _snprintf_s(g_key_updown, sizeof(g_key_updown), _TRUNCATE, "%s/%s", down[0] ? down : "-", up[0] ? up : "-");
}

// Nom affiche d'une touche du panneau : manette ou clavier, "-" si aucune.
const char* ChipKey(bool pad, int b)
{
    const char* n = pad ? g_pad_name[b] : g_key_name[b];
    return n[0] ? n : "-";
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
    if (g_bind_capture == 2) {   // page Commandes : bouton en cours d'affectation, rien pour le jeu
        s->buttons = 0;
        s->packet ^= 0x80000000u;
    }
    if (g_flying) {
        s->lx = 0;
        s->ly = 0;
        s->lt = 0;   // gachettes = descendre/monter du drone
        s->rt = 0;
        if (g_fpv) { s->rx = 0; s->ry = 0; }   // FPV : le joystick droit pilote le drone
        WORD block = kPadDroneButtons;
        for (int b = 0; b < kBCount; ++b) block |= g_bind_pad[b];
        s->buttons &= ~block;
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
    const bool kf = BindKey(kBFwd), kb = BindKey(kBBack), kr = BindKey(kBRight), kl = BindKey(kBLeft);
    const bool ku = BindKey(kBUp), kd = BindKey(kBDown);
    in.fast = BindKey(kBFast) || BindPad(kBFast, pad.buttons);
    g_fast = in.fast;
    // Stabilise : joystick gauche / touches de marche, RT-LT / Espace-Ctrl.
    in.fwd = Clamp(float(kf) - float(kb) + StickAxis(pad.ly), -1, 1);
    in.side = Clamp(float(kr) - float(kl) + StickAxis(pad.lx), -1, 1);
    in.up = Clamp(float(ku) - float(kd) + TriggerAxis(pad.rt) - TriggerAxis(pad.lt), -1, 1);
    // FPV : joystick droit = tangage/roulis, joystick gauche X = lacet, RT = gaz.
    //       Clavier : Z/S tangage, Q/D roulis, A/E lacet, Espace/Ctrl = gaz +/-.
    const float kp = KeyAxis(g_kpitch, kf, kb, dt);
    const float kr2 = KeyAxis(g_kroll, kr, kl, dt);
    const float ky = KeyAxis(g_kyaw, BindKey(kBYawR), BindKey(kBYawL), dt);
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
        SetChip(l.items[n++], ChipKey(PadInUse(), kBLaunch), g_lang->act_launch);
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
        SetChip(c.items[0], ChipKey(pad, kBFast), t->act_fast);
    }
    a.Set(1); b.Set(1); c.Set(1);
    SetChip(d.items[0], ChipKey(pad, kBLaunch), t->act_land);
    SetChip(d.items[1], ChipKey(pad, kBHud), "HUD");
    d.Set(2);
    SetChip(e.items[0], ChipKey(pad, kBMode), t->act_mode); e.Set(1);
    SetChip(f.items[0], ChipKey(pad, kBMode), t->act_mode); f.Set(1);
    ChipList ph;
    SetChip(ph.items[0], ChipKey(pad, kBPhoto), t->act_photo); ph.Set(1);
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
        "%s %.1f m  |  %s %.1f m  |  %s %.1f m\n%s  %s  %s  %s",
        g_lang->altitude, g_last_cam.y, g_lang->ground, g_ground,
        g_lang->height, g_last_cam.y - g_ground, g_key_move, g_key_updown, ChipKey(false, kBFast),
        ChipKey(false, kBLaunch));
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
        if (g_bind_capture && GetTickCount64() - g_ctl_seen > 300) InterlockedExchange(&g_bind_capture, 0);
        // F7 au clavier, ou clic des deux joysticks (L3 + R3) a la manette.
        const bool f7 = BindKey(kBLaunch) || (g_pad_ok && BindPad(kBLaunch, g_pad.buttons));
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
        const bool mode = BindKey(kBMode) || (g_pad_ok && BindPad(kBMode, g_pad.buttons));
        if (mode && !g_mode_down && g_deployed) g_fpv_request = !g_fpv_request;
        g_mode_down = mode;
        // RB ou P pendant le vol : photo avec l'appareil du jeu (PhotoStep).
        const bool photo = g_deployed && (BindKey(kBPhoto) || (g_pad_ok && BindPad(kBPhoto, g_pad.buttons)));
        if (photo && !g_photo_down && g_flying) g_photo_request = true;
        g_photo_down = photo;
        if (g_hud_restore) {   // H enfonce puis relache a l'image suivante
            SendGameKey('H', g_hud_restore == 2);
            --g_hud_restore;
        }
        // Croix haut pendant le vol : touche H du jeu (afficher/masquer le HUD).
        const bool hud = g_deployed && g_pad_ok && BindPad(kBHud, g_pad.buttons);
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
// --- Section DRONE de la page Commandes du jeu ---
// Accroche du bas de page (B.ctl_footer, "Dirt Town (version)") : la carte se dessine juste avant,
// apres la derniere section du jeu (MODE PHOTO), dans la meme fenetre : elle defile avec la page.
// Meme mise en page que les sections du jeu (mesuree a l'echelle d'interface 200 %).
using CtlFooterFn = void (*)(void*, void*, void*, void*);
CtlFooterFn ctl_footer_chain = nullptr;
struct TextStyle { void* font; float size; uint32_t col; };
bool g_ctl_open = false;          // carte depliee (drone_cam.ini)
int g_cap_row = -1;               // affectation en cours : ligne et colonne (0 clavier, 1 manette)
int g_cap_col = 0;
bool g_cap_held[256];             // touches deja enfoncees au debut de l'affectation
WORD g_cap_mask = 0;              // manette : boutons appuyes ensemble
bool g_cap_wait = false;          // manette : on attend d'abord que tout soit relache
bool g_cap_esc = false;
bool g_mouse_was_down = false;

constexpr uint32_t Rgb(int r, int g, int b, int a = 255) { return uint32_t(a) << 24 | uint32_t(b) << 16 | uint32_t(g) << 8 | uint32_t(r); }

TextStyle Style(uint32_t id)
{
    TextStyle st{};
    reinterpret_cast<void* (*)(TextStyle*, uint32_t)>(g_base + B.text_style)(&st, id);
    return st;
}

Point TextSize(const TextStyle& st, const char* t, float wrap)
{
    using Fn = Point (*)(void*, float, float, float, const char*, const char*, const char**, void*, int);
    return reinterpret_cast<Fn>(g_base + B.calc_text_a)(st.font, st.size, 3.4e38f, wrap, t, t + strlen(t), nullptr, nullptr, 0);
}

void UiRect(void* dl, float x0, float y0, float x1, float y1, uint32_t c)
{
    const Point a{x0, y0}, b{x1, y1};
    reinterpret_cast<void (*)(void*, const Point*, const Point*, uint32_t, float, int)>(g_base + B.add_rect_filled)(dl, &a, &b, c, 0.0f, 0);
}

void UiLine(void* dl, float x0, float y0, float x1, float y1, uint32_t c, float th)
{
    const Point a{x0, y0}, b{x1, y1};
    reinterpret_cast<void (*)(void*, const Point*, const Point*, uint32_t, float)>(g_base + B.add_line)(dl, &a, &b, c, th);
}

void UiTri(void* dl, Point a, Point b, Point c, uint32_t col)   // sens horaire a l'ecran
{
    const Point pts[3] = {a, b, c};
    reinterpret_cast<void (*)(void*, const Point*, int, uint32_t)>(g_base + B.poly_fill)(dl, pts, 3, col);
}

void UiText(void* dl, const TextStyle& st, float x, float y, uint32_t col, const char* t, float wrap, const float* clip)
{
    const Point p{x, y};
    reinterpret_cast<void (*)(void*, void*, float, const Point*, uint32_t, const char*, const char*, float, const float*)>(
        g_base + B.add_text_font)(dl, st.font, st.size, &p, col, t, t + strlen(t), wrap, clip);
}

void CaptureStop()
{
    g_cap_row = -1;
    InterlockedExchange(&g_bind_capture, 0);
}

void CaptureStart(int row, int col)
{
    g_cap_row = row;
    g_cap_col = col;
    for (int vk = 0; vk < 256; ++vk) g_cap_held[vk] = Key(vk);
    g_cap_mask = 0;
    g_cap_wait = true;
    g_cap_esc = true;   // Echap deja enfonce : attendre qu'il soit relache
    InterlockedExchange(&g_bind_capture, col == 0 ? 1 : 2);
}

void BindAssign(int row, int col, uint16_t value)
{
    if (col == 0) {
        for (int b = 0; b < kBCount; ++b)   // une touche ne sert qu'a une commande
            if (b != row && value && !kBindDefs[b].key_fixed && g_bind_key[b] == value) g_bind_key[b] = 0;
        g_bind_key[row] = value;
    } else {
        for (int b = 0; b < kBCount; ++b)
            if (b != row && value && !kBindDefs[b].pad_fixed && g_bind_pad[b] == value) g_bind_pad[b] = 0;
        g_bind_pad[row] = value;
    }
    BindsSave();
    UpdateKeyNames();
    Log(DT_LOG_INFO, "commandes : %s %s = %u", kBindDefs[row].ini, col == 0 ? "clavier" : "manette", unsigned(value));
}

// Une image d'affectation : premiere touche (ou combinaison de boutons) nouvellement appuyee.
// Echap annule, Suppr / Retour arriere efface.
void CaptureStep()
{
    if (g_cap_row < 0) return;
    const bool esc = Key(VK_ESCAPE);
    if (esc && !g_cap_esc) { CaptureStop(); g_cap_esc = esc; return; }
    g_cap_esc = esc;
    if (g_cap_col == 0) {
        for (int vk = 8; vk < 255; ++vk) {
            if (vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || vk == VK_ESCAPE || vk == VK_LWIN || vk == VK_RWIN)
                continue;
            const bool d = Key(vk);
            const bool fresh = d && !g_cap_held[vk];
            g_cap_held[vk] = d;
            if (!fresh) continue;
            if (vk == VK_DELETE || vk == VK_BACK) {
                BindAssign(g_cap_row, 0, 0);
            } else {
                const UINT sc = MapVirtualKeyW(UINT(vk), MAPVK_VK_TO_VSC_EX);
                if (!(sc & 0xFF)) continue;
                const uint16_t k = uint16_t((sc & 0xFF) | (((sc >> 8) & 0xFF) ? 0x100 : 0));
                BindAssign(g_cap_row, 0, k);
            }
            InterlockedExchange(&g_swallow_vk, vk);
            CaptureStop();
            return;
        }
    } else {
        if (Key(VK_DELETE) && !g_cap_held[VK_DELETE]) { BindAssign(g_cap_row, 1, 0); CaptureStop(); return; }
        const WORD btn = g_pad_ok ? g_pad.buttons : 0;
        if (g_cap_wait) {
            if (!btn) g_cap_wait = false;
        } else if (btn) {
            g_cap_mask |= btn;
        } else if (g_cap_mask) {
            BindAssign(g_cap_row, 1, g_cap_mask);
            CaptureStop();
        }
    }
}

void DrawDroneControls()
{
    const Point o = reinterpret_cast<Point (*)()>(g_base + B.cursor_screen)();
    const Point avail = reinterpret_cast<Point (*)()>(g_base + B.available)();
    void* dl = reinterpret_cast<void* (*)()>(g_base + B.window_draw_list)();
    const float u = reinterpret_cast<float (*)()>(g_base + B.font_size)();
    if (!dl || u < 4 || avail.x < u * 12) return;
    if (g_cap_row >= 0 && !g_bind_capture) g_cap_row = -1;   // page fermee pendant une affectation
    static ULONGLONG lang_check = 0;   // langue changee dans les parametres : on suit (toutes les 2 s)
    if (GetTickCount64() - lang_check > 2000) {
        lang_check = GetTickCount64();
        LoadGameLanguage();
    }
    g_ctl_seen = GetTickCount64();
    CaptureStep();
    const size_t li = size_t(g_lang - kLangs) < sizeof(kBindLangs) / sizeof(kBindLangs[0]) ? size_t(g_lang - kLangs) : 0;
    const BindText& bt = kBindLangs[li];
    const TextStyle st_title = Style(1), st_count = Style(4), st_sum = Style(5), st_label = Style(2), st_desc = Style(4),
                    st_key = Style(3);
    const float x0 = o.x, x1 = o.x + avail.x, W = avail.x;
    const uint32_t bg = Rgb(238, 229, 197), border = Rgb(196, 182, 143), sep = Rgb(222, 210, 172);
    const uint32_t dark = st_title.col ? st_title.col : Rgb(42, 35, 24), grey = Rgb(150, 138, 110);

    // Souris du jeu (ImGui) ; seulement dans la partie visible de la fenetre (rectangle de coupe).
    const auto* io = static_cast<const uint8_t*>(reinterpret_cast<void* (*)()>(g_base + B.get_io)());
    const Point m = *reinterpret_cast<const Point*>(io + B.io_mouse);
    const bool down = io[B.io_mouse + 8] != 0;
    const bool click = down && !g_mouse_was_down;
    g_mouse_was_down = down;
    float clip[4] = {x0, -1e9f, x1, 1e9f};
    __try {
        const float* c = reinterpret_cast<const float*>(static_cast<uint8_t*>(dl) + 0x60);
        if (c[0] > -1 && c[2] > c[0] + 100 && c[3] > c[1] && c[2] < 20000 && c[3] < 20000) memcpy(clip, c, sizeof(clip));
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    const bool mouse_ok = m.x >= clip[0] && m.x <= clip[2] && m.y >= clip[1] && m.y <= clip[3];
    auto hover = [&](float ax, float ay, float bx, float by) { return mouse_ok && m.x >= ax && m.x < bx && m.y >= ay && m.y < by; };

    // Colonnes (fractions de la largeur, comme le jeu) et hauteur des lignes.
    const float lab_x = x0 + 2.1f * u, kb_x = x0 + W * 0.282f, kb_w = W * 0.13f, pad_x = x0 + W * 0.495f,
                pad_w = W * 0.149f, rst_x = x0 + W * 0.94f;
    const float wrap = kb_x - lab_x - 0.6f * u;
    float row_h[kBCount];
    const float head_closed = 2.25f * u, head_open = 2.5f * u;
    float h = head_closed;
    if (g_ctl_open) {
        h = head_open + 0.4f * u;
        for (int i = 0; i < kBCount; ++i) {
            const float lh = TextSize(st_label, bt.label[i], wrap).y;
            const float dh = TextSize(st_desc, bt.desc[i], wrap).y;
            row_h[i] = 0.7f * u + lh + dh;
            if (row_h[i] < 2.0f * u) row_h[i] = 2.0f * u;
            h += row_h[i];
        }
    }
    const float top = o.y, bt_ = 0.075f * u;
    UiRect(dl, x0, top, x1, top + h, bg);
    UiRect(dl, x0, top, x1, top + bt_, border);
    UiRect(dl, x0, top + h - bt_, x1, top + h, border);
    UiRect(dl, x0, top, x0 + bt_, top + h, border);
    UiRect(dl, x1 - bt_, top, x1, top + h, border);

    // En-tete : triangle, titre, nombre de commandes ; repliee : resume des touches.
    const float hc = top + head_closed * 0.5f;
    const float tx = x0 + 1.15f * u, ts = 0.2f * u;
    if (g_ctl_open) UiTri(dl, {tx - ts, hc - ts * 0.6f}, {tx + ts, hc - ts * 0.6f}, {tx, hc + ts * 0.8f}, dark);
    else UiTri(dl, {tx - ts * 0.6f, hc - ts}, {tx + ts * 0.8f, hc}, {tx - ts * 0.6f, hc + ts}, dark);
    const char* title = g_lang->title;
    UiText(dl, st_title, lab_x, hc - st_title.size * 0.55f, dark, title, 0.0f, nullptr);
    char count[64];
    _snprintf_s(count, sizeof(count), _TRUNCATE, bt.count, int(kBCount));
    const float cx = lab_x + TextSize(st_title, title, 0.0f).x + 0.6f * u;
    UiText(dl, st_count, cx, hc - st_count.size * 0.4f, st_count.col, count, 0.0f, nullptr);
    if (!g_ctl_open) {
        char sum[1024] = "";
        for (int i = 0; i < kBCount; ++i) {
            if (!g_key_name[i][0]) continue;
            if (sum[0]) strncat_s(sum, sizeof(sum), "  ·  ", _TRUNCATE);
            strncat_s(sum, sizeof(sum), bt.label[i], _TRUNCATE);
            strncat_s(sum, sizeof(sum), " ", _TRUNCATE);
            strncat_s(sum, sizeof(sum), g_key_name[i], _TRUNCATE);
        }
        const float sx = cx + TextSize(st_count, count, 0.0f).x + 0.8f * u;
        const float sclip[4] = {sx, top, x1 - 0.7f * u, top + head_closed};
        UiText(dl, st_sum, sx, hc - st_sum.size * 0.45f, st_sum.col, sum, 0.0f, sclip);
    }
    if (click && hover(x0, top, x1, top + head_closed)) {
        g_ctl_open = !g_ctl_open;
        CaptureStop();
        if (g_ini[0]) WritePrivateProfileStringA("menu", "open", g_ctl_open ? "1" : "0", g_ini);
    }

    // Lignes : nom et description, case clavier, case manette (joysticks : rien), retour par defaut.
    bool clicked_field = false;
    if (g_ctl_open) {
        const char* fixed = bt.fixed;
        float y = top + head_open;
        for (int i = 0; i < kBCount; ++i) {
            const float rh = row_h[i];
            UiText(dl, st_label, lab_x, y + 0.3f * u, dark, bt.label[i], wrap, nullptr);
            const float lh = TextSize(st_label, bt.label[i], wrap).y;
            UiText(dl, st_desc, lab_x, y + 0.3f * u + lh, st_desc.col, bt.desc[i], wrap, nullptr);
            for (int col = 0; col < 2; ++col) {
                const float fx = col == 0 ? kb_x : pad_x, fw = col == 0 ? kb_w : pad_w;
                const bool is_fixed = col == 0 ? kBindDefs[i].key_fixed : kBindDefs[i].pad_fixed != nullptr;
                const char* txt = col == 0 ? g_key_name[i] : (is_fixed ? kBindDefs[i].pad_fixed : g_pad_name[i]);
                const float ty = y + 0.35f * u, uy = ty + st_key.size + 0.3f * u;
                const bool capturing = g_cap_row == i && g_cap_col == col;
                const bool hov = !is_fixed && hover(fx - 0.2f * u, y + 0.15f * u, fx + fw, uy + 0.1f * u);
                if (capturing) {
                    UiRect(dl, fx - 0.2f * u, y + 0.15f * u, fx + fw, uy, Rgb(246, 236, 205));
                    const uint32_t red = Rgb(192, 57, 43);
                    UiLine(dl, fx - 0.2f * u, y + 0.15f * u, fx + fw, y + 0.15f * u, red, 2.5f);
                    UiLine(dl, fx - 0.2f * u, uy, fx + fw, uy, red, 2.5f);
                    UiLine(dl, fx - 0.2f * u, y + 0.15f * u, fx - 0.2f * u, uy, red, 2.5f);
                    UiLine(dl, fx + fw, y + 0.15f * u, fx + fw, uy, red, 2.5f);
                    const bool blink = (GetTickCount64() / 400) % 2 == 0;
                    UiText(dl, st_key, fx, ty, dark, blink ? "..." : "", 0.0f, nullptr);
                } else {
                    if (hov) UiRect(dl, fx - 0.2f * u, y + 0.15f * u, fx + fw, uy, Rgb(230, 218, 182));
                    const uint32_t tc = is_fixed ? grey : dark;
                    const float fclip[4] = {fx - 0.2f * u, y, fx + fw, y + rh};
                    UiText(dl, st_key, fx, ty, txt && txt[0] ? tc : grey, txt && txt[0] ? txt : "-", 0.0f, fclip);
                    if (!is_fixed) UiRect(dl, fx - 0.2f * u, uy - 0.07f * u, fx + fw, uy, border);
                }
                if (is_fixed && hover(fx - 0.2f * u, y, fx + fw, y + rh))   // case fixe : le texte du jeu
                    UiText(dl, st_desc, fx, uy + 0.05f * u, st_desc.col, fixed, 0.0f, nullptr);
                if (click && hov) {
                    clicked_field = true;
                    if (capturing) CaptureStop();
                    else CaptureStart(i, col);
                }
            }
            // Retour au reglage par defaut (fleche en cercle), si la ligne a change.
            const bool changed = g_bind_key[i] != kBindDefs[i].key || g_bind_pad[i] != kBindDefs[i].pad;
            if (changed) {
                const float rcx = rst_x, rcy = y + 0.35f * u + st_key.size * 0.55f, r = 0.32f * u;
                const bool rh_ov = hover(rcx - r * 1.6f, rcy - r * 1.6f, rcx + r * 1.6f, rcy + r * 1.6f);
                const uint32_t ic = rh_ov ? Rgb(192, 57, 43) : dark;
                Point prev{};
                for (int k = 0; k <= 14; ++k) {   // arc de 300 degres, ouvert en haut a droite
                    const float a = -1.2f + 5.24f * float(k) / 14.0f;
                    const Point p{rcx + r * cosf(a), rcy + r * sinf(a)};
                    if (k) UiLine(dl, prev.x, prev.y, p.x, p.y, ic, 2.5f);
                    prev = p;
                }
                const float ea = -1.2f + 5.24f;
                const Point e{rcx + r * cosf(ea), rcy + r * sinf(ea)};
                UiTri(dl, {e.x - r * 0.45f, e.y - r * 0.15f}, {e.x + r * 0.35f, e.y - r * 0.55f}, {e.x + r * 0.2f, e.y + r * 0.35f}, ic);
                if (click && rh_ov) {
                    CaptureStop();
                    clicked_field = true;
                    if (!kBindDefs[i].key_fixed) BindAssign(i, 0, kBindDefs[i].key);
                    if (!kBindDefs[i].pad_fixed) BindAssign(i, 1, kBindDefs[i].pad);
                }
            }
            if (i + 1 < kBCount) UiLine(dl, x0 + 0.7f * u, y + rh, x1 - 0.7f * u, y + rh, sep, 1.5f);
            y += rh;
        }
    }
    if (click && !clicked_field && g_cap_row >= 0) CaptureStop();   // clic ailleurs : annule
    const Point sz{W, h};
    reinterpret_cast<void (*)(const Point*)>(g_base + B.dummy)(&sz);
}

// Sections du jeu dessinees a cette image : appel de "{0} controls" (B.ctl_count_site), fait seulement
// pour une section affichee par le filtre AFFICHAGE ; son numero est dans la boucle (pile du jeu).
using CtlCountFn = void* (*)(void*, int, const char*, const char*, int);
CtlCountFn ctl_count_chain = nullptr;
uint32_t g_ctl_sections = 0;   // bits des sections vues depuis le dernier bas de page
void* CtlCountHook(void* out, int n, const char* one, const char* many, int n2)
{
    __try {
        const auto* rsp = static_cast<const uint8_t*>(_AddressOfReturnAddress()) + 8;   // pile de l'appelant
        const uint64_t idx = *reinterpret_cast<const uint64_t*>(rsp + B.ctl_section_index);
        if (idx < 32) g_ctl_sections |= 1u << idx;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return ctl_count_chain(out, n, one, many, n2);
}

void CtlFooterHook(void* a, void* b, void* c, void* d)
{
    static uint32_t last = ~0u;
    if (g_ctl_sections != last) {
        Log(DT_LOG_INFO, "page Commandes : sections affichees %03X", g_ctl_sections);
        last = g_ctl_sections;
    }
    // DRONE suit MODE PHOTO : affichee avec "tout" et "a pied", pas pour un engin.
    const bool show = !ctl_count_chain || (g_ctl_sections & (1u << B.ctl_photo_section));
    g_ctl_sections = 0;
    if (show) {
        __try { DrawDroneControls(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    ctl_footer_chain(a, b, c, d);
}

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
    if (B.ctl_footer_site) Hook(B.ctl_footer_site, B.ctl_footer, &CtlFooterHook, &ctl_footer_chain, "section DRONE (page Commandes)");
    if (B.ctl_footer_site && !Hook(B.ctl_count_site, B.ctl_count, &CtlCountHook, &ctl_count_chain, "sections de la page Commandes"))
        ctl_count_chain = nullptr;   // sans elle : DRONE toujours affichee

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
    // Affectations dans %APPDATA%\Dirt Town\drone_cam.ini (le loader vide le dossier du mod a chaque zip).
    char appdata[MAX_PATH];
    const DWORD n = GetEnvironmentVariableA("APPDATA", appdata, MAX_PATH);
    if (n && n < MAX_PATH - 40) {
        char dir[MAX_PATH];
        _snprintf_s(dir, sizeof(dir), _TRUNCATE, "%s\\Dirt Town", appdata);
        CreateDirectoryA(dir, nullptr);
        _snprintf_s(g_ini, sizeof(g_ini), _TRUNCATE, "%s\\drone_cam.ini", dir);
    }
    BindsLoad();
    if (g_ini[0]) g_ctl_open = GetPrivateProfileIntA("menu", "open", 0, g_ini) != 0;
    UpdateKeyNames();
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