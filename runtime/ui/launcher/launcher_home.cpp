// The start screen's home skin (launcher_home.h): the main page laid out as a console's home menu. At the upper left
// the profile that plays, at the upper right the time and the battery; a row of square tiles, the game first (its
// picture is the player's tile.png, else splash.png, beside the executable; without one the port's logo on a blue
// tile: no art of the game ships) and empty slots after it; under them a dock of ten round buttons, and the name of
// the one with the cursor under the dock. Four dock buttons open launcher.cpp's pages (Mods, Game files, Tools,
// Settings), one its Controls tab, one quits, and four are links the player gives an address to (Online, Chat, News,
// Album: mkw.ini's HOME_LINK_* keys; Chat and News start with the project's own). A link without an address asks for
// one; Y, the E key or a right click changes or removes it. Only http and https addresses are kept or opened.
// The pages the dock opens are launcher.cpp's, in the theme's palette (launcher_look.cpp); their header and footer are
// drawn here (launcher_home_frame, _title, _foot), with the main page's own colours and hints.
//
// Every mark is drawn here: the dock's icons are this file's own line drawings (SVG text rasterised by nanosvg at the
// size the screen needs, as launcher_brand.cpp does), not a console maker's.
//
// The cursor is ImGui's keyboard and gamepad focus on invisible buttons, so the directions, A, Enter and the mouse all
// work as on the other pages; the page draws it itself, as a ring that is always there (a console's cursor does not
// hide when the mouse moves), and the mouse moves it.
//
// Test hooks: MKW_LAUNCHER_HOME_FOCUS=<0..11> puts the cursor there when the page opens (0 the game's tile, 1..10 the
// dock from the left, 11 the profile), for a shot of a label and the ring: MKW_LAUNCHER_SKIN=home
// MKW_LAUNCHER_HOME_FOCUS=9 MKW_LAUNCHER_SHOT=10. During a shot the ring does not pulse and the mouse does not move it.
#include <SDL3/SDL.h>
#include <ctype.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "imgui.h"
#include "imgui_internal.h"   // FocusItem, GetFocusID, RenderTextEllipsis, ShadeVertsLinearColorGradientKeepAlpha
#include "ui/launcher/launcher_home.h"
#include "ui/launcher/launcher_logo.h"
#include "ui/launcher/launcher_look.h"
#include "ui/menu/option_rows.h"   // opt_save_soon

// the declarations only: launcher_brand.cpp holds nanosvg's implementation
#include "../../third_party/nanosvg/nanosvg.h"
#include "../../third_party/nanosvg/nanosvgrast.h"

extern "C" {
#include "cfg.h"
#include "platform/platform.h"
#include "ui_text.h"
void rt_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
}

static const char kTitle[] = "Mario Kart World";

// A shot (launcher.cpp MKW_LAUNCHER_SHOT): the same picture every run, so nothing moves by itself.
static bool still(void) {
    static const bool shot = getenv("MKW_LAUNCHER_SHOT") != nullptr;
    return shot;
}

// ---- the two themes
struct Pal {
    ImU32 page, slot, edge;   // the window; a tile's slot and the dock; their thin outline
    ImU32 text, dim;
    ImU32 accent, ring;       // the name of what the cursor is on; the cursor's ring
    ImU32 grey;               // the dock's marks that have no colour of their own
    int shadow;               // the alpha of one layer of a tile's shadow
    bool dark;
};
// Contrast on the page (WCAG wants 4.5:1 for text, 3:1 for a mark): text 11.6:1 light and 12.1:1 dark, the accent
// 4.8:1 and 7.2:1, dim 5.0:1 and 5.3:1; the dock's grey on its pill 4.9:1 and 6.7:1.
static const Pal kLight = {IM_COL32(235, 235, 235, 255), IM_COL32(247, 247, 247, 255), IM_COL32(0, 0, 0, 16),
                           IM_COL32(45, 45, 45, 255),    IM_COL32(100, 100, 100, 255), IM_COL32(47, 95, 208, 255),
                           IM_COL32(0, 195, 227, 255),   IM_COL32(108, 108, 108, 255), 9, false};
static const Pal kDark = {IM_COL32(45, 45, 45, 255),    IM_COL32(58, 58, 58, 255),    IM_COL32(255, 255, 255, 18),
                          IM_COL32(240, 240, 240, 255), IM_COL32(160, 160, 160, 255), IM_COL32(76, 201, 240, 255),
                          IM_COL32(0, 224, 208, 255),   IM_COL32(198, 198, 198, 255), 26, true};

// MKW_HOME_THEME takes two values. Anything else (mkw.ini edited by hand, the environment) is said once in the log and
// reads as the first one, the default: never as the other by accident.
static bool second(const char *key, const char *first, const char *other, const char **warned) {
    const char *v = cfg_value(key);
    if (!strcmp(v, other)) return true;
    if (strcmp(v, first) && *warned != v) {
        rt_log("launcher: %s=%.40s is neither %s nor %s: %s", key, v, first, other, first);
        *warned = v;
    }
    return false;
}

// MKW_LAUNCHER_SKIN, by the same rule: a value that names no skin is said once and reads as classic.
LauncherSkin launcher_skin(void) {
    static const char *warned;
    const char *v = cfg_value("MKW_LAUNCHER_SKIN");
    if (!strcmp(v, "home")) return SKIN_HOME;
    if (!strcmp(v, "racing")) return SKIN_RACING;
    if (strcmp(v, "classic") && warned != v) {
        rt_log("launcher: MKW_LAUNCHER_SKIN=%.40s is not classic, home or racing: classic", v);
        warned = v;
    }
    return SKIN_CLASSIC;
}

bool launcher_home_on(void) { return launcher_skin() == SKIN_HOME; }

static const Pal &pal(void) {
    static const char *warned;
    return second("MKW_HOME_THEME", "light", "dark", &warned) ? kDark : kLight;
}

bool launcher_home_dark(void) { return pal().dark; }

ImU32 launcher_home_bg(void) { return pal().page; }

void launcher_home_backdrop(ImDrawList *dl, float w, float h) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(w, h), pal().page);
}

