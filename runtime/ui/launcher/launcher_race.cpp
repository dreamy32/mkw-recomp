// The start screen's racing skin (launcher_race.h): the main page as an arcade kart racer's menu. Everything on it is
// a parallelogram leaning right, drawn here with ImDrawList: shapes, colours and motion only, no art, mark or typeface
// of any game or console. Over a blue backdrop (the player's splash.png under a blue veil when there is one) with a
// chequered band, three speed stripes and a chequered strip along the bottom edge:
//   upper left   the port's logo, the title and the subtitle
//   left         the menu, a stack of cards along one slanted line: Play (red, the largest), then Settings, Game files,
//                Mods and Tools (white, each with its colour's tab), Quit small and apart
//   right        one panel with three rows: the profile that plays, the four controller places (lit for the gamepads
//                SDL sees) and the game files' state
//   bottom       the keys, the version, and the project's GitHub and Discord marks
// The icons are the home skin's (launcher_home_icon), the two marks launcher_brand.cpp's.
// The other pages are launcher.cpp's, in this skin's palette (launcher_look.cpp); their chrome is drawn here
// (launcher_race_slab, launcher_race_title): the same backdrop, a navy slab and the title on a yellow tab.
//
// The cursor is ImGui's keyboard and gamepad focus on invisible buttons, as on the home skin (launcher_home.cpp item,
// whose way this copies): the page draws it itself, a yellow outline with a glow on a card that slides to the right,
// it is always there and the mouse moves it. Where a direction leads is the page's own answer (route), not ImGui's
// scoring. During a shot (MKW_LAUNCHER_SHOT) nothing moves by itself.
//
// Test: MKW_LAUNCHER_SKIN=racing MKW_LAUNCHER_SHOT=<frame> for the page at rest, or a scripted run for its input
// (launcher_script.cpp): MKW_LAUNCHER_SKIN=racing MKW_LAUNCHER_MAIN=1 MKW_LAUNCHER_HIDDEN=1
// MKW_LAUNCHER_INPUT="30:key=down;40:key=right;50:shot=panel;60:quit".
#include <SDL3/SDL.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "imgui.h"
#include "imgui_internal.h"   // FocusItem, GetFocusID, NavMoveRequestCancel, ImGuiContext's move request
#include "ui/launcher/launcher_backdrop.h"
#include "ui/launcher/launcher_brand.h"
#include "ui/launcher/launcher_logo.h"
#include "ui/launcher/launcher_race.h"

extern "C" {
#include "ui_text.h"
void rt_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
extern const char rt_port_version[];
}

static const char kTitle[] = "Mario Kart World";

// How far a shape's top edge is to the right of its bottom edge, per unit of height: every card, tab, chip and line of
// text leans by it, so the page reads as one sheet seen at speed.
static const float kLean = 0.22f;

// Contrast (WCAG: 4.5:1 for text, 3:1 for large text and marks): white on the backdrop 5.0:1 at its top and 9.1:1 at
// its bottom, on the red card 4.4:1 (the Play label is large); the ink on a white card 16:1, on a yellow chip 11:1;
// the amber on the dark Play card 8:1.
static const ImU32 kSkyTop = IM_COL32(30, 107, 224, 255), kSkyLow = IM_COL32(14, 63, 168, 255);
static const ImU32 kYellow = IM_COL32(255, 210, 30, 255), kRed = IM_COL32(232, 38, 43, 255);
static const ImU32 kInk = IM_COL32(20, 33, 61, 255), kNavy = IM_COL32(10, 30, 90, 255);
static const ImU32 kAmber = IM_COL32(255, 197, 61, 255), kGreen = IM_COL32(72, 222, 128, 255);
static const ImU32 kShadow = IM_COL32(0, 0, 0, 90);   // a card's drop shadow: black at 35 %

// A shot (launcher.cpp MKW_LAUNCHER_SHOT): the same picture every run, so nothing moves by itself.
static bool still(void) {
    static const bool shot = getenv("MKW_LAUNCHER_SHOT") != nullptr;
    return shot;
}

bool launcher_race_on(void) { return launcher_skin() == SKIN_RACING; }

ImU32 launcher_race_bg(void) { return IM_COL32(22, 85, 196, 255); }   // the backdrop's middle

// Nothing yet: the icons are launcher_home.cpp's, the marks launcher_brand.cpp's and the picture
// launcher_backdrop.cpp's, each freed there. launcher.cpp calls it all the same, so a texture this skin gets later is
// freed without a change to that file.
void launcher_race_free(void) {}

// c with its alpha times k.
static ImU32 fade(ImU32 c, float k) {
    ImU32 a = (c >> IM_COL32_A_SHIFT) & 0xFF;
    return (c & ~IM_COL32_A_MASK) | ((ImU32)(a * k) << IM_COL32_A_SHIFT);
}

// c with its red, green and blue times k (a card while it is held).
static ImU32 shade(ImU32 c, float k) {
    ImVec4 v = ImGui::ColorConvertU32ToFloat4(c);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(v.x * k, v.y * k, v.z * k, v.w));
}

// ---- the leaning shapes
// A parallelogram: its top edge starts at (x, y) and is wd long, its bottom edge is hgt lower and kLean * hgt further
// left.
struct Para {
    float x, y, wd, hgt;
};

// The point u along and v down p, each 0..1.
static ImVec2 at(const Para &p, float u, float v) {
    return ImVec2(p.x + u * p.wd - kLean * v * p.hgt, p.y + v * p.hgt);
}

