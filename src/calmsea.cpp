// Calm Sea (Mar Calmo): a ViceHook plugin for GTA VI story mode, for people who are afraid of deep water.
// It acts only in or next to the sea: clear, bright water, sea animals moved away, and one key back to the boat.
// It writes no save and no game file. The water part is for build 1.0.2.1; on any other build the water stays as it is.
// Where the game keeps these visual values: notes and code of ViceHook (Ethan Aldrich, MIT) and VISE (MIT).
// Comments in the code are in Portuguese.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
struct V { float x, y, z; }; struct Ent { uint64_t a, b; };
typedef void (*KeyFn)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
static void (*vhRegister)(HMODULE, void (*)()); static void (*vhUnregister)(HMODULE); static void (*vhWait)(DWORD); static void (*vhLog)(const char*);
static void (*vhInit)(uint64_t); static void (*vhPush)(uint64_t); static uint64_t* (*vhCall)(); static void (*vhKeyOn)(KeyFn); static void (*vhKeyOff)(KeyFn);
static void (*vhRect)(float, float, float, float, uint32_t); static void (*vhText)(const char*, float, float, float, uint32_t, int); static float (*vhWidth)(const char*, float);
static uint64_t (*vhBase)(); static void (*vhBlock)(int); static int (*vhAll)(int, Ent*, int);
struct Mouse { uint32_t size; float x, y; BOOL inside; uint32_t buttons; int32_t wheel; }; static BOOL (*vhMouse)(Mouse*); static void (*vhPoly)(const float*, int, uint32_t); static void (*vhBlur)(float, float, float, float, float, uint32_t); static void (*vhBlockIn)(uint32_t);
static bool g_pt = false; static const char* T(const char* pt, const char* en) { return g_pt ? pt : en; }
static char g_ini[MAX_PATH]; static int g_mode = 2, g_kBoat = 'B', g_kMode = 'N', g_light = 1, g_away = 1, g_on = 1, g_mission = 1, g_kMenu = 'M'; static std::atomic<bool> g_open{false};  // modo: 0 mar normal, 1 agua clara, 2 aquario
static std::atomic<int> g_press{0}; static std::atomic<bool> g_in{false};
static uint64_t* run(uint64_t id, std::initializer_list<uint64_t> a) { vhInit(id); for (uint64_t v : a) vhPush(v); return vhCall(); }
static uint64_t f32(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static bool yes(uint64_t id, Ent e) { return run(id, {e.a, e.b})[0] & 0xFF; }
static V at(Ent e) { V v; memcpy(&v, run(0x6C660BB25792A0F9ull, {e.a, e.b, 0}), 12); return v; }
static void two(V v, uint64_t* o) { float f[4] = {v.x, v.y, v.z, 0}; memcpy(o, f, 16); }
static bool world(V v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) && fabsf(v.x) < 30000 && fabsf(v.y) < 30000 && (v.x != 0 || v.y != 0); }
static bool peek(const void* s, void* d, size_t n) { __try { memcpy(d, s, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }

// ---- agua: os proprios ajustes visuais do jogo, com os nossos valores por cima enquanto esta dentro d'agua
static constexpr uint32_t joaat(const char* s) { uint32_t h = 0; for (; *s; s++) { h += (uint8_t)*s; h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }
static_assert(joaat("postfx_vignette_intensity") == 0xC51C8494u, "joaat");
struct Var { const char* name; float v[2]; int place; };
static Var g_v[] = {{"water_clip_density_multiplier_below_water_view", {0.40f, 0.12f}, -1}, {"water_clip_extinction_scale", {0.75f, 0.45f}, -1}, {"water_clip_scattering_scale", {0.75f, 0.45f}, -1}, {"postfx_vignette_intensity", {0.3f, 0.f}, -1}};
static constexpr int N = sizeof g_v / sizeof *g_v; static uint8_t* G; static int g_ok = 0; static HMODULE g_module;  // 0 nao visto, 1 bom, -1 nao da
static int (*vhHook)(HMODULE, void*, void*, void**, const void*, int);
static std::atomic<int> g_want{0}, g_level{2}; static std::atomic<uint32_t> g_frames{0}; static std::atomic<float> g_base[N];
static void* (*g_upd)(void*, void*, void*, void*);
// Logo depois de o jogo montar o visual do quadro: assim nenhum quadro sai com a agua antiga, que era o que piscava.
static void* onFrame(void* a, void* b, void* c, void* d) {
    void* r = g_upd(a, b, c, d); static float k = 0; static LARGE_INTEGER f, last; LARGE_INTEGER t; if (!f.QuadPart) QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t);
    const float dt = std::clamp((float)((double)(t.QuadPart - last.QuadPart) / f.QuadPart), 0.f, 0.05f); last = t; k = std::clamp(k + (g_want ? dt : -dt) / 0.8f, 0.f, 1.f); const int lv = g_level;
    float* v = (float*)(G + 0xAB468C0 + 0x2480); for (int i = 0; i < N; i++) { const int p = g_v[i].place; if (p < 0) continue; const float was = v[p]; g_base[i] = was; if (k > 0 && std::isfinite(was)) v[p] = was + (std::min(was, g_v[i].v[lv - 1]) - was) * k; }
    g_frames++; return r;
}
static uint8_t* scan(const char* pat) {  // unico no codigo do jogo, ou nada
    int p[80], n = 0; for (const char* c = pat; *c;) { while (*c == ' ') c++; if (*c == '?') { p[n++] = -1; while (*c == '?') c++; } else if (*c) { p[n++] = (int)strtoul(c, nullptr, 16); c += 2; } }
    uint8_t* hit = nullptr; for (uint8_t* a = G + 0x1000; a < G + 0xb06d000;) {
        MEMORY_BASIC_INFORMATION m; if (!VirtualQuery(a, &m, sizeof m)) break; uint8_t *b = std::max((uint8_t*)m.BaseAddress, a), *e = std::min((uint8_t*)m.BaseAddress + m.RegionSize, G + 0xb06d000);
        const DWORD x = m.Protect & 0xFF; if (m.State == MEM_COMMIT && !(m.Protect & PAGE_GUARD) && (x == PAGE_EXECUTE_READ || x == PAGE_EXECUTE_READWRITE || x == PAGE_EXECUTE_WRITECOPY)) {
            for (uint8_t* q = b; q + n <= e; q++) { q = (uint8_t*)memchr(q, p[0], e - n - q + 1); if (!q) break; int i = 1; while (i < n && (p[i] < 0 || q[i] == p[i])) i++; if (i == n) { if (hit) return nullptr; hit = q; } } }
        a = e; }
    return hit;
}
static bool known() {
    if (g_ok) return g_ok > 0;
    uint32_t pe = 0, stamp = 0, size = 0; uint8_t b[16]; static const uint8_t app[5] = {0x56, 0x85, 0xC9, 0x0F, 0x8E};
    if (!vhHook || !G || !peek(G + 0x3C, &pe, 4) || pe > 0x1000 || !peek(G + pe + 8, &stamp, 4) || !peek(G + pe + 0x50, &size, 4) || stamp != 0x6af783d4 || size != 0xb06d000 || !peek(G + 0x52A9C70, b, 5) || memcmp(b, app, 5)) return g_ok = -1, vhLog("[CalmSea] other game build: the water stays normal, the rest works"), false;
    uint8_t* t = nullptr; if (!peek(G + 0xAB7ED20, &t, 8) || (uintptr_t)t < 0x10000) return false;  // o jogo ainda nao montou a lista
    g_ok = -1; int found = 0; for (int i = 0; i < 4096; i++) { struct { int32_t at; uint32_t name; } r; if (!peek(t + i * 24, &r, 8) || r.at != i) break; for (auto& v : g_v) if (joaat(v.name) == r.name) v.place = i, found++; }
    uint8_t* u = nullptr; __try { u = scan("41 57 41 56 41 54 56 57 53 48 83 EC 48 C5 F8 29 74 24 30 C5 FA 2A 05 ?? ?? ?? ?? C5 FA 59 05 ?? ?? ?? ?? C5 FA 11 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 80 CC 01 00 00"); } __except (EXCEPTION_EXECUTE_HANDLER) { u = nullptr; }
    char l[160]; if (!found || !u || !peek(u, b, 16) || !vhHook(g_module, u, (void*)onFrame, (void**)&g_upd, b, 16)) { snprintf(l, sizeof l, "[CalmSea] could not hook the frame visuals (%d values, %s): the water stays normal", found, u ? "hook refused" : "code not found"); vhLog(l); return false; }
    snprintf(l, sizeof l, "[CalmSea] water ready: %d of %d values, frame at %X", found, N, (unsigned)(u - G)); vhLog(l); g_ok = 1; return true;
}
// ---- superficie, bichos e barco
static bool top(V p, float* z) {  // o jogo so responde ate uns 200 m acima da agua
    for (float up : {5.f, 40.f, 120.f}) { alignas(16) float h[4] = {}; uint64_t c[2]; two({p.x, p.y, p.z + up}, c); if ((run(0x5D9D3FC0230C96F5ull, {c[0], c[1], (uint64_t)h})[0] & 0xFF) && std::isfinite(h[0]) && fabsf(h[0]) < 400) { *z = h[0]; return true; } }
    return false;
}
static void move(Ent e, V to) { uint64_t c[2]; two(to, c); run(0xF9F5FD94F97BC258ull, {e.a, e.b, c[0], c[1], 0, 0, 0, 0, f32(-1)}); }
static int g_moved = 0, g_kept = 0;
static void shoo(Ent p, V m, float z) {  // manda pra 400 m dali tudo que e bicho e esta dentro d'agua
    static Ent e[600]; int n = vhAll ? vhAll(0, e, 600) : 0; n = std::min(n, 600);
    int sent = 0; for (int i = 0; i < n && sent < 25; i++) {  // aos poucos, cardume grande nao vai tudo num quadro so
        if (e[i].a == p.a && e[i].b == p.b) continue;
        const V a = at(e[i]); const float dx = a.x - m.x, dy = a.y - m.y, d = hypotf(dx, dy); if (!world(a) || d > 140 || a.z > z - 0.02f || yes(0x566D8862467FF9E2ull, e[i])) continue;
        if (!g_mission && yes(0xB24B442EEC7E6F09ull, e[i]) && (uint32_t)run(0x5B4D4934A2E49B9Eull, {e[i].a, e[i].b})[0]) { g_kept++; continue; }  // de uma missao ou easter egg: so sai se a opcao do menu mandar
        const float l = d > 1 ? d : 1; move(e[i], {m.x + (d > 1 ? dx / l : 1) * 400, m.y + (d > 1 ? dy / l : 0) * 400, a.z}); g_moved++; sent++;
    }
}
// Em cima do barco ou do lado dele: ja limpa em volta antes de ele pular.
static bool aboard(V m) {  // qualquer barco perto, nao so o ultimo que ele usou
    static Ent e[700]; const int n = std::min(vhAll ? vhAll(1, e, 700) : 0, 700);
    for (int i = 0; i < n; i++) { const V b = at(e[i]); if (!world(b) || hypotf(b.x - m.x, b.y - m.y) > 40 || fabsf(b.z - m.z) > 15) continue; const uint64_t model = run(0x6DEF2C9A2589560Cull, {e[i].a, e[i].b})[0]; if (run(0xA48BC4EA86630383ull, {model})[0] & 0xFF) return true; }
    return false;
}
static bool boat(Ent p, V m) {
    uint64_t* r = run(0xF4F4E615D069188Dull, {}); const Ent c{r[0], r[1]}; if ((!c.a && !c.b) || !yes(0xD1F0E9882BD42914ull, c) || yes(0x18AFB44582A4E077ull, c)) return false;
    const V b = at(c); if (!world(b) || hypotf(b.x - m.x, b.y - m.y) > 1500) return false;
    const uint64_t model = run(0x6DEF2C9A2589560Cull, {c.a, c.b})[0]; if (!(run(0xA48BC4EA86630383ull, {model})[0] & 0xFF)) return false;
    run(0x61E3F9C208A4F29Dull, {p.a, p.b, c.a, c.b, (uint64_t)(uint32_t)-1}); return true;
}
static void onKey(DWORD k, WORD, BYTE, BOOL, BOOL, BOOL wasDown, BOOL isUp) {
    if (isUp || wasDown) return; const bool ctrl = GetAsyncKeyState(VK_CONTROL) & 0x8000; if ((int)k == g_kMenu && ctrl) { g_press = 4; return; }
    if (g_open) switch (k) { case VK_UP: g_press = 10; return; case VK_DOWN: g_press = 11; return; case VK_LEFT: g_press = 12; return; case VK_RIGHT: case VK_RETURN: g_press = 13; return; case VK_ESCAPE: case VK_BACK: g_press = 4; return; }
    if ((int)k == g_kMode && (GetAsyncKeyState(VK_CONTROL) & 0x8000)) { g_press = 3; return; } if (!g_in) return; if ((int)k == g_kBoat) g_press = 1; else if ((int)k == g_kMode) g_press = 2; }
static void chip(const char* s, float a) { const float sz = 0.017f, w = (vhWidth ? vhWidth(s, sz) : 0.25f) + 0.022f; const auto al = [&](uint32_t c, float k) { return c << 8 | (uint32_t)(255 * k * a); }; vhRect(0.5f - w / 2, 0.925f, w, 0.036f, al(0x0B0B10, 0.7f)); vhText(s, 0.5f, 0.933f, sz, al(0xFFFFFF, 0.95f), 1); }
// ---- menu: vidro azul, mouse ou setas. Medidas em fracao da altura da tela; a largura e corrigida pelo formato dela.
static float g_ar = 16.f / 9; static int g_sel = 0;
static float g_s = 1, g_ox = 0, g_oy = 0;  // tamanho e canto do menu na tela
static float X(float v) { return (g_ox + v * g_s) / g_ar; }
static float Y(float v) { return g_oy + v * g_s; }
static void text(const char* s, float x, float y, float size, uint32_t c, int align) { vhText(s, X(x), Y(y), size * g_s, c, align); }
static uint32_t mix(uint32_t c, float a) { return c << 8 | (uint32_t)(255 * std::clamp(a, 0.f, 1.f)); }
static void box(float x, float y, float w, float h, float rad, uint32_t c) {  // retangulo de canto redondo
    if (!vhPoly) { vhRect(X(x), Y(y), w * g_s / g_ar, h * g_s, c); return; }
    float q[56]; int n = 0; rad = std::min(rad, std::min(w, h) / 2); const float cx[4] = {x + w - rad, x + w - rad, x + rad, x + rad}, cy[4] = {y + rad, y + h - rad, y + h - rad, y + rad};
    for (int k = 0; k < 4; k++) for (int i = 0; i < 7; i++) { const float t = (k - 1 + i / 6.f) * 1.5707963f; q[n++] = X(cx[k] + cosf(t) * rad); q[n++] = Y(cy[k] + sinf(t) * rad); }
    vhPoly(q, n / 2, c);
}
static void shape(float x, float y, float s, std::initializer_list<float> p, uint32_t c) { if (!vhPoly) return; float q[64]; int n = 0; for (float v : p) { q[n] = n % 2 ? Y(y + v * s) : X(x + v * s); n++; } vhPoly(q, n / 2, c); }
static void logo(float x, float y, float r, float a) {  // meio mar escuro com a barbatana, meio mar claro com as bolhas
    float q[44]; int n = 0; for (int side = 0; side < 2; side++) { n = 0; for (int i = 0; i <= 20; i++) { const float t = (side ? -1 : 1) * 1.5707963f + i / 20.f * 3.1415927f; q[n++] = X(x + cosf(t) * r); q[n++] = Y(y + sinf(t) * r); } if (vhPoly) vhPoly(q, n / 2, mix(side ? 0x5FE3EA : 0x04202E, a)); }
    shape(x, y, r, {-0.84f, 0.32f, -0.70f, 0.02f, -0.54f, -0.22f, -0.36f, -0.38f, -0.10f, -0.46f, -0.22f, -0.28f, -0.28f, -0.08f, -0.26f, 0.12f, -0.16f, 0.32f}, mix(0xFFFFFF, a));
    box(x - 0.78f * r, y + 0.44f * r, 0.72f * r, 0.10f * r, 1, mix(0x5FE3EA, a)); box(x + 0.20f * r, y + 0.10f * r, 0.36f * r, 0.36f * r, 1, mix(0xFFFFFF, a)); box(x + 0.42f * r, y - 0.32f * r, 0.24f * r, 0.24f * r, 1, mix(0xFFFFFF, a)); box(x + 0.18f * r, y - 0.60f * r, 0.16f * r, 0.16f * r, 1, mix(0xFFFFFF, a));
    vhRect(X(x - 0.03f * r), Y(y - r), 0.06f * r * g_s / g_ar, 2 * r * g_s, mix(0xFFFFFF, a));
}
struct Row { const char *name, *value, *help; int sw; };  // sw: 0 ou 1 e chave, -1 e escolha, -2 e botao
static void save(const char* k, int v) { char b[12]; snprintf(b, sizeof b, "%d", v); WritePrivateProfileStringA("calmsea", k, b, g_ini); }
static int lightStep() { return !g_light ? 0 : g_light < 110 ? 1 : 2; }
static int menu(int press, float a) {  // desenha e devolve 1 quando pediu o barco
    const char* const water[3] = {T("normal", "normal"), T("clara", "clear"), T("aquário", "aquarium")}; const char* const lamp[3] = {T("desligada", "off"), T("suave", "soft"), T("forte", "strong")};
    const Row row[] = {
        {T("Mod ligado", "Mod on"), "", T("Liga ou desliga tudo de uma vez.|Desligado, o mar fica como o jogo fez.", "Turns everything on or off at once.|Off, the sea is just as the game made it."), g_on},
        {T("Limpar criaturas", "Clear creatures"), "", T("Tubarões, peixes e outros bichos perto de você|vão pra longe. Vale até em cima do barco.", "Sharks, fish and other animals near you|are sent far away. Also while on the boat."), g_away},
        {T("Criaturas de missão", "Mission creatures"), g_mission ? T("saem também", "cleared too") : T("ficam", "stay"), T("A missão precisa de um peixe ou tubarão?|Escolha \"ficam\", senão ela pode travar.", "Does the mission need a fish or a shark?|Pick \"stay\", or it may get stuck."), -1},
        {T("Água", "Water"), water[g_mode], T("Clara: dá pra enxergar mais longe.|Aquário: a mais limpa de todas.", "Clear: you can see further.|Aquarium: the clearest of all."), -1},
        {T("Luz em volta de você", "Light around you"), lamp[lightStep()], T("Uma luz que acompanha você no fundo escuro.|Se a tela piscar, deixe desligada.", "A light that follows you in the dark.|If the screen flickers, keep it off."), -1},
        {T("Voltar pro barco", "Back to the boat"), "", T("Tira você da água na hora.|Sem barco perto, você sobe pra superfície.", "Takes you out of the water at once.|With no boat near, you go up to the surface."), -2},
        {"", "", T("Idioma do mod: inglês ou português.", "Language of the mod: English or Portuguese."), -3}};
    const int all = sizeof row / sizeof *row, n = all - 1;  // a ultima e o idioma, que fica no alto
    const float w = 0.46f, x = 0, rh = 0.047f, head = 0.112f, help = 0.088f, foot = 0.036f, h = head + n * rh + help + foot, y = 0, pad = 0.022f, lx = w - pad - 0.088f, ly = 0.030f; g_s = 0.80f; g_ox = 0.030f; g_oy = 0.040f;
    static float mx = -1, my = -1; static bool held = true; Mouse m{sizeof m}; const bool has = vhMouse && vhMouse(&m); const bool moved = has && (fabsf(m.x - mx) > 0.0005f || fabsf(m.y - my) > 0.0005f); if (has) mx = m.x, my = m.y;
    const float ux = (m.x * g_ar - g_ox) / g_s, uy = (m.y - g_oy) / g_s; const int over = !has ? -1 : ux >= x && ux <= x + w && uy >= y + head && uy < y + head + n * rh ? (int)((uy - y - head) / rh) : ux >= lx - 0.01f && ux <= lx + 0.098f && uy >= ly - 0.01f && uy <= ly + 0.044f ? n : -1; if (moved && over >= 0) g_sel = over;
    const bool down = has && (m.buttons & 1); int step = 0; if (down && !held && over >= 0) g_sel = over, step = 1; held = down;
    if (press == 10) g_sel = (g_sel + all - 1) % all; if (press == 11) g_sel = (g_sel + 1) % all; if (press == 12 && row[g_sel].sw != -2) step = -1; if (press == 13) step = 1;
    // vidro: desfoque quando o ViceHook tem, azul transparente e um brilho no alto
    if (vhBlur) vhBlur(X(x + 0.004f), Y(y + 0.004f), (w - 0.008f) * g_s / g_ar, (h - 0.008f) * g_s, 0.014f * a, 0);
    box(x - 0.0016f, y - 0.0016f, w + 0.0032f, h + 0.0032f, 0.0196f, mix(0xBFF6FF, 0.34f * a)); box(x, y, w, h, 0.018f, mix(0x064C86, (vhBlur ? 0.58f : 0.74f) * a)); for (int i = 1; i <= 8; i++) box(x + 0.004f, y + 0.004f, w - 0.008f, head * i / 8, 0.015f, mix(0x9FEFFF, 0.026f * a));
    logo(x + pad + 0.030f, y + head / 2, 0.030f, a); text("Calm Sea", x + pad + 0.076f, y + 0.027f, 0.034f, mix(0xFFFFFF, a), 0); text(T("mergulhe sem medo", "dive without the fear"), x + pad + 0.077f, y + 0.067f, 0.0165f, mix(0xA9ECF5, a), 0);
    if (g_sel == n) box(lx - 0.0035f, ly - 0.0035f, 0.095f, 0.041f, 1, mix(0x5FE3EA, 0.55f * a));  // chave EN / PT
    box(lx, ly, 0.088f, 0.034f, 1, mix(0x02141F, 0.72f * a)); box(g_pt ? lx + 0.045f : lx + 0.003f, ly + 0.003f, 0.040f, 0.028f, 1, mix(0x35D6C8, a)); text("EN", lx + 0.0235f, ly + 0.0075f, 0.0165f, mix(g_pt ? 0xA9ECF5 : 0x02222E, a), 1); text("PT", lx + 0.0650f, ly + 0.0075f, 0.0165f, mix(g_pt ? 0x02222E : 0xA9ECF5, a), 1);
    for (int i = 0; i < n; i++) {
        const float ry = y + head + i * rh, mid = ry + rh / 2, dim = i && !g_on ? 0.45f : 1.f; const bool on = i == g_sel; if (on) box(x + 0.010f, ry + 0.002f, w - 0.020f, rh - 0.004f, 0.010f, mix(0x5FE3EA, 0.24f * a));
        text(row[i].name, x + pad, mid - 0.0125f, 0.0205f, mix(0xFFFFFF, a * dim), 0); const float rx = x + w - pad;
        if (row[i].sw >= 0) { box(rx - 0.042f, mid - 0.0115f, 0.042f, 0.023f, 1, mix(row[i].sw ? 0x35D6C8 : 0x02141F, (row[i].sw ? 1.f : 0.6f) * a * dim)); box(row[i].sw ? rx - 0.0205f : rx - 0.0400f, mid - 0.0093f, 0.0186f, 0.0186f, 1, mix(0xFFFFFF, a * dim)); }
        else if (row[i].sw == -1) text(row[i].value, rx, mid - 0.0115f, 0.0185f, mix(0x8FF3F7, a * dim), 2);
        else { box(rx - 0.034f, mid - 0.013f, 0.034f, 0.026f, 0.006f, mix(0xFFFFFF, 0.16f * a * dim)); const char k[2] = {(char)g_kBoat, 0}; text(k, rx - 0.017f, mid - 0.0112f, 0.018f, mix(0xFFFFFF, a * dim), 1); }
    }
    const float hy = y + head + n * rh + 0.010f; box(x + 0.010f, hy, w - 0.020f, help - 0.014f, 0.010f, mix(0x02141F, 0.42f * a)); char t[200]; snprintf(t, sizeof t, "%s", row[g_sel].help); char* two = strchr(t, '|'); if (two) *two++ = 0;
    text(t, x + pad, hy + 0.013f, 0.0168f, mix(0xE6FBFF, a), 0); if (two) text(two, x + pad, hy + 0.038f, 0.0168f, mix(0xE6FBFF, a), 0);
    snprintf(t, sizeof t, T("Mouse ou setas  ·  Ctrl+%c fecha", "Mouse or arrows  ·  Ctrl+%c closes"), g_kMenu); text(t, x + w / 2, y + h - 0.030f, 0.0145f, mix(0xA9ECF5, 0.85f * a), 1);
    g_s = 1; g_ox = g_oy = 0; if (has && m.inside) { const float px = m.x * g_ar; shape(px - 0.001f, m.y - 0.0018f, 0.0275f, {0, 0, 0, 0.92f, 0.24f, 0.70f, 0.66f, 0.66f}, mix(0x02141F, a)); shape(px, m.y, 0.024f, {0, 0, 0, 0.92f, 0.24f, 0.70f, 0.66f, 0.66f}, mix(0xFFFFFF, a)); }
    if (!step) return 0;
    switch (g_sel) { case 0: g_on = !g_on; save("enabled", g_on); vhLog(g_on ? "[CalmSea] on" : "[CalmSea] off"); break; case 1: g_away = !g_away; save("move_animals", g_away); break; case 2: g_mission = !g_mission; save("move_mission_animals", g_mission); break;
        case 3: g_mode = (g_mode + step + 3) % 3; save("mode", g_mode); break; case 4: { static const int v[3] = {0, 60, 150}; g_light = v[(lightStep() + step + 3) % 3]; save("light", g_light); break; } case 5: return 1; case 6: g_pt = !g_pt; WritePrivateProfileStringA("calmsea", "language", g_pt ? "pt" : "en", g_ini); break; }
    return 0;
}
static void scriptMain() {
    char s[8]; auto key = [&](const char* n, const char* d) { GetPrivateProfileStringA("calmsea", n, d, s, sizeof s, g_ini); return isalnum((unsigned char)s[0]) ? toupper((unsigned char)s[0]) : (int)d[0]; };
    g_mode = std::clamp((int)GetPrivateProfileIntA("calmsea", "mode", 2, g_ini), 0, 2); g_light = std::clamp((int)GetPrivateProfileIntA("calmsea", "light", 0, g_ini), 0, 300); g_away = GetPrivateProfileIntA("calmsea", "move_animals", 1, g_ini) != 0; g_kBoat = key("boat_key", "B"); g_kMode = key("mode_key", "N"); g_kMenu = key("menu_key", "M"); g_mission = GetPrivateProfileIntA("calmsea", "move_mission_animals", 1, g_ini) != 0;
    { char g[16]; GetPrivateProfileStringA("calmsea", "language", "en", g, sizeof g, g_ini); g_pt = !_stricmp(g, "pt"); }
    g_on = GetPrivateProfileIntA("calmsea", "enabled", 1, g_ini) != 0;
    if (vhBase) G = (uint8_t*)vhBase();
    vhKeyOn(onKey); vhLog("[CalmSea] ready (1.0.0)"); ULONGLONG scan = 0, hint = 0, check = 0, tryAt = 0, wet = 0, left = 0; uint32_t f0 = 0; ULONGLONG told = 0, shut = 0; bool was = false; char b[200]; float fade = 0; ULONGLONG lastT = GetTickCount64(); const char* say = nullptr;
    for (;;) {
        vhWait(0); const ULONGLONG now = GetTickCount64(); if (g_ok == 0 && now >= tryAt) tryAt = now + 1000, known();
        const char* const nm[3] = {T("água normal", "normal water"), T("água clara", "clear water"), T("água de aquário", "aquarium water")};
        Ent p{}; if (run(0x0430B50DC8065BD9ull, {})[0] & 0xFFFFFFFF) { uint64_t* r = run(0x6471F11FF69D8A77ull, {}); p = {r[0], r[1]}; }
        const bool under = p.a && yes(0xAC66D0CB3FDB7965ull, p), in = under || (p.a && yes(0xED6A4B3D621CD89Cull, p)); g_in = in && g_on; int press = g_press.exchange(0);
        if (press == 4) { g_open = !g_open; press = 0; if (g_open) { RECT c; if (GetClientRect(GetForegroundWindow(), &c) && c.right > 200 && c.bottom > 200) g_ar = (float)c.right / c.bottom; vhLog("[CalmSea] menu open"); } else shut = now + 300; }
        const float dt = std::min<ULONGLONG>(now - lastT, 50) / 160.f; lastT = now; fade = std::clamp(fade + (g_open ? dt : -dt), 0.f, 1.f);
        if (vhBlock && (GetAsyncKeyState(VK_CONTROL) & 0x8000)) vhBlock(g_kMenu), vhBlock(g_kMode);
        if (g_open || now < shut) { if (vhBlock) for (int k : {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_ESCAPE, VK_BACK}) vhBlock(k); if (vhBlockIn) vhBlockIn(8); }
        if (g_open) { const int act = menu(press, fade); if (press >= 10) press = 0; if (act) { g_open = false; shut = now + 300; if (in && g_on) press = 1; else say = g_on ? T("Só funciona dentro d'água", "Only works in the water") : T("Ligue o Mar Calmo primeiro", "Turn Calm Sea on first"), told = now + 3000; } }
        if (press == 3) { g_on = !g_on; WritePrivateProfileStringA("calmsea", "enabled", g_on ? "1" : "0", g_ini); told = now + 3000; say = nullptr; hint = 0; vhLog(g_on ? "[CalmSea] on" : "[CalmSea] off"); }
        if (now < told && !g_open) snprintf(b, sizeof b, say ? "%s" : "%s     Ctrl+%c  menu", say ? say : g_on ? T("Mar Calmo ligado", "Calm Sea on") : T("Mar Calmo desligado", "Calm Sea off"), g_kMenu), chip(b, std::min(1.f, (told - now) / 500.f));
        if (!g_on) { g_want = 0; wet = check = 0; was = false; continue; }  // desligado: nao mexe em nada
        if (in) wet = now;
        if (g_mode) g_level = g_mode;
        g_want = g_mode && now - wet < 1200 && wet;  // segura um pouco: na beira da agua o jogo fica dizendo entrou, saiu, entrou
        if (!in) { if (was) { was = false; left = now; snprintf(b, sizeof b, "[CalmSea] out of the water: %u frames cleared", (unsigned)(g_frames - f0)); if (g_frames - f0 > 120) vhLog(b); } check = 0;
            if (p.a && g_away && now >= scan) {
                static ULONGLONG look; static bool ab; const V m = at(p); if (now >= look) look = now + 1000, ab = world(m) && aboard(m);
                scan = now + (ab ? 250 : 1000); float z; static int state = -1; const int st = !ab ? 0 : top(m, &z) ? 2 : 1; if (st != state) { state = st; static int c; if (c++ < 30) snprintf(b, sizeof b, st == 2 ? "[CalmSea] on the boat: clearing around, surface %.1f, player %.1f" : st ? "[CalmSea] on the boat, surface not found" : "[CalmSea] no boat near", st == 2 ? z : 0.f, m.z), vhLog(b); }
                if (st == 2) { const int o = g_moved; shoo(p, m, z); static int said; if (g_moved > o && said++ < 15) snprintf(b, sizeof b, "[CalmSea] on the boat: moved %d animal(s) away", g_moved - o), vhLog(b); }
            }
            continue; }
        const V m = at(p); if (!world(m)) continue; float z = m.z; const bool sea = top(m, &z);
        if (!was) { was = true; f0 = g_frames; if (now - left > 15000) hint = now + 7000; g_moved = g_kept = 0; snprintf(b, sizeof b, "[CalmSea] in the water: mode %s, surface %s %.1f, player %.1f; game water %.2f %.2f %.2f %.2f", nm[g_mode], sea ? "at" : "?", z, m.z, (float)g_base[0], (float)g_base[1], (float)g_base[2], (float)g_base[3]); if (now - left > 5000) vhLog(b); }
        for (int q : {g_kBoat, g_kMode}) if (vhBlock) vhBlock(q);
        if (press == 2) { g_mode = (g_mode + 2) % 3; snprintf(b, sizeof b, "%d", g_mode); WritePrivateProfileStringA("calmsea", "mode", b, g_ini); hint = now + 4000; }
        if (press == 1) { if (boat(p, m)) check = now + 1500, vhLog("[CalmSea] back to the boat"); else if (sea) move(p, {m.x, m.y, z + 0.2f}), vhLog("[CalmSea] no boat near: up to the surface"); }
        if (check && now >= check) { check = 0; if (under && sea) move(p, {m.x, m.y, z + 0.2f}), vhLog("[CalmSea] could not board: up to the surface"); }
        {
            if (g_away && sea && now >= scan) { scan = now + 200; const int o = g_moved; shoo(p, m, z); static int said; if (g_moved > o && said++ < 12) { snprintf(b, sizeof b, "[CalmSea] moved %d animal(s) away", g_moved - o); vhLog(b); } static int sk; if (g_kept && sk++ < 5) snprintf(b, sizeof b, "[CalmSea] %d mission animal(s) left alone", g_kept), vhLog(b); g_kept = 0; }
            if (g_light && under) { uint64_t c[2]; two({m.x, m.y, m.z + 1.8f}, c); run(0xF206D80B2D261FB3ull, {c[0], c[1], 255, 246, 226, f32(g_mode == 2 ? 28.f : 16.f), f32(g_light * (g_mode == 2 ? 2.2f : 1.4f))}); }
        }
        if (now < told || g_open) continue;
        if (now < hint) { snprintf(b, sizeof b, "%c  %s     %c  %s     Ctrl+%c  menu", g_kBoat, T("voltar pro barco", "back to the boat"), g_kMode, nm[g_mode], g_kMenu); chip(b, std::min(1.f, (hint - now) / 600.f)); }
        else if (under) { snprintf(b, sizeof b, "%c  %s", g_kBoat, T("voltar pro barco", "back to the boat")); chip(b, 0.55f); }
    }
}
template <class T> static void bind(HMODULE h, T& f, const char* n) { f = reinterpret_cast<T>(reinterpret_cast<void*>(GetProcAddress(h, n))); }
BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module); HMODULE vh = GetModuleHandleA("ViceHook.dll"); if (!vh) return FALSE;
        bind(vh, vhRegister, "scriptRegister"); bind(vh, vhUnregister, "scriptUnregister"); bind(vh, vhWait, "scriptWait"); bind(vh, vhLog, "logLine"); bind(vh, vhInit, "nativeInit"); bind(vh, vhPush, "nativePush64"); bind(vh, vhCall, "nativeCall"); bind(vh, vhKeyOn, "keyboardHandlerRegister"); bind(vh, vhKeyOff, "keyboardHandlerUnregister");
        bind(vh, vhRect, "drawRect"); bind(vh, vhText, "drawText"); bind(vh, vhWidth, "getTextWidth"); bind(vh, vhBase, "getGameBase"); bind(vh, vhBlock, "blockGameKey"); bind(vh, vhAll, "worldGetAll"); bind(vh, vhHook, "hookInstall"); bind(vh, vhMouse, "getMouseState"); bind(vh, vhPoly, "drawPoly"); bind(vh, vhBlur, "drawBlur"); bind(vh, vhBlockIn, "blockGameInput"); g_module = module;
        if (!vhRegister || !vhUnregister || !vhWait || !vhLog || !vhInit || !vhPush || !vhCall || !vhKeyOn || !vhKeyOff || !vhRect || !vhText) return FALSE;
        GetModuleFileNameA(vh, g_ini, MAX_PATH); char* p = strrchr(g_ini, '\\'); if (!p || p - g_ini > MAX_PATH - 20) return FALSE; strcpy(p + 1, "CalmSea.ini"); vhRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) { if (vhKeyOff) vhKeyOff(onKey); if (vhUnregister) vhUnregister(module); }
    return TRUE;
}