// c with its alpha times k.
static ImU32 fade(ImU32 c, float k) {
    ImU32 a = (c >> IM_COL32_A_SHIFT) & 0xFF;
    return (c & ~IM_COL32_A_MASK) | ((ImU32)(a * k) << IM_COL32_A_SHIFT);
}

static ImVec2 text_size(ImFont *f, const char *text) { return f->CalcTextSizeA(f->FontSize, FLT_MAX, 0, text); }

// ---- the dock's marks: 24 x 24 line drawings, white on clear, tinted when drawn
typedef HomeIcon Icon;   // launcher_home.h lists them: the racing skin draws them too

#define ICON_HEAD                                                                                                    \
    "<svg viewBox=\"0 0 24 24\" xmlns=\"http://www.w3.org/2000/svg\"><g fill=\"none\" stroke=\"#fff\" "             \
    "stroke-width=\"2\" stroke-linecap=\"round\" stroke-linejoin=\"round\">"
#define ICON_TAIL "</g></svg>"
static const char *const kIcon[ICON_COUNT] = {
    // a globe: the network
    ICON_HEAD R"(<circle cx="12" cy="12" r="9"/><ellipse cx="12" cy="12" rx="3.8" ry="9"/><path d="M3 12h18"/>)"
    ICON_TAIL,
    // a speech bubble
    ICON_HEAD R"(<path d="M6 4.5h12a2.5 2.5 0 0 1 2.5 2.5v7a2.5 2.5 0 0 1 -2.5 2.5h-6l-4.5 4v-4H6a2.5 2.5 0 0 1 )"
    R"(-2.5 -2.5V7a2.5 2.5 0 0 1 2.5 -2.5z"/>)" ICON_TAIL,
    // a page with its lines
    ICON_HEAD R"(<rect x="4" y="3.5" width="16" height="17" rx="2.5"/><path d="M8 8.5h8M8 12h8M8 15.5h4.5"/>)"
    ICON_TAIL,
    // a shopping bag
    ICON_HEAD R"(<path d="M5.5 8.5h13l1 11.5h-15z"/><path d="M8.8 8.5V7a3.2 3.2 0 0 1 6.4 0v1.5"/>)" ICON_TAIL,
    // a picture: a frame, the sun, two hills
    ICON_HEAD R"(<rect x="3" y="4.5" width="18" height="15" rx="2.5"/><circle cx="8.5" cy="9.5" r="1.6"/>)"
    R"(<path d="M4 17.5l5 -4.5l3.5 3l3 -2.5l4.5 4"/>)" ICON_TAIL,
    // a folder
    ICON_HEAD R"(<path d="M3.5 7a2 2 0 0 1 2 -2h4l2.2 2.4h6.8a2 2 0 0 1 2 2V17a2 2 0 0 1 -2 2h-13a2 2 0 0 1 -2 -2z"/>)"
    ICON_TAIL,
    // a gamepad: its body, the cross, two buttons
    ICON_HEAD R"(<rect x="2.5" y="7" width="19" height="10.5" rx="5.2"/><path d="M7.6 10.4v3.6M5.8 12.2h3.6"/>)"
    R"(<circle cx="15.4" cy="13.4" r="1.1" fill="#fff" stroke="none"/>)"
    R"(<circle cx="18" cy="11" r="1.1" fill="#fff" stroke="none"/>)" ICON_TAIL,
    // a toolbox: the case, its handle, the lid's line and the latch
    ICON_HEAD R"(<rect x="3" y="8" width="18" height="11.5" rx="2.2"/>)"
    R"(<path d="M9 8V6.2a1.2 1.2 0 0 1 1.2 -1.2h3.6a1.2 1.2 0 0 1 1.2 1.2V8M3 13h18M12 11.6v2.8"/>)" ICON_TAIL,
    // a cog: a ring with eight square teeth
    ICON_HEAD R"(<circle cx="12" cy="12" r="4.6" stroke-width="2.4"/>)"
    R"(<path stroke-width="2.8" stroke-linecap="butt" d="M18 12h3.5M16.24 16.24l2.48 2.48M12 18v3.5)"
    R"(M7.76 16.24l-2.48 2.48M6 12h-3.5M7.76 7.76l-2.48 -2.48M12 6v-3.5M16.24 7.76l2.48 -2.48"/>)" ICON_TAIL,
    // the power mark: an open circle and a stroke through its gap
    ICON_HEAD R"(<path d="M7.7 6.86A7.5 7.5 0 1 0 16.3 6.86M12 3v8.5"/>)" ICON_TAIL,
};

struct IconTex {
    SDL_Texture *tex;
    int px;
};
static IconTex g_icon[ICON_COUNT], g_mini;   // the dock's marks; the gamepad again, smaller, at the lower left

static SDL_Texture *icon_make(SDL_Renderer *ren, Icon i, int px) {
    char *text = strdup(kIcon[i]);   // nsvgParse writes into its input
    NSVGimage *img = text ? nsvgParse(text, "px", 96) : nullptr;
    free(text);
    NSVGrasterizer *rast = img && img->width > 0 ? nsvgCreateRasterizer() : nullptr;
    unsigned char *pix = rast ? (unsigned char *)malloc((size_t)px * px * 4) : nullptr;
    SDL_Texture *tex = nullptr;
    if (pix) {
        nsvgRasterize(rast, img, 0, 0, px / img->width, pix, px, px, px * 4);
        SDL_Surface *s = SDL_CreateSurfaceFrom(px, px, SDL_PIXELFORMAT_ABGR8888, pix, px * 4);
        tex = s ? SDL_CreateTextureFromSurface(ren, s) : nullptr;
        if (tex) SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
        SDL_DestroySurface(s);
    }
    free(pix);
    if (rast) nsvgDeleteRasterizer(rast);
    if (img) nsvgDelete(img);
    return tex;
}

// Icon i at px pixels square in slot: made again when the size changes (the window was resized), once, not every
// frame if it fails. 0 when it could not be made.
static ImTextureID icon(SDL_Renderer *ren, IconTex &slot, Icon i, int px) {
    if (!ren || px <= 0 || px > 512) return 0;
    if (slot.px != px) {
        if (slot.tex) SDL_DestroyTexture(slot.tex);
        slot.tex = icon_make(ren, i, px), slot.px = px;
    }
    return (ImTextureID)(intptr_t)slot.tex;
}