// The part of p from (u0, v0) to (u1, v1): a parallelogram too, its edges parallel to p's.
static Para part(const Para &p, float u0, float v0, float u1, float v1) {
    return {p.x + u0 * p.wd - kLean * v0 * p.hgt, p.y + v0 * p.hgt, (u1 - u0) * p.wd, (v1 - v0) * p.hgt};
}

// p with every edge g further out.
static Para grown(const Para &p, float g) { return {p.x + kLean * g - g, p.y - g, p.wd + 2 * g, p.hgt + 2 * g}; }

static Para moved(const Para &p, float dx, float dy) { return {p.x + dx, p.y + dy, p.wd, p.hgt}; }

static void fill(ImDrawList *dl, const Para &p, ImU32 col) {
    dl->AddQuadFilled(at(p, 0, 0), at(p, 1, 0), at(p, 1, 1), at(p, 0, 1), col);
}

static void outline(ImDrawList *dl, const Para &p, ImU32 col, float thick) {
    dl->AddQuad(at(p, 0, 0), at(p, 1, 0), at(p, 1, 1), at(p, 0, 1), col, thick);
}

// A chevron pointing right, r high above and under its middle ctr, leaning as the rest.
static void chevron(ImDrawList *dl, ImVec2 ctr, float r, ImU32 col, float thick) {
    ImVec2 v[3] = {ImVec2(ctr.x - r * 0.45f + r * kLean, ctr.y - r), ImVec2(ctr.x + r * 0.45f, ctr.y),
                   ImVec2(ctr.x - r * 0.45f - r * kLean, ctr.y + r)};
    dl->AddPolyline(v, 3, col, 0, thick);
}

// ---- the leaning text
enum { TEXT_SHADOW = 1, TEXT_BOLD = 2 };

// The start screen's font for text size px high: the smallest of its three that is at least that large (a glyph scaled
// down stays sharp, scaled up it blurs), else the largest.
static ImFont *font_for(const HomeCtx &c, float size) {
    if (c.item->FontSize >= size) return c.item;
    if (c.head->FontSize >= size) return c.head;
    return c.big ? c.big : c.head;
}

// Text as an italic. The start screen loads one face, Roboto Medium upright (and its fallbacks for the scripts of the
// 21 menu languages), so there is no italic to pick: the upright glyphs AddText appends are sheared instead, each
// vertex moved right by its height above the middle of the line times kLean (around the middle, so the text stays
// centred where it was put). No upper case is forced for the same reason: most of those scripts have none.
static void lean_text(ImDrawList *dl, ImFont *f, float size, ImVec2 p, ImU32 col, const char *text, float bold) {
    int v0 = dl->VtxBuffer.Size;
    dl->AddText(f, size, p, col, text);
    if (bold > 0) dl->AddText(f, size, ImVec2(p.x + bold, p.y), col, text);   // a heavier stroke: the same text again
    float mid = p.y + size * 0.5f;
    for (int i = v0; i < dl->VtxBuffer.Size; i++) dl->VtxBuffer[i].pos.x += (mid - dl->VtxBuffer[i].pos.y) * kLean;
}

static float text_w(ImFont *f, float size, const char *text) { return f->CalcTextSizeA(size, FLT_MAX, 0, text).x; }

// One line of leaning text from x, its middle on cy, in at most max_w: a text too wide for it (a translation, a long
// profile name) is drawn smaller, down to 0.6 of size (under that it no longer reads as the same kind of label), and
// what is still too wide is cut at max_w. Returns the width drawn.
static float label(ImDrawList *dl, const HomeCtx &c, float size, float x, float cy, float max_w, ImU32 col,
                   const char *text, int flags) {
    if (!text || !*text || max_w <= 0) return 0;
    ImFont *f = font_for(c, size);
    float tw = text_w(f, size, text);
    if (tw > max_w) size = fmaxf(size * 0.6f, size * max_w / tw), tw = text_w(f, size, text);
    ImVec2 p(x, cy - size * 0.5f);
    float off = fmaxf(1.0f, size * 0.045f), bold = flags & TEXT_BOLD ? fmaxf(1.0f, size * 0.022f) : 0;
    bool cut = tw > max_w;
    if (cut) dl->PushClipRect(ImVec2(x - size * kLean, p.y - off), ImVec2(x + max_w, p.y + size + 2 * off), true);
    if (flags & TEXT_SHADOW)
        lean_text(dl, f, size, ImVec2(p.x + off, p.y + off * 1.3f), IM_COL32(4, 14, 48, 150), text, bold);
    lean_text(dl, f, size, p, col, text, bold);
    if (cut) dl->PopClipRect();
    return fminf(tw, max_w);
}

// A home skin's icon px square, its middle on ctr, leaning as the text beside it does.
static void lean_icon(ImDrawList *dl, ImTextureID tex, ImVec2 ctr, int px, ImU32 col) {
    if (!tex) return;
    float r = px * 0.5f, d = r * kLean, x = floorf(ctr.x - r), y = floorf(ctr.y - r);
    dl->AddImageQuad(tex, ImVec2(x + d, y), ImVec2(x + px + d, y), ImVec2(x + px - d, y + px), ImVec2(x - d, y + px),
                     ImVec2(0, 0), ImVec2(1, 0), ImVec2(1, 1), ImVec2(0, 1), col);
}

// ---- the backdrop
// The chequered strip's height in a window h high: two rows of whole-pixel squares, about 0.035 of the height.
static float strip_h(float h) { return 2 * fmaxf(3.0f, roundf(h * 0.0175f)); }

// The height of the dark bar over the strip that the page's foot is written on.
static float foot_h(float h) { return roundf(h * 0.05f); }

void launcher_race_backdrop(ImDrawList *dl, float w, float h, bool foot) {
    // the player's picture under a veil of the backdrop's own blues at 55 % (the cards and the white text keep their
    // contrast over any picture), else the plain gradient
    if (backdrop_picture(dl, w, h))
        dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(w, h), fade(kSkyTop, 0.55f), fade(kSkyTop, 0.55f),
                                    fade(kSkyLow, 0.55f), fade(kSkyLow, 0.55f));
    else dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(w, h), kSkyTop, kSkyTop, kSkyLow, kSkyLow);

    // The stripes go on only while the window has the focus (launcher_backdrop.cpp's flag does the same: no motion the
    // player is not looking at); a shot keeps them where they start.
    static float drift;   // in window heights
    if (!still() && !ImGui::GetIO().AppFocusLost) drift += ImGui::GetIO().DeltaTime;

    // behind the right half, a band of five columns of large checks from the bottom edge to the top one, leaning as
    // the cards do: a darker lane and, on every other check, a lighter one. Two blues close to the backdrop's, so the
    // panel over it stays readable.
    const float cell = 0.11f * h, bx = 0.55f * w;   // a check's side; the band's left end on the bottom edge
    const int cols = 5, rows = (int)(h / cell) + 1;
    auto grid = [&](float i, float j) { return ImVec2(bx + i * cell + kLean * (h - j * cell), j * cell); };
    dl->AddQuadFilled(grid(0, 0), grid((float)cols, 0), grid((float)cols, (float)rows), grid(0, (float)rows),
                      IM_COL32(6, 32, 120, 46));
    for (int j = 0; j < rows; j++)
        for (int i = (j & 1); i < cols; i += 2)
            dl->AddQuadFilled(grid((float)i, (float)j), grid(i + 1.0f, (float)j), grid(i + 1.0f, j + 1.0f),
                              grid((float)i, j + 1.0f), IM_COL32(120, 180, 255, 34));

    // three thin stripes to the band's left, each a long dash that climbs along the lean and comes back in at the
    // bottom: slowly (a window height in 30 to 50 s), each at its own pace, so they never line up twice the same way
    static const struct {
        ImU32 col;
        float x, wide, top, len, pace;   // from the band's left end; its width; where it starts; all in heights
    } kStripe[] = {{IM_COL32(255, 210, 30, 255), -0.050f, 0.012f, 0.10f, 0.95f, 0.020f},
                   {IM_COL32(255, 255, 255, 235), -0.082f, 0.006f, -0.35f, 0.85f, 0.033f},
                   {IM_COL32(232, 38, 43, 255), -0.112f, 0.012f, 0.42f, 0.90f, 0.026f}};
    const float period = 1.5f;   // a dash and the gap after it
    for (const auto &k : kStripe) {
        float top = fmodf(k.top - drift * k.pace + 1000 * period, period);   // 0..period, down from the top edge
        for (int n = -1; n <= 0; n++) {   // the dash, and the one a period above it that is leaving at the top
            float y0 = (top + n * period) * h, y1 = y0 + k.len * h;
            auto lane = [&](float y) { return bx + k.x * h + kLean * (h - y); };
            dl->AddQuadFilled(ImVec2(lane(y0), y0), ImVec2(lane(y0) + k.wide * h, y0),
                              ImVec2(lane(y1) + k.wide * h, y1), ImVec2(lane(y1), y1), k.col);
        }
    }

    // along the bottom edge, a finish line: two rows of black and white squares, upright and on whole pixels; over
    // it a dark bar with a yellow edge for the page's foot, whose small text a stripe or a picture behind it would
    // make unreadable (opaque: at 90 % the yellow stripe still showed through the version's line). The other pages
    // have no foot: their slab (launcher_race_slab) ends over the strip.
    float side = strip_h(h) * 0.5f, y0 = h - 2 * side, bar = y0 - foot_h(h);
    if (foot) {
        dl->AddRectFilled(ImVec2(0, bar), ImVec2(w, y0), IM_COL32(6, 18, 60, 255));
        dl->AddRectFilled(ImVec2(0, bar - fmaxf(1.0f, roundf(h * 0.003f))), ImVec2(w, bar), kYellow);
    }
    dl->AddRectFilled(ImVec2(0, y0), ImVec2(w, h), IM_COL32(246, 246, 246, 255));
    for (int i = 0; i * side < w; i++) {
        float x = i * side, y = y0 + (i & 1) * side;
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + side, y + side), IM_COL32(14, 14, 18, 255));
    }
}

// ---- the other pages' chrome (launcher.cpp panel_begin, launcher_browse.cpp)
// The slab: the navy at 94 % (at 90 % the stripes behind it still showed as bands through the rows), a thin
// white outline and a yellow edge along its top, as the main page's panel has. It starts 16 px (at 1080 lines) from the
// window's sides and top and ends as far over the chequered strip, so the page's bottom row is whole above it at any
// window size.
void launcher_race_slab(ImDrawList *dl, float w, float h, float s, ImVec2 *pos, ImVec2 *size, ImVec2 *pad) {
    const float gap = 16 * s;
    ImVec2 a(floorf(fmaxf(pos->x, gap)), floorf(gap));
    ImVec2 b(floorf(fminf(pos->x + size->x, w - gap)), floorf(h - strip_h(h) - gap));
    dl->AddRectFilled(ImVec2(a.x + 6 * s, a.y + 8 * s), ImVec2(b.x + 6 * s, b.y + 8 * s), kShadow);
    dl->AddRectFilled(a, b, fade(kNavy, 0.94f));
    dl->AddRectFilled(a, ImVec2(b.x, a.y + fmaxf(2.0f, roundf(4 * s))), kYellow);
    dl->AddRect(a, b, IM_COL32(255, 255, 255, 150), 0, 0, fmaxf(1.0f, 1.5f * s));
    *pos = a;
    *size = ImVec2(b.x - a.x, b.y - a.y);
    pad->y = 28 * s;   // 44 in the classic look, whose page is the whole window: the slab's own edges are the margin here
}