ImTextureID launcher_home_icon(SDL_Renderer *ren, HomeIcon i, int px) {
    return (unsigned)i < ICON_COUNT ? icon(ren, g_icon[i], i, px) : 0;
}

// icon's texture centred on c, on whole pixels: a line drawing blurs when it lands between two.
static void icon_draw(ImDrawList *dl, ImTextureID tex, ImVec2 c, int px, ImU32 col) {
    if (!tex) return;
    ImVec2 a(floorf(c.x - px * 0.5f), floorf(c.y - px * 0.5f));
    dl->AddImage(tex, a, ImVec2(a.x + px, a.y + px), ImVec2(0, 0), ImVec2(1, 1), col);
}

// ---- the game's tile picture: the player's own, looked for once
static struct {
    SDL_Texture *tex;
    int w, h;
    bool tried;
} g_pic;

static void pic_load(SDL_Renderer *ren, const char *exe_dir) {
    if (g_pic.tried || !ren || !exe_dir) return;
    g_pic.tried = true;
    static const char *const kNames[] = {"tile.png", "splash.png"};   // a square one made for it, else the backdrop's
    for (const char *name : kNames) {
        char path[1100];
        snprintf(path, sizeof path, "%s/%s", exe_dir, name);
        if (!plat_file_exists(path)) continue;
        SDL_Surface *s = SDL_LoadPNG(path);
        if (!s) {
            rt_log("launcher: %s is not a PNG SDL reads (%s): not used", name, SDL_GetError());   // and the next one
            continue;
        }
        g_pic.tex = SDL_CreateTextureFromSurface(ren, s);
        g_pic.w = s->w, g_pic.h = s->h;
        SDL_DestroySurface(s);
        if (g_pic.tex && g_pic.w > 0 && g_pic.h > 0) {
            SDL_SetTextureScaleMode(g_pic.tex, SDL_SCALEMODE_LINEAR);
            return;
        }
        if (g_pic.tex) SDL_DestroyTexture(g_pic.tex);
        g_pic.tex = nullptr;
    }
}

void launcher_home_free(void) {
    for (IconTex &i : g_icon)
        if (i.tex) SDL_DestroyTexture(i.tex), i.tex = nullptr, i.px = 0;
    if (g_mini.tex) SDL_DestroyTexture(g_mini.tex), g_mini.tex = nullptr, g_mini.px = 0;
    if (g_pic.tex) SDL_DestroyTexture(g_pic.tex);
    g_pic.tex = nullptr, g_pic.tried = false;
}

// ---- the dock
struct Dock {
    Icon icon;
    UiTextId label;
    const char *link;     // the setting that keeps the address it opens; nullptr: it does act
    HomeAction act;
    // its mark's colour on each theme, 3.2:1 or more on the pill (the white mark on the first one's disc: 4.3:1);
    // 0: the theme's grey
    ImU32 light, dark;
};
static const Dock kDock[] = {
    {ICON_GLOBE, UI_HOME_ONLINE, "MKW_HOME_LINK_ONLINE", HOME_NONE, IM_COL32(229, 53, 43, 255),
     IM_COL32(229, 53, 43, 255)},
    {ICON_CHAT, UI_HOME_CHAT, "MKW_HOME_LINK_CHAT", HOME_NONE, IM_COL32(214, 108, 8, 255),
     IM_COL32(255, 166, 64, 255)},
    {ICON_NEWS, UI_HOME_NEWS, "MKW_HOME_LINK_NEWS", HOME_NONE, IM_COL32(44, 150, 58, 255),
     IM_COL32(92, 208, 106, 255)},
    {ICON_BAG, UI_LAUNCH_MODS, nullptr, HOME_MODS, IM_COL32(232, 74, 53, 255), IM_COL32(255, 107, 87, 255)},
    {ICON_PICTURE, UI_HOME_ALBUM, "MKW_HOME_LINK_ALBUM", HOME_NONE, IM_COL32(63, 111, 217, 255),
     IM_COL32(108, 155, 255, 255)},
    {ICON_FOLDER, UI_LAUNCH_FILES, nullptr, HOME_FILES, IM_COL32(16, 140, 168, 255), IM_COL32(60, 207, 230, 255)},
    {ICON_PAD, UI_HOME_CONTROLLERS, nullptr, HOME_CONTROLS, 0, 0},
    {ICON_TOOLBOX, UI_LAUNCH_TOOLS, nullptr, HOME_TOOLS, 0, 0},
    {ICON_GEAR, UI_LAUNCH_SETTINGS, nullptr, HOME_SETTINGS, 0, 0},
    {ICON_POWER, UI_LAUNCH_QUIT, nullptr, HOME_QUIT, 0, 0},
};
static const int DOCK_N = (int)(sizeof kDock / sizeof *kDock);

// The page's own buttons, as MKW_LAUNCHER_HOME_FOCUS numbers them.
enum { IT_TILE, IT_DOCK, IT_AVATAR = IT_DOCK + DOCK_N, IT_COUNT };

// ---- the links
enum { LINK_MAX = 500 };   // bytes of an address: more than an invite or a search needs, and one line of mkw.ini

// An address SDL_OpenURL may be given: http or https with something after the scheme, no space, quote or control
// character, at most LINK_MAX bytes. Checked where a value enters (the dialog) and again before every open: mkw.ini
// can be edited by hand, and the system opens whatever scheme it is handed (a file, a program's own protocol).
static bool link_ok(const char *u) {
    if (!u) return false;
    size_t n = strlen(u), at = !SDL_strncasecmp(u, "https://", 8) ? 8 : !SDL_strncasecmp(u, "http://", 7) ? 7 : 0;
    if (!at || n <= at || n > (size_t)LINK_MAX || u[at] == '/' || u[at] == '?' || u[at] == '#') return false;
    for (const unsigned char *p = (const unsigned char *)u; *p; p++)
        if (*p <= 0x20 || *p == 0x7F || *p == '"') return false;
    return true;
}