// The font of the atlas for text size px high, as font_for picks one among a page's three: the smallest that is at
// least that large, else the largest. For the title, whose caller (the file browser) has no font of its own to give.
static ImFont *atlas_font(float size) {
    ImFont *best = nullptr;
    for (ImFont *f : ImGui::GetIO().Fonts->Fonts) {
        bool better = !best || (best->FontSize < size ? f->FontSize > best->FontSize
                                                      : f->FontSize >= size && f->FontSize < best->FontSize);
        if (better) best = f;
    }
    return best;
}

// The tab is 66 px high (at 1080 lines) and the title 46: with the slab's 16 above, what follows starts where the
// classic page's does under its 36 px title, give or take 4 px. Its left end is the slab's own edge, its right end
// leans as the main page's cards do; a red and a white bar follow it, the backdrop's three stripes in small.
void launcher_race_title(ImDrawList *dl, const char *title, float s) {
    ImVec2 win = ImGui::GetWindowPos();
    const float tab_h = roundf(66 * s), x = ImGui::GetCursorScreenPos().x, y = win.y;
    float size = 46 * s;
    ImFont *f = atlas_font(size);
    // a title too wide for the slab (a translation, the browser's request in a narrow window) is drawn smaller
    float tw = text_w(f, size, title), max_w = win.x + ImGui::GetWindowWidth() - x - 110 * s;
    if (tw > max_w && max_w > 0) size = fmaxf(size * 0.5f, size * max_w / tw), tw = text_w(f, size, title);
    float right = x + tw + 30 * s, lean = kLean * tab_h;   // the tab's right end on its bottom edge
    dl->AddQuadFilled(ImVec2(win.x, y), ImVec2(right + lean, y), ImVec2(right, y + tab_h), ImVec2(win.x, y + tab_h),
                      kYellow);
    fill(dl, Para{right + lean + 9 * s, y, 13 * s, tab_h}, kRed);
    fill(dl, Para{right + lean + 30 * s, y, 5 * s, tab_h}, IM_COL32(255, 255, 255, 235));
    lean_text(dl, f, size, ImVec2(x, y + (tab_h - size) * 0.5f), kInk, title, fmaxf(1.0f, size * 0.022f));
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    ImGui::Dummy(ImVec2(tw, tab_h));
}

// ---- the menu's white cards
struct Card {
    HomeIcon icon;
    UiTextId label;
    HomeAction act;
    ImU32 tab;   // its colour: the slanted tab on its left edge and the chevron on its right
};
static const Card kCard[] = {
    {ICON_GEAR, UI_LAUNCH_SETTINGS, HOME_SETTINGS, IM_COL32(47, 123, 245, 255)},
    {ICON_FOLDER, UI_LAUNCH_FILES, HOME_FILES, IM_COL32(18, 181, 166, 255)},
    {ICON_BAG, UI_LAUNCH_MODS, HOME_MODS, IM_COL32(255, 138, 30, 255)},
    {ICON_TOOLBOX, UI_LAUNCH_TOOLS, HOME_TOOLS, IM_COL32(138, 92, 245, 255)},
};
static const int CARD_N = (int)(sizeof kCard / sizeof *kCard);

// The page's own buttons: the menu from the top, the panel's rows, the two marks.
enum {
    IT_PLAY, IT_CARD, IT_QUIT = IT_CARD + CARD_N, IT_PROFILE, IT_PADS, IT_STATE, IT_GITHUB, IT_DISCORD, IT_COUNT
};

// ---- the page's state
struct Race {
    int sel = IT_PLAY;    // the button with the cursor: where ImGui's focus last was among them
    bool ours = true;     // the focus is on one of them, or nowhere; false while it is on a notice's own button
    int want = -1;        // the button that takes ImGui's focus when it is next drawn
    int col = IT_PLAY, row = IT_PROFILE;   // the menu card and the panel row the cursor was last on: where Left from
                                           // the panel and Right from the menu lead back to
    ImGuiID id[IT_COUNT] = {};    // each button's ImGui id, from the frame before: which one ImGui's focus is on
    float slide[IT_COUNT] = {};   // how far each button is into its cursor's slide, 0..1
    // this frame
    int now = -1;         // the button that has ImGui's focus
    bool moved = false;   // the mouse moved: the button under it takes the focus
};
static Race R;

// Where a direction leads from button i: a button, TO_STAY (nowhere), or TO_IMGUI, ImGui's own navigation, for Up
// from the top of either side, where launcher.cpp's notices and their buttons may be.
//
// Why not ImGui's navigation everywhere, as on the home skin: it picks by scoring every button's box (imgui.cpp
// NavScoreItem), and for a box that lies diagonally it counts the gap along the direction and next to nothing of the
// gap across it. This page has two stacks side by side whose rows do not line up. Seen on it: Down from Game files
// went to the panel's last row (its top a little nearer below than Mods' is), and Up from there to Game files.
enum { TO_IMGUI = -1, TO_STAY = -2 };
static int route(int i, ImGuiDir dir) {
    bool menu = i <= IT_QUIT, panel = i >= IT_PROFILE && i <= IT_STATE;
    switch (dir) {
    case ImGuiDir_Up: return i == IT_PLAY || i == IT_PROFILE ? TO_IMGUI : menu || panel ? i - 1 : IT_STATE;
    case ImGuiDir_Down: return i == IT_QUIT ? TO_STAY : menu || panel ? i + 1 : TO_STAY;   // from the state: the marks
    case ImGuiDir_Left: return menu ? TO_STAY : panel ? R.col : i == IT_GITHUB ? IT_QUIT : IT_GITHUB;
    case ImGuiDir_Right: return menu ? R.row : i == IT_GITHUB ? IT_DISCORD : TO_STAY;
    default: return TO_IMGUI;
    }
}

struct Item {
    bool hit;    // A, Enter or a click
    bool held;
    bool over;   // the pointer is on it
    bool sel;    // it draws the cursor this frame
};

// One of the page's buttons at a, drawn by its caller: an invisible button that takes part in ImGui's navigation, as
// launcher_home.cpp's item.
static Item item(int idx, const char *id, ImVec2 a, ImVec2 size) {
    Item it;
    ImGui::SetCursorScreenPos(a);
    // ImGui 1.91 leaves an InvisibleButton out of navigation unless asked (launcher.cpp hot_button). ImGui's own
    // cursor, a rectangle, is hidden for it and only for it: the page draws the leaning outline, a notice's button
    // keeps ImGui's.
    ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0, 0, 0, 0));
    it.hit = ImGui::InvisibleButton(id, size, ImGuiButtonFlags_EnableNav);
    ImGui::PopStyleColor();
    R.id[idx] = ImGui::GetItemID();
    it.over = ImGui::IsItemHovered();
    if (it.over) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);   // it can be clicked
    it.held = ImGui::IsItemActive();
    if (ImGui::IsItemFocused()) {
        R.now = idx;
        if (R.want == idx) R.want = -1;
    } else if (idx == R.want || (it.over && R.moved)) {
        // The focus comes to the button the page asks for, and follows the mouse when it moves (not while it rests:
        // a pointer left over a button would take the cursor back from the directions). It lands on the next frame.
        ImGui::FocusItem();
        if (idx == R.want) R.want = -1;
    }
    // ImGui presses the focused button with the gamepad's top button too (its "text input" press); on a pad that
    // button is not "select", so it never presses here either, as on the home skin
    if (it.hit && ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false)) it.hit = false;
    it.sel = R.ours && idx == R.sel;
    return it;
}

// The button of the leaning shape p: its box is p's own width, centred on it, so each slanted end is half in and half
// out. The box stays where the card rests while the card slides: a box that moved with it would leave the pointer
// that brought the cursor, and the card would go back and forth under a pointer on its left end.
static Item card(int idx, const char *id, const Para &p) {
    return item(idx, id, ImVec2(p.x - kLean * p.hgt * 0.5f, p.y), ImVec2(p.wd, p.hgt));
}

// How far button idx is into the cursor's slide, eased: 0.12 s in when the cursor comes, the same out when it leaves.
static float slide(int idx, bool sel) {
    float &p = R.slide[idx];
    float step = still() ? 1.0f : ImGui::GetIO().DeltaTime / 0.12f;
    p = sel ? fminf(1.0f, p + step) : fmaxf(0.0f, p - step);
    return launcher_ease_out(p);
}

// The cursor's glow around p, under it: two larger and fainter copies in the cursor's yellow (ImGui has no blur).
// solid: p is drawn opaque over them, so they are filled; a translucent shape (Quit, a row of the panel) would show
// them through and turn olive, so around it they are two rings.
static void glow(ImDrawList *dl, const Para &p, float s, bool solid) {
    if (solid) {
        fill(dl, grown(p, 13 * s), fade(kYellow, 0.14f));
        fill(dl, grown(p, 7 * s), fade(kYellow, 0.26f));
    } else {
        outline(dl, grown(p, 12 * s), fade(kYellow, 0.14f), 6 * s);
        outline(dl, grown(p, 6 * s), fade(kYellow, 0.26f), 6 * s);
    }
}

// Under a card: its drop shadow, and with the cursor on it the glow.
static void under(ImDrawList *dl, const Para &p, float s, bool sel, bool solid) {
    fill(dl, moved(p, 6 * s, 8 * s), kShadow);
    if (sel) glow(dl, p, s, solid);
}

// Over a card with the cursor on it: the cursor's outline, 4 px at 1080 lines, just outside its edge.
static void over(ImDrawList *dl, const Para &p, float s, bool sel) {
    if (sel) outline(dl, grown(p, 2 * s), kYellow, 4 * s);
}