// What the player typed, as the address to keep: trimmed, with https:// in front when it names no scheme. An empty
// field gives "" (the link is removed). false with why when what is left is not an address link_ok takes.
static bool link_clean(const char *in, char *out, size_t cap, UiTextId *why) {
    while (*in == ' ' || *in == '\t') in++;
    size_t n = strlen(in);
    while (n && (in[n - 1] == ' ' || in[n - 1] == '\t')) n--;
    out[0] = 0;
    if (!n) return true;
    size_t k = 0;   // a scheme: letters, digits, + - . and then "://" ("example.com:8080/x" has none)
    while (k < n && (isalnum((unsigned char)in[k]) || in[k] == '+' || in[k] == '-' || in[k] == '.')) k++;
    bool scheme = k > 0 && k + 3 <= n && !strncmp(in + k, "://", 3);
    int len = snprintf(out, cap, "%s%.*s", scheme ? "" : "https://", (int)n, in);
    if (len < 0 || (size_t)len >= cap || len > LINK_MAX) {
        out[0] = 0;
        *why = UI_HOME_LINK_LONG;
        return false;
    }
    if (!link_ok(out)) {
        out[0] = 0;
        *why = UI_HOME_LINK_BAD;
        return false;
    }
    return true;
}

// The address dock item d opens: the player's (mkw.ini, the environment), else the item's own, else nullptr. A stored
// value that is not an address is said in the log and counts as unset: the item then asks for one.
static const char *link_url(const Dock &d, const HomeCtx &c) {
    const char *v = cfg_get(d.link);
    if (v && *v) {
        if (link_ok(v)) return v;
        rt_log("launcher: %s is not an http(s) address: not opened", d.link);
    }
    const char *own = d.icon == ICON_CHAT ? c.chat_url : d.icon == ICON_NEWS ? c.news_url : nullptr;
    return link_ok(own) ? own : nullptr;
}

// ---- the page's state
struct Home {
    bool inited = false;
    int sel = IT_TILE;     // the button with the cursor (the ring, the label): where ImGui's focus last was among them
    bool ours = true;      // the focus is on one of them, or nowhere; false while it is on a notice's own button
    int edit = 0;          // the dock item whose address the dialog asks for
    bool edit_open = false, edit_focus = false;
    char buf[LINK_MAX + 12] = "";
    char err[240] = "";
    int want = -1;         // the button that takes ImGui's focus when it is next drawn
    int dock = IT_DOCK;    // the dock button the cursor was last on: where Down from the game's tile leads
    // A direction ImGui's own navigation may have no answer to: it links two buttons only when one lies mostly that way
    // from the other (imgui.cpp NavScoreItem: the larger of the gaps between their boxes picks the quadrant), and the
    // dock is far wider than the tile above it. By that rule Up from Settings (in a 16:9 window 0.73 of the height to
    // the tile's right and 0.10 under it) has no candidate, and in a 21:9 window neither has Down from the tile; not
    // seen on a screen yet, worked out from the layout. The button the direction was pressed on, where it should lead and the frame of
    // the press: when the focus is still there a frame later, the page moves it (item). ImGui's answer, when it has
    // one, comes first: a notice's buttons at the upper right stay reachable from the dock.
    int hop_from = -1, hop_to = -1, hop_frame = 0;
    // this frame
    int now = -1;          // the button that has ImGui's focus
    bool moved = false;    // the mouse moved: the button under it takes the focus
    bool edit_key = false; // Y or E was pressed, outside the dialog
    bool up = false, down = false;   // that direction was pressed (the keys ImGui's navigation reads)
};
static Home H;

static void home_init(void) {
    if (H.inited) return;
    H.inited = true;
    const char *e = getenv("MKW_LAUNCHER_HOME_FOCUS");
    if (!e || !*e) return;
    char *end;
    long n = strtol(e, &end, 10);
    if (end == e || *end || n < 0 || n >= IT_COUNT)
        rt_log("launcher: MKW_LAUNCHER_HOME_FOCUS=%.40s is not 0..%d: the game's tile", e, IT_COUNT - 1);
    else H.sel = (int)n;
}

struct Item {
    bool hit;       // A, Enter or a click
    bool right;     // a right click
    bool held;
    bool focused;   // ImGui's focus is on it now
    bool sel;       // it draws the cursor this frame
};

// One of the page's buttons at a, drawn by its caller: an invisible button that takes part in ImGui's navigation. up
// and down: the button those directions lead to when ImGui's navigation finds none that way (Home::hop_from); -1 none.
static Item item(int idx, const char *id, ImVec2 a, ImVec2 size, int up, int down) {
    Item it;
    ImGui::SetCursorScreenPos(a);
    // ImGui 1.91 leaves an InvisibleButton out of navigation unless asked (launcher.cpp hot_button). ImGui's own
    // cursor is hidden for it and only for it: the page draws the ring, a notice's button keeps ImGui's.
    ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0, 0, 0, 0));
    it.hit = ImGui::InvisibleButton(id, size, ImGuiButtonFlags_EnableNav);
    ImGui::PopStyleColor();
    bool over = ImGui::IsItemHovered();
    if (over) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);   // it can be clicked
    it.right = ImGui::IsItemClicked(ImGuiMouseButton_Right);
    it.held = ImGui::IsItemActive();
    it.focused = ImGui::IsItemFocused();
    if (it.focused) {
        H.now = idx;
        if (H.want == idx) H.want = -1;
        int frame = ImGui::GetFrameCount();
        if (H.hop_from == idx && frame == H.hop_frame + 1) H.want = H.hop_to;   // ImGui did not move it: the page does
        int to = H.up ? up : H.down ? down : -1;
        if (to >= 0) H.hop_from = idx, H.hop_to = to, H.hop_frame = frame;
    } else if (idx == H.want || (over && H.moved)) {
        // The focus comes to the button the page asks for, and follows the mouse when it moves (not while it rests:
        // a pointer left over a button would take the cursor back from the directions). It lands on the next frame.
        ImGui::FocusItem();
        if (idx == H.want) H.want = -1;
    }
    // ImGui presses the focused button with the gamepad's top button too (its "text input" press, as Enter is on the
    // keyboard); here that button edits a link, so it never presses
    if (it.hit && ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false)) it.hit = false;
    it.sel = H.ours && idx == H.sel;
    return it;
}

// A soft shadow under a rounded rectangle: three wider, lower, fainter copies of it (ImGui has no blur).
static void shadow(ImDrawList *dl, ImVec2 a, ImVec2 b, float r, float s, int alpha) {
    for (int k = 3; k >= 1; k--) {
        float g = k * 2.5f * s;
        dl->AddRectFilled(ImVec2(a.x - g * 0.4f, a.y + g * 0.3f), ImVec2(b.x + g * 0.4f, b.y + g * 1.3f),
                          IM_COL32(0, 0, 0, alpha), r + g);
    }
}

// ---- the upper corners
// The profile's colour, from its name: the same profile keeps its colour, two profiles rarely share one.
static ImU32 name_colour(const char *name) {
    uint32_t hash = 2166136261u;   // FNV-1a
    for (const unsigned char *p = (const unsigned char *)name; *p; p++) hash = (hash ^ *p) * 16777619u;
    return ImColor::HSV((float)(hash % 360) / 360.0f, 0.62f, 0.78f);
}

// The first UTF-8 character of name, upper case when it is ASCII (launcher.cpp profile_chip).
static void initial(const char *name, char out[5]) {
    unsigned char c0 = (unsigned char)name[0];
    int n = c0 < 0x80 ? 1 : c0 < 0xE0 ? 2 : c0 < 0xF0 ? 3 : 4;
    memset(out, 0, 5);
    for (int i = 0; i < n && name[i]; i++) out[i] = name[i];
    if (c0 < 0x80) out[0] = (char)toupper(c0);
}

ImU32 launcher_home_avatar(const char *name, char letter[5]) {
    initial(name, letter);
    return name_colour(name);
}

// The local time as HH:MM, read once a second.
static const char *clock_text(void) {
    static char text[16];
    static double at = -1e9;
    double now = ImGui::GetTime();
    if (now - at < 1) return text;
    at = now;
    SDL_Time t;
    SDL_DateTime d;
    if (SDL_GetCurrentTime(&t) && SDL_TimeToDateTime(t, &d, true))
        snprintf(text, sizeof text, "%02d:%02d", d.hour, d.minute);
    else text[0] = 0;
    return text;
}

// The computer's battery, asked every five seconds; false on one without a battery (nothing is shown then).
static bool battery(int *percent, bool *charging) {
    static double at = -1e9;
    static int pct = -1;
    static SDL_PowerState state = SDL_POWERSTATE_UNKNOWN;
    double now = ImGui::GetTime();
    if (now - at >= 5) at = now, state = SDL_GetPowerInfo(nullptr, &pct);
    if (pct < 0 || (state != SDL_POWERSTATE_ON_BATTERY && state != SDL_POWERSTATE_CHARGING &&
                    state != SDL_POWERSTATE_CHARGED))
        return false;
    *percent = pct > 100 ? 100 : pct;
    *charging = state != SDL_POWERSTATE_ON_BATTERY;
    return true;
}

// At the upper right, from the right: the battery with its percentage, then the time. No network mark: the start
// screen does not know the network's state, and a mark that is always lit says nothing.
static void status(ImDrawList *dl, const Pal &P, const HomeCtx &c) {
    float s = c.scale, right = c.w * 0.962f, cy = c.h * 0.107f, fs = c.head->FontSize;
    int pct;
    bool charging;
    if (battery(&pct, &charging)) {
        float bw = fs * 1.0f, bh = fs * 0.5f, nub = 3 * s, in = 3.5f * s;
        ImVec2 a(right - nub - bw, cy - bh * 0.5f), b(right - nub, cy + bh * 0.5f);
        dl->AddRect(a, b, P.text, 3 * s, 0, 2 * s);
        dl->AddRectFilled(ImVec2(b.x + s, cy - bh * 0.2f), ImVec2(b.x + nub, cy + bh * 0.2f), P.text, s);
        ImU32 fill = charging ? IM_COL32(61, 174, 73, 255) : pct <= 15 ? IM_COL32(229, 53, 43, 255) : P.text;
        float full = bw - 2 * in;
        if (pct > 0)
            dl->AddRectFilled(ImVec2(a.x + in, a.y + in), ImVec2(a.x + in + full * (float)pct / 100.0f, b.y - in),
                              fill, s);
        char text[16];
        snprintf(text, sizeof text, "%d%%", pct);
        ImVec2 ts = text_size(c.head, text);
        right = a.x - 10 * s - ts.x;
        dl->AddText(c.head, fs, ImVec2(right, cy - fs * 0.5f), P.text, text);
        right -= 26 * s;
    }
    const char *now = clock_text();
    ImVec2 ts = text_size(c.head, now);
    dl->AddText(c.head, fs, ImVec2(right - ts.x, cy - fs * 0.5f), P.text, now);
}

// ---- the game's tile
static void game_tile(ImDrawList *dl, const HomeCtx &c, ImVec2 a, ImVec2 b, float rad, bool held) {
    float s = c.scale, side = b.x - a.x;
    // not ready: darker, the state on it; held: a little darker, the press seen
    int dimmed = !c.ready ? 120 : held ? 212 : 255;
    if (g_pic.tex) {   // the player's picture, its middle square (a wide splash.png keeps its centre)
        ImVec2 u0(0, 0), u1(1, 1);
        if (g_pic.w > g_pic.h) u0.x = (1 - (float)g_pic.h / g_pic.w) * 0.5f, u1.x = 1 - u0.x;
        else if (g_pic.h > g_pic.w) u0.y = (1 - (float)g_pic.w / g_pic.h) * 0.5f, u1.y = 1 - u0.y;
        dl->AddImageRounded((ImTextureID)(intptr_t)g_pic.tex, a, b, u0, u1, IM_COL32(dimmed, dimmed, dimmed, 255),
                            rad);
    } else {   // the port's own: its logo and the title on a blue tile, lighter than the logo's square
        int v0 = dl->VtxBuffer.Size;
        dl->AddRectFilled(a, b, IM_COL32_WHITE, rad);
        ImGui::ShadeVertsLinearColorGradientKeepAlpha(dl, v0, dl->VtxBuffer.Size, a, ImVec2(a.x, b.y),
                                                      IM_COL32(96, 164, 255, 255), IM_COL32(40, 96, 220, 255));
        float mark = side * 0.40f;
        launcher_logo(dl, ImVec2(a.x + (side - mark) * 0.5f, a.y + side * 0.19f), mark);
        ImVec2 ts = text_size(c.item, kTitle);
        dl->AddText(c.item, c.item->FontSize, ImVec2(a.x + (side - ts.x) * 0.5f, a.y + side * 0.68f), IM_COL32_WHITE,
                    kTitle);
        if (dimmed < 255) dl->AddRectFilled(a, b, IM_COL32(0, 0, 0, 255 - dimmed), rad);
    }
    if (c.ready || !c.state_text || !*c.state_text) return;
    // why it does not play, on the tile in the warning's colour: cut with an ellipsis when it is wider than the tile
    float pad = 10 * s, lh = ImGui::GetTextLineHeight(), bh = lh + 10 * s;
    float bw = fminf(ImGui::CalcTextSize(c.state_text).x + 2 * pad + 2 * s, side - 2 * pad);
    ImVec2 ba(a.x + pad, b.y - pad - bh), bb(ba.x + bw, ba.y + bh);
    dl->AddRectFilled(ba, bb, IM_COL32(240, 178, 74, 255), bh * 0.5f);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 30, 10, 255));   // 8.7:1 on the amber
    ImGui::RenderTextEllipsis(dl, ImVec2(ba.x + pad, ba.y + 5 * s), ImVec2(bb.x - pad, bb.y), bb.x - pad, bb.x - pad,
                              c.state_text, nullptr, nullptr);
    ImGui::PopStyleColor();
}