// ---- the page
HomeAction launcher_race_page(const HomeCtx &c) {
    const float w = c.w, h = c.h, s = c.scale;
    HomeAction act = HOME_NONE;
    ImGuiIO &io = ImGui::GetIO();

    // One window over the whole page, as launcher.cpp's main page: the cursor goes from the cards to a notice's buttons
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(w, h));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##race", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar();   // here, not after End: a notice's card and the marks' tooltip keep the style's own padding
    ImDrawList *dl = ImGui::GetWindowDrawList();

    R.now = -1;
    if (c.take_focus) R.want = R.sel;   // the page was just opened: the cursor back where it was (first: Play)
    R.moved = !still() && (io.MouseDelta.x != 0 || io.MouseDelta.y != 0);
    // A direction ImGui is about to follow this frame (a key, the d-pad, their repeats: its own move request, so the
    // page reads no key itself), from one of the page's buttons: where the page has an answer (route) ImGui's request
    // is dropped before any button is scored for it, and the page's button takes the focus when it is drawn below.
    ImGuiContext &g = *ImGui::GetCurrentContext();
    if (g.NavMoveScoringItems && g.NavMoveDir != ImGuiDir_None && !(g.NavMoveFlags & ImGuiNavMoveFlags_IsTabbing)) {
        int from = -1;
        for (int i = 0; i < IT_COUNT; i++)
            if (R.id[i] && R.id[i] == g.NavId) from = i;
        int to = from >= 0 ? route(from, g.NavMoveDir) : TO_IMGUI;
        if (to != TO_IMGUI) ImGui::NavMoveRequestCancel();
        if (to >= 0) R.want = to;
    }
    const ImU32 white = IM_COL32_WHITE;
    const float small = c.item->FontSize;   // the page's small leaning text: 30 px at 1080 lines

    // ---- upper left: the port's logo, the title and the subtitle
    {
        float mark = 0.11f * h, ts = 0.066f * h, gap = 0.006f * h;
        ImVec2 p(0.07f * w, 0.09f * h);
        launcher_logo(dl, p, mark);
        float x = p.x + mark + 0.032f * h, y = p.y + (mark - ts - gap - small) * 0.5f;
        label(dl, c, ts, x, y + ts * 0.5f, 0.56f * w - x, white, kTitle, TEXT_SHADOW | TEXT_BOLD);
        // lower, so further left: its start under the title's, along the lean
        label(dl, c, small, x - (ts * 0.5f + gap + small * 0.5f) * kLean, y + ts + gap + small * 0.5f, 0.56f * w - x,
              IM_COL32(255, 255, 255, 235), menu_text(UI_LAUNCH_SUBTITLE), TEXT_SHADOW);
    }

    // ---- left: the menu. The cards' left ends lie on one line that leans as they do, from Play's upper left corner
    // down: each lower card starts further left.
    const float push = 0.018f * w, gap = 0.012f * h;   // the cursor's slide; between two cards
    auto left_at = [&](float y) { return 0.12f * w - kLean * (y - 0.30f * h); };
    float y = 0.30f * h;
    {   // Play: the largest, red; without the game files grey-blue with why, and it opens their page
        Para base = {left_at(y), y, 0.36f * w, 0.15f * h};
        Item it = card(IT_PLAY, "##play", base);
        Para p = moved(base, slide(IT_PLAY, it.sel) * push, 0);
        under(dl, p, s, it.sel, true);
        ImU32 body = c.ready ? kRed : IM_COL32(38, 50, 86, 255);
        ImU32 lit = c.ready ? IM_COL32(245, 78, 70, 255) : IM_COL32(52, 66, 108, 255);
        if (it.held) body = shade(body, 0.86f), lit = shade(lit, 0.86f);
        fill(dl, p, body);
        fill(dl, part(p, 0, 0, 1, 0.44f), lit);                                    // a lighter band on its upper part
        fill(dl, part(p, 0, 0.90f, 1, 1), c.ready ? kYellow : fade(kYellow, 0.55f));   // the stripe along its bottom
        // the label's line: the middle of what is above the stripe
        float cy = p.y + p.hgt * 0.45f, tri = p.hgt * 0.19f, x = at(p, 0, 0.45f).x + 0.05f * h;
        dl->AddTriangleFilled(ImVec2(x + tri * kLean, cy - tri), ImVec2(x + tri * 1.6f, cy),
                              ImVec2(x - tri * kLean, cy + tri), c.ready ? white : IM_COL32(255, 255, 255, 150));
        x += tri * 1.6f + 0.03f * h;
        float max_w = at(p, 0.78f, 0.45f).x - x;
        bool why = !c.ready && c.state_text && *c.state_text;
        label(dl, c, (why ? 0.058f : 0.075f) * h, x, why ? p.y + p.hgt * 0.34f : cy, max_w,
              c.ready ? white : IM_COL32(255, 255, 255, 225), menu_text(UI_LAUNCH_PLAY), TEXT_SHADOW | TEXT_BOLD);
        if (why) label(dl, c, small, x - p.hgt * 0.36f * kLean, p.y + p.hgt * 0.70f, max_w, kAmber, c.state_text, 0);
        // three chevrons at its right end, each brighter: the way forward. When the game can start a light runs
        // through them, left to right, about once a second.
        for (int i = 0; i < 3; i++) {
            float run = c.ready && !still() ? fmaxf(0.0f, sinf((float)ImGui::GetTime() * 5.5f - i * 1.1f)) : 0;
            int a = c.ready ? 70 + 45 * i + (int)(run * (140 - 45 * i)) : 28 + 16 * i;
            chevron(dl, ImVec2(at(p, 0.83f + 0.045f * i, 0.45f).x, cy), p.hgt * 0.17f, IM_COL32(255, 255, 255, a),
                    0.011f * h);
        }
        over(dl, p, s, it.sel);
        if (it.hit) act = HOME_PLAY;   // not ready: launcher.cpp opens the Game files page for it
        y += base.hgt + gap;
    }
    for (int i = 0; i < CARD_N; i++) {   // Settings, Game files, Mods, Tools: white, each with its colour's tab
        const Card &k = kCard[i];
        Para base = {left_at(y), y, 0.30f * w, 0.080f * h};
        ImGui::PushID(i);
        Item it = card(IT_CARD + i, "##card", base);
        ImGui::PopID();
        Para p = moved(base, slide(IT_CARD + i, it.sel) * push, 0);
        under(dl, p, s, it.sel, true);
        fill(dl, p, it.held ? IM_COL32(220, 228, 243, 255) : white);
        fill(dl, part(p, 0, 0, 0.05f, 1), k.tab);
        float cy = p.y + p.hgt * 0.5f, x = at(p, 0.05f, 0.5f).x + 0.024f * h;
        int px = (int)roundf(p.hgt * 0.56f);
        lean_icon(dl, launcher_home_icon(c.ren, k.icon, px), ImVec2(x + px * 0.5f, cy), px, kInk);
        x += px + 0.02f * h;
        label(dl, c, 0.042f * h, x, cy, at(p, 0.90f, 0.5f).x - x, kInk, menu_text(k.label), 0);
        chevron(dl, ImVec2(at(p, 0.94f, 0.5f).x, cy), p.hgt * 0.17f, k.tab, 0.007f * h);
        over(dl, p, s, it.sel);
        if (it.hit) act = k.act;
        y += base.hgt + gap;
    }
    {   // Quit: small and dark, a little apart
        y += 0.006f * h;
        Para base = {left_at(y), y, 0.16f * w, 0.054f * h};
        Item it = card(IT_QUIT, "##quit", base);
        Para p = moved(base, slide(IT_QUIT, it.sel) * push, 0);
        under(dl, p, s, it.sel, false);
        fill(dl, p, fade(kNavy, it.held ? 0.92f : 0.72f));
        outline(dl, p, IM_COL32(255, 255, 255, 80), fmaxf(1.0f, 1.5f * s));
        float cy = p.y + p.hgt * 0.5f, x = at(p, 0, 0.5f).x + 0.022f * h;
        int px = (int)roundf(p.hgt * 0.54f);
        lean_icon(dl, launcher_home_icon(c.ren, ICON_POWER, px), ImVec2(x + px * 0.5f, cy), px, white);
        x += px + 0.014f * h;
        label(dl, c, small, x, cy, at(p, 0.95f, 0.5f).x - x, white, menu_text(UI_LAUNCH_QUIT), 0);
        over(dl, p, s, it.sel);
        if (it.hit) act = HOME_QUIT;
    }

    // ---- right: the driver's panel, one translucent sheet with three rows
    {
        const float ph = 0.42f * h;
        // its lower left corner at 0.60 of the width and its upper right one at 0.95: the lean stays inside the window
        Para panel = {0.60f * w + kLean * ph, 0.30f * h, 0.35f * w - kLean * ph, ph};
        fill(dl, moved(panel, 6 * s, 8 * s), kShadow);
        fill(dl, panel, fade(kNavy, 0.70f));
        fill(dl, part(panel, 0, 0, 1, 0.022f), kYellow);   // a yellow edge along its top, as Play's along its bottom
        outline(dl, panel, IM_COL32(255, 255, 255, 215), fmaxf(1.0f, 1.5f * s));
        // a row at rest is a faint lighter sheet (it can be chosen); with the cursor, the cards' glow and outline
        auto row = [&](const Para &r, const Item &it) {
            if (it.sel) glow(dl, r, s, false);
            fill(dl, r, IM_COL32(255, 255, 255, it.held ? 44 : it.sel ? 30 : 16));
            over(dl, r, s, it.sel);
        };
        const float in = 0.026f * h;   // from a row's left end to what it shows
        {   // the profile that plays: its disc and its name; it opens the Profiles page
            Para r = part(panel, 0.04f, 0.07f, 0.96f, 0.40f);
            Item it = card(IT_PROFILE, "##profile", r);
            row(r, it);
            const char *name = c.player && *c.player ? c.player : "?";
            char letter[5];
            ImU32 col = launcher_home_avatar(name, letter);
            float cy = r.y + r.hgt * 0.5f, rad = r.hgt * 0.34f;
            ImVec2 ctr(at(r, 0, 0.5f).x + in + rad, cy);
            dl->AddCircleFilled(ImVec2(ctr.x + 3 * s, ctr.y + 4 * s), rad + 2 * s, kShadow, 0);
            dl->AddCircleFilled(ctr, rad, col, 0);
            dl->AddCircle(ctr, rad - s, white, 0, fmaxf(1.5f, 3 * s));
            float ls = rad * 1.05f;
            ImFont *lf = font_for(c, ls);
            dl->AddText(lf, ls, ImVec2(ctr.x - text_w(lf, ls, letter) * 0.5f, ctr.y - ls * 0.5f), white, letter);
            float x = ctr.x + rad + 0.024f * h;
            label(dl, c, 0.052f * h, x, cy, at(r, 1, 0.5f).x - 0.02f * h - x, white, name, TEXT_SHADOW);
            if (it.hit) act = HOME_PLAYERS;
        }
        {   // the four places: lit for each gamepad SDL sees; it opens Settings on its Controls tab
            Para r = part(panel, 0.04f, 0.45f, 0.96f, 0.70f);
            Item it = card(IT_PADS, "##pads", r);
            row(r, it);
            float cy = r.y + r.hgt * 0.5f, x = in;   // x: from the row's left end, along it
            int px = (int)roundf(r.hgt * 0.50f);
            lean_icon(dl, launcher_home_icon(c.ren, ICON_PAD, px), ImVec2(at(r, 0, 0.5f).x + x + px * 0.5f, cy), px,
                      c.pads > 0 ? white : IM_COL32(255, 255, 255, 150));
            x += px + 0.02f * h;
            float cg = 0.012f * h, cw = (r.wd - x - in - 3 * cg) / 4;
            for (int i = 0; i < 4 && cw > 0; i++) {
                float u = (x + i * (cw + cg)) / r.wd;
                Para chip = part(r, u, 0.24f, u + cw / r.wd, 0.76f);
                bool on = i < c.pads;
                if (on) fill(dl, chip, kYellow);
                else outline(dl, chip, IM_COL32(255, 255, 255, 95), fmaxf(1.0f, 1.5f * s));
                char name[8];
                snprintf(name, sizeof name, "P%d", i + 1);   // as a pad's own lights number the players: not translated
                float ts = fminf(small, chip.hgt * 0.72f);
                ImFont *f = font_for(c, ts);
                lean_text(dl, f, ts, ImVec2(at(chip, 0.5f, 0.5f).x - text_w(f, ts, name) * 0.5f, cy - ts * 0.5f),
                          on ? kInk : IM_COL32(255, 255, 255, 120), name, 0);
            }
            if (it.hit) act = HOME_CONTROLS;
        }
        {   // the game files' state, a dot in its colour; it opens their page
            Para r = part(panel, 0.04f, 0.75f, 0.96f, 0.93f);
            Item it = card(IT_STATE, "##state", r);
            row(r, it);
            float cy = r.y + r.hgt * 0.5f, rad = 0.011f * h, x = at(r, 0, 0.5f).x + in + rad;
            dl->AddCircleFilled(ImVec2(x, cy), rad, c.ready ? kGreen : kAmber, 0);
            x += rad + 0.016f * h;
            label(dl, c, small, x, cy, at(r, 1, 0.5f).x - 0.016f * h - x, white, c.state_text ? c.state_text : "", 0);
            if (it.hit) act = HOME_FILES;
        }
    }

    // ---- the foot, on the backdrop's dark bar over the chequered strip: the keys at the left; at the right the
    // project's two marks and, to their left, that the port ships no game data and its version, as the classic page's
    // foot says
    {
        float is = roundf(0.034f * h), mg = 0.014f * h, lh = ImGui::GetTextLineHeight();
        float cy = h - strip_h(h) - foot_h(h) * 0.5f, x = 0.96f * w - 2 * is - mg;
        const ImU32 dim = IM_COL32(255, 255, 255, 215);
        struct {
            int idx;
            Brand brand;
            const char *id, *name, *url;
        } marks[] = {{IT_GITHUB, BRAND_GITHUB, "##github", "GitHub", c.news_url},
                     {IT_DISCORD, BRAND_DISCORD, "##discord", "Discord", c.chat_url}};
        float text_right = x - 0.02f * h;
        for (auto &k : marks) {
            ImVec2 a(x, floorf(cy - is * 0.5f)), b(a.x + is, a.y + is);
            Item it = item(k.idx, k.id, a, ImVec2(is, is));
            // its name (a brand's: nothing to translate), under the pointer and, as ImGui counts the button its own
            // cursor is on as hovered, when the keys or the pad come to it
            if (it.over) ImGui::SetTooltip("%s", k.name);
            ImTextureID t = launcher_brand_icon(c.ren, k.brand, (int)is);
            ImU32 col = it.held ? kYellow : it.sel || it.over ? white : dim;
            if (t) dl->AddImage(t, a, b, ImVec2(0, 0), ImVec2(1, 1), col);
            else dl->AddText(a, col, k.name);
            if (it.sel) {
                Para ring = {a.x + kLean * is * 0.5f, a.y, is, is};
                outline(dl, grown(ring, 6 * s), kYellow, fmaxf(2.0f, 3 * s));
            }
            // launcher.cpp's own two addresses, not the player's: opened as its classic page opens them
            if (it.hit && k.url && !strncmp(k.url, "https://", 8) && !SDL_OpenURL(k.url))
                rt_log("launcher: %s could not be opened: %s", k.name, SDL_GetError());
            x += is + mg;
        }
        char foot[200];
        snprintf(foot, sizeof foot, "%s · MKW Recomp %s", menu_text(UI_LAUNCH_NO_GAME_DATA), rt_port_version);
        const char *keys = menu_text(UI_LAUNCH_KEYS);
        float foot_x = text_right - ImGui::CalcTextSize(foot).x, keys_x = 0.04f * w;
        dl->AddText(ImVec2(foot_x, cy - lh * 0.5f), dim, foot);
        // the keys only where they do not run into the version's line (a narrow window, a long translation)
        if (keys_x + ImGui::CalcTextSize(keys).x + 0.03f * h < foot_x)
            dl->AddText(ImVec2(keys_x, cy - lh * 0.5f), dim, keys);
    }

    // ---- launcher.cpp's notices, at the upper right over the backdrop, clear of the panel unless several stack up
    if (c.notices) {
        float nw = fminf(460 * s, w * 0.42f);
        c.notices(0.962f * w - nw, 0.06f * h, nw);
    }

    // ImGui presses the focused button (Enter, A) only while its own cursor counts as visible (imgui.cpp NavUpdate),
    // and it does not after a mouse click or a focus the page set itself (FocusItem leaves it hidden). The page's
    // cursor never hides, so what it is on must always be pressable: without this, Enter and A did nothing after a
    // direction the page had routed (seen in the scripted test). ui/menu/menu.cpp does the same for its own cursor.
    if (R.now >= 0) ImGui::SetNavCursorVisible(true);
    if (R.now >= 0) R.sel = R.now;
    if (R.sel <= IT_QUIT) R.col = R.sel;
    else if (R.sel <= IT_STATE) R.row = R.sel;
    // the cursor shows unless ImGui's focus is on something that is not the page's (a notice's button, which has
    // ImGui's own cursor): two cursors on one page read as two selections
    R.ours = R.now >= 0 || !ImGui::GetFocusID();
    ImGui::End();
    return act;
}