// ---- a link's address
static void link_edit(int i) {
    const char *v = cfg_get(kDock[i].link);   // the player's own, also one that is not an address: to correct it
    snprintf(H.buf, sizeof H.buf, "%s", v ? v : "");
    H.err[0] = 0;
    H.edit = i;
    H.edit_open = true;
}

// The dialog that asks for a dock link's address, over the page: a field, OK and Cancel. OK keeps what link_clean
// makes of the field (empty: the key leaves mkw.ini and the item's own address, if it has one, is back); anything
// else stays in the field with the reason under it. Enter is OK, Esc or B Cancel.
static void link_dialog(const HomeCtx &c) {
    if (H.edit_open) {
        ImGui::OpenPopup("##home_link");
        H.edit_open = false;
        H.edit_focus = true;
    }
    float s = c.scale;
    ImGui::SetNextWindowPos(ImVec2(c.w * 0.5f, c.h * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("##home_link", nullptr,
                                ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar |
                                    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings))
        return;
    const Dock &d = kDock[H.edit];
    char ask[240];
    snprintf(ask, sizeof ask, menu_text(UI_HOME_LINK_ASK), menu_text(d.label));
    ImGui::TextUnformatted(ask);
    const char *own = d.icon == ICON_CHAT ? c.chat_url : d.icon == ICON_NEWS ? c.news_url : nullptr;
    ImGui::SetNextItemWidth(fminf(640 * s, c.w * 0.8f));
    if (H.edit_focus) {   // the field takes the keys at once (and Steam's on-screen keyboard comes up for it)
        ImGui::SetKeyboardFocusHere();
        H.edit_focus = false;
    }
    bool enter = ImGui::InputTextWithHint("##url", link_ok(own) ? own : "https://", H.buf, sizeof H.buf,
                                          ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
    ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(LOOK_DIM), "%s", menu_text(UI_HOME_LINK_HINT));
    if (H.err[0]) ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(LOOK_BAD), "%s", H.err);
    bool ok = ImGui::Button(menu_text(UI_MOD_OK));
    ImGui::SameLine();
    bool cancel = ImGui::Button(menu_text(UI_LAUNCH_CANCEL));
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false))
        cancel = true;
    if (ok || enter) {
        char url[LINK_MAX + 12];
        UiTextId why = UI_HOME_LINK_BAD;
        if (link_clean(H.buf, url, sizeof url, &why)) {
            if (url[0]) {
                cfg_set(d.link, url);
            } else {
                const char *key = d.link + 4;   // cfg_reset takes the name without MKW_
                cfg_reset(&key, 1);
            }
            opt_save_soon();   // mkw.ini is written by the start screen's own save (launcher.cpp opt_save_tick)
            ImGui::CloseCurrentPopup();
        } else {
            snprintf(H.err, sizeof H.err, "%s", menu_text(why));
            H.edit_focus = true;   // back in the field, to correct it
        }
    } else if (cancel) {
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

// A hint at the lower right, ending at right: the button's letter in a disc, then what it does. Returns where it
// starts, for the next one to its left.
static float hint(ImDrawList *dl, const Pal &P, float right, float cy, float s, const char *key, const char *text) {
    ImVec2 ts = ImGui::CalcTextSize(text), ks = ImGui::CalcTextSize(key);
    float r = ImGui::GetFontSize() * 0.54f, x = right - ts.x;
    dl->AddText(ImVec2(x, cy - ts.y * 0.5f), P.text, text);
    ImVec2 kc(x - 9 * s - r, cy);
    dl->AddCircleFilled(kc, r, P.text, 0);
    dl->AddText(ImVec2(kc.x - ks.x * 0.5f, kc.y - ks.y * 0.5f), P.page, key);
    return kc.x - r;
}

// ---- the other pages' chrome (launcher.cpp panel_begin and panel_back_row, launcher_browse.cpp)
// The lines run between the main page's side margins (its hints end at 0.962 of the width); the title starts a
// little inside them, and the contents never left of the title. The header is 92 px high at 1080 lines, so the
// contents start where the classic page's do under its title, give or take 8 px.
static float chrome_edge(float w) { return 0.038f * w; }
static const float kHeadH = 92;

float launcher_home_left(float w, float s) { return floorf(chrome_edge(w) + 24 * s); }

void launcher_home_frame(float w, float s, ImVec2 *pos, ImVec2 *size, ImVec2 *pad) {
    // The window takes the whole width, since the bottom row's button stands under the title, outside the column
    // (ImGui clips a window's items to it); the column's margin becomes padding.
    pad->x = fmaxf(pad->x + pos->x, launcher_home_left(w, s));
    pos->x = 0;
    size->x = w;
    // 35 under the bottom row, which is 60 high: its middle is at 0.94 of the height, where the main page's hints
    // are, so "A OK" does not move when a page opens
    pad->y = 35 * s;
}

// One of the two lines: thin, in the text's colour thinned, so it divides without weighing as much as the title.
static void chrome_line(ImDrawList *dl, const Pal &P, float w, float y, float s) {
    float x0 = floorf(chrome_edge(w)), t = fmaxf(1.0f, roundf(s));
    dl->AddRectFilled(ImVec2(x0, floorf(y)), ImVec2(w - x0, floorf(y) + t), fade(P.text, 0.42f));
}

// The font of the atlas for text size px high (launcher_race.cpp atlas_font, by the same rule): the smallest that is
// at least that large, else the largest. The file browser has no font of its own to give.
static ImFont *chrome_font(float size) {
    ImFont *best = nullptr;
    for (ImFont *f : ImGui::GetIO().Fonts->Fonts) {
        bool better = !best || (best->FontSize < size ? f->FontSize > best->FontSize
                                                      : f->FontSize >= size && f->FontSize < best->FontSize);
        if (better) best = f;
    }
    return best;
}

void launcher_home_title(ImDrawList *dl, float w, float s, const char *title, const char *note) {
    const Pal &P = pal();
    float head = roundf(kHeadH * s), x = launcher_home_left(w, s), right = w - floorf(chrome_edge(w));
    if (note && *note) {   // at the header's right end, in the dim colour
        ImVec2 ns = ImGui::CalcTextSize(note);
        dl->AddText(ImVec2(right - ns.x, floorf((head - ns.y) * 0.5f + 4 * s)), P.dim, note);
        right -= ns.x + 32 * s;
    }
    // upright, in the largest face scaled down (a smaller one scaled up blurs); a title too wide for the header (a
    // translation, the browser's request in a narrow window) is drawn smaller
    float size = 44 * s;
    ImFont *f = chrome_font(size);
    float tw = f->CalcTextSizeA(size, FLT_MAX, 0, title).x, max_w = right - x;
    if (tw > max_w && max_w > 0) size = fmaxf(size * 0.5f, size * max_w / tw);
    dl->AddText(f, size, ImVec2(x, floorf((head - size) * 0.5f + 2 * s)), P.text, title);
    chrome_line(dl, P, w, head, s);
    ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(1, fmaxf(0.0f, head + 8 * s - at.y)));
}

void launcher_home_foot(ImDrawList *dl, float w, float s, float top, float row_h, const char *back, const char *ok) {
    const Pal &P = pal();
    chrome_line(dl, P, w, top - 12 * s, s);   // half way between the contents and the row (launcher.cpp panel_begin)
    float cy = floorf(top + row_h * 0.5f), right = w - floorf(chrome_edge(w));
    if (ok) right = hint(dl, P, right, cy, s, "A", ok) - 24 * s;
    if (back) hint(dl, P, right, cy, s, "B", back);
}

// ---- the page
HomeAction launcher_home_page(const HomeCtx &c) {
    home_init();
    pic_load(c.ren, c.exe_dir);
    const Pal &P = pal();
    const float w = c.w, h = c.h, s = c.scale;
    HomeAction act = HOME_NONE;
    ImGuiIO &io = ImGui::GetIO();

    // One window over the whole page, as launcher.cpp's main page: the cursor goes from the dock to a notice's buttons
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##home", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar();   // here, not after End: the link's dialog opens inside and keeps the style's own padding
    ImDrawList *dl = ImGui::GetWindowDrawList();

    bool dialog = ImGui::IsPopupOpen("##home_link");
    bool keys = !dialog && !io.WantTextInput;   // the page's own keys: not while the dialog's field takes them
    H.now = -1;
    if (c.take_focus) H.want = H.sel;   // the page was just opened: the cursor back where it was
    H.moved = !still() && (io.MouseDelta.x != 0 || io.MouseDelta.y != 0);
    H.edit_key = keys && (ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false) || ImGui::IsKeyPressed(ImGuiKey_E, false));
    H.up = keys && (ImGui::IsKeyPressed(ImGuiKey_UpArrow, false) ||
                    ImGui::IsKeyPressed(ImGuiKey_GamepadDpadUp, false) ||
                    ImGui::IsKeyPressed(ImGuiKey_GamepadLStickUp, false));
    H.down = keys && (ImGui::IsKeyPressed(ImGuiKey_DownArrow, false) ||
                      ImGui::IsKeyPressed(ImGuiKey_GamepadDpadDown, false) ||
                      ImGui::IsKeyPressed(ImGuiKey_GamepadLStickDown, false));
    // the cursor: a ring a little outside what it is on, breathing slowly
    float ring_w = 3 * s, ring_off = 4 * s + ring_w * 0.5f;
    ImU32 ring = fade(P.ring, still() ? 1.0f : 0.80f + 0.20f * sinf((float)ImGui::GetTime() * 3.2f));
    float label_fs = c.item->FontSize;

    // ---- upper left: the profile that plays; it opens the Profiles page
    {
        float r = 0.039f * h;
        ImVec2 ctr(0.062f * w, 0.107f * h);
        Item it = item(IT_AVATAR, "##avatar", ImVec2(ctr.x - r, ctr.y - r), ImVec2(r * 2, r * 2), -1, IT_TILE);
        const char *name = c.player && *c.player ? c.player : "?";
        char letter[5];
        initial(name, letter);
        dl->AddCircleFilled(ctr, r + 2.5f * s, IM_COL32(0, 0, 0, P.dark ? 70 : 28), 0);   // its edge on a light page
        dl->AddCircleFilled(ctr, r, name_colour(name), 0);
        dl->AddCircle(ctr, r - s, IM_COL32(255, 255, 255, it.held ? 150 : 235), 0, 2 * s);
        ImVec2 ts = text_size(c.head, letter);
        dl->AddText(c.head, c.head->FontSize, ImVec2(ctr.x - ts.x * 0.5f, ctr.y - ts.y * 0.5f), IM_COL32_WHITE,
                    letter);
        if (it.sel) {
            dl->AddCircle(ctr, r + ring_off, ring, 0, ring_w);
            dl->AddText(c.item, label_fs, ImVec2(ctr.x + r + 16 * s, ctr.y - label_fs * 0.5f), P.accent, name);
        }
        if (it.hit) act = HOME_PLAYERS;
    }
    status(dl, P, c);

    // ---- the tiles: the game, then empty slots to the window's right edge, the last one cut by it
    {
        float side = 0.355f * h, gap = 0.02f * h, rad = 0.02f * h;
        ImVec2 first(0.085f * w, 0.455f * h - side * 0.5f);
        for (int i = 0; i < 32 && first.x + i * (side + gap) < w; i++) {
            ImVec2 a(first.x + i * (side + gap), first.y), b(a.x + side, a.y + side);
            shadow(dl, a, b, rad, s, P.shadow);
            if (i) {
                dl->AddRectFilled(a, b, P.slot, rad);
                dl->AddRect(a, b, P.edge, rad, 0, s);
                continue;
            }
            Item it = item(IT_TILE, "##tile", a, ImVec2(side, side), IT_AVATAR, H.dock);
            game_tile(dl, c, a, b, rad, it.held);
            if (it.sel) {
                dl->AddRect(ImVec2(a.x - ring_off, a.y - ring_off), ImVec2(b.x + ring_off, b.y + ring_off), ring,
                            rad + ring_off, 0, ring_w);
                dl->AddText(c.item, label_fs, ImVec2(a.x, a.y - label_fs - 0.022f * h), P.accent, kTitle);
            }
            if (it.hit) act = HOME_PLAY;
        }
    }

    // ---- the dock: a pill with its ten round buttons, the name of the one with the cursor under it
    bool on_link = false;   // the cursor is on a link: the hint for changing its address shows
    float foot_y = 0.94f * h;
    {
        float btn = 0.085f * h, pill_h = 0.12f * h, inset = (pill_h - btn) * 0.5f, cy = 0.775f * h;
        // 0.11 of the height between two buttons, less in a window too narrow for it (a tall one)
        float pitch = fminf(0.11f * h, (w * 0.94f - btn - 2 * inset) / (DOCK_N - 1));
        float pill_w = (DOCK_N - 1) * pitch + btn + 2 * inset;
        ImVec2 pa((w - pill_w) * 0.5f, cy - pill_h * 0.5f), pb(pa.x + pill_w, cy + pill_h * 0.5f);
        shadow(dl, pa, pb, pill_h * 0.5f, s, P.shadow);
        dl->AddRectFilled(pa, pb, P.slot, pill_h * 0.5f);
        dl->AddRect(pa, pb, P.edge, pill_h * 0.5f, 0, s);
        for (int i = 0; i < DOCK_N; i++) {
            const Dock &d = kDock[i];
            ImVec2 ctr(pa.x + inset + btn * 0.5f + i * pitch, cy);
            float r = btn * 0.5f;
            ImGui::PushID(i);
            Item it = item(IT_DOCK + i, "##dock", ImVec2(ctr.x - r, ctr.y - r), ImVec2(btn, btn), IT_TILE, -1);
            ImGui::PopID();
            // the first one is a disc in its colour with a white mark, as a console's own service is; the others are
            // marks in their colour on the pill
            bool disc = i == 0;
            ImU32 col = d.light ? (P.dark ? d.dark : d.light) : P.grey;
            if (disc) dl->AddCircleFilled(ctr, r, it.held ? fade(col, 0.82f) : col, 0);
            else if (it.held) dl->AddCircleFilled(ctr, r, fade(P.text, 0.10f), 0);
            int px = (int)roundf(btn * (disc ? 0.56f : 0.62f));
            icon_draw(dl, icon(c.ren, g_icon[d.icon], d.icon, px), ctr, px, disc ? IM_COL32_WHITE : col);
            if (it.sel) {
                dl->AddCircle(ctr, r + ring_off, ring, 0, ring_w);
                const char *label = menu_text(d.label);
                ImVec2 ts = text_size(c.item, label);
                float edge = 0.03f * w, x = fminf(fmaxf(ctr.x - ts.x * 0.5f, edge), w - edge - ts.x);
                dl->AddText(c.item, label_fs, ImVec2(x, pb.y + 0.014f * h), P.accent, label);
                on_link = d.link != nullptr;
            }
            if (!d.link) {
                if (it.hit) act = d.act;
            } else if (it.right || (it.focused && H.edit_key)) {
                link_edit(i);
            } else if (it.hit) {
                const char *url = link_url(d, c);
                if (!url) link_edit(i);   // no address yet: ask for one
                else if (!SDL_OpenURL(url)) rt_log("launcher: %s could not be opened: %s", d.link, SDL_GetError());
            }
        }
    }

    // ---- lower left: the gamepads SDL sees; lower right: what the buttons do
    {
        int px = (int)roundf(0.05f * h);
        float x = 0.04f * w;
        ImU32 col = c.pads > 0 ? P.text : P.dim;
        icon_draw(dl, icon(c.ren, g_mini, ICON_PAD, px), ImVec2(x + px * 0.5f, foot_y), px, col);
        char n[16];
        snprintf(n, sizeof n, "%d", c.pads < 0 ? 0 : c.pads);
        dl->AddText(ImVec2(x + px + 8 * s, foot_y - ImGui::GetTextLineHeight() * 0.5f), col, n);
        // the letters as an Xbox pad names them, as the start screen's other hints do ("Enter or A")
        float left = hint(dl, P, 0.962f * w, foot_y, s, "A", menu_text(UI_MOD_OK));
        if (on_link) hint(dl, P, left - 24 * s, foot_y, s, "Y", menu_text(UI_HOME_LINK_EDIT));
    }

    // ---- launcher.cpp's notices, at the upper right under the time, over the empty slots
    if (c.notices) {
        float nw = fminf(460 * s, w * 0.42f);
        c.notices(0.962f * w - nw, 0.107f * h + 0.039f * h + 26 * s, nw);
    }

    link_dialog(c);
    if (H.now >= 0) H.sel = H.now;
    if (H.sel >= IT_DOCK && H.sel < IT_DOCK + DOCK_N) H.dock = H.sel;
    // the ring shows unless ImGui's focus is on something that is not the page's (a notice's button, which has ImGui's
    // own cursor): two cursors on one page read as two selections
    H.ours = H.now >= 0 || !ImGui::GetFocusID() || ImGui::IsPopupOpen("##home_link");
    ImGui::End();
    return act;
}
