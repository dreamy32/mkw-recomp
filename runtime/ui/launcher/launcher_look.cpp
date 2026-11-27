// The start screen's look (launcher_look.h): its four palettes, its ImGui style and the colours of the settings rows on
// its Settings page. Only the start screen uses it; the in-game menu keeps menu_look_style and the rows' own colours.
#include "ui/launcher/launcher_look.h"

// In LookCol's order. The classic values are the ones the LOOK_ names had as constants, and from ON_ACCENT on the
// literals the call sites had: its pages must not change by a pixel when a skin is added (checked by comparing shots).
static const ImU32 kClassic[LK_COUNT] = {
    IM_COL32(18, 21, 27, 255),      // BG
    IM_COL32(26, 30, 39, 255),      // PANEL
    IM_COL32(37, 42, 54, 255),      // RAISED
    IM_COL32(50, 57, 72, 255),      // HOVER
    IM_COL32(44, 100, 216, 255),    // ACCENT
    IM_COL32(62, 118, 232, 255),    // ACCENT_HOT
    IM_COL32(36, 84, 196, 255),     // ACCENT_DOWN
    IM_COL32(230, 233, 238, 255),   // TEXT
    IM_COL32(169, 177, 189, 255),   // HEADING
    IM_COL32(141, 150, 164, 255),   // DIM
    IM_COL32(88, 96, 110, 255),     // OFF
    IM_COL32(255, 255, 255, 235),   // FOCUS
    IM_COL32(255, 255, 255, 9),     // ROW
    IM_COL32(255, 255, 255, 24),    // ROW_HOT
    IM_COL32(255, 255, 255, 24),    // LINE
    IM_COL32(91, 201, 138, 255),    // OK
    IM_COL32(230, 166, 74, 255),    // WARN
    IM_COL32(240, 118, 107, 255),   // BAD
    IM_COL32(64, 72, 90, 255),      // PRESSED
    IM_COL32(84, 94, 114, 255),     // GRAB
    IM_COL32(255, 255, 255, 255),   // ON_ACCENT
    IM_COL32(26, 30, 39, 255),      // POPUP: the page's
    IM_COL32(0, 0, 0, 153),         // SHADE: black at 60 %
    IM_COL32(255, 255, 255, 110),   // FOCUS_OFF
    IM_COL32(255, 255, 255, 10),    // LINE_OFF
    IM_COL32(62, 118, 232, 255),    // CHANGED: the accent's lighter step
    IM_COL32(242, 191, 89, 255),    // MOD_RISK
    IM_COL32(242, 115, 89, 255),    // MOD_BAD
};

// The racing skin's: launcher_race.cpp's navy, red, yellow, green and amber (the header has the contrasts). The red's
// lighter step is darker than its Play card's (245, 78, 70): it is also a mark on the navy (the selected choice's
// ring, 4.0:1) and under a button's white label (3.6:1 while the pointer is on it, 4.4:1 at rest).
static const ImU32 kRacing[LK_COUNT] = {
    IM_COL32(6, 18, 60, 255),       // BG: the main page's foot bar
    IM_COL32(10, 30, 90, 255),      // PANEL: its navy
    IM_COL32(22, 48, 122, 255),     // RAISED
    IM_COL32(31, 63, 154, 255),     // HOVER
    IM_COL32(232, 38, 43, 255),     // ACCENT: its red
    IM_COL32(244, 70, 64, 255),     // ACCENT_HOT
    IM_COL32(198, 28, 34, 255),     // ACCENT_DOWN
    IM_COL32(255, 255, 255, 255),   // TEXT
    IM_COL32(190, 203, 232, 255),   // HEADING
    IM_COL32(160, 176, 214, 255),   // DIM
    IM_COL32(108, 124, 170, 255),   // OFF
    IM_COL32(255, 210, 30, 255),    // FOCUS: its yellow, the cursor's
    IM_COL32(255, 255, 255, 14),    // ROW
    IM_COL32(255, 255, 255, 30),    // ROW_HOT
    IM_COL32(255, 255, 255, 36),    // LINE: white at 14 %
    IM_COL32(72, 222, 128, 255),    // OK: its green
    IM_COL32(255, 197, 61, 255),    // WARN: its amber
    IM_COL32(255, 138, 128, 255),   // BAD: a light red, apart from the action's
    IM_COL32(42, 80, 186, 255),     // PRESSED
    IM_COL32(62, 104, 214, 255),    // GRAB
    IM_COL32(255, 255, 255, 255),   // ON_ACCENT
    IM_COL32(10, 30, 90, 255),      // POPUP: the page's
    IM_COL32(0, 0, 0, 153),         // SHADE: black at 60 %
    IM_COL32(255, 210, 30, 110),    // FOCUS_OFF
    IM_COL32(255, 255, 255, 16),    // LINE_OFF
    IM_COL32(110, 175, 255, 255),   // CHANGED: a light blue (the red would read as an error, the yellow as the cursor)
    IM_COL32(242, 191, 89, 255),    // MOD_RISK
    IM_COL32(242, 115, 89, 255),    // MOD_BAD
};

// The home skin's light theme: launcher_home.cpp kLight's page, slot, text, dim, accent and ring; the rest is made for
// them. Greys and state colours are dark enough for text on the page and on a row (the header has the contrasts). The
// accent's lighter step keeps white text at 4.7:1; as a mark on the page (a step's ring, a chosen card's border) it
// has 3.9:1.
static const ImU32 kHomeLight[LK_COUNT] = {
    IM_COL32(235, 235, 235, 255),   // BG: its page
    IM_COL32(235, 235, 235, 255),   // PANEL: the same, the pages are flat
    IM_COL32(247, 247, 247, 255),   // RAISED: its slots
    IM_COL32(226, 226, 226, 255),   // HOVER: a light grey, darker than the page so it shows on it
    IM_COL32(47, 95, 208, 255),     // ACCENT: its label blue
    IM_COL32(62, 110, 222, 255),    // ACCENT_HOT
    IM_COL32(38, 80, 184, 255),     // ACCENT_DOWN
    IM_COL32(45, 45, 45, 255),      // TEXT
    IM_COL32(82, 82, 82, 255),      // HEADING
    IM_COL32(100, 100, 100, 255),   // DIM
    IM_COL32(150, 150, 150, 255),   // OFF
    IM_COL32(0, 195, 227, 255),     // FOCUS: its ring
    IM_COL32(247, 247, 247, 255),   // ROW: opaque, a white overlay would not show on a light page
    IM_COL32(255, 255, 255, 255),   // ROW_HOT
    IM_COL32(0, 0, 0, 26),          // LINE: black at 10 %, the hairline around what is raised
    IM_COL32(20, 116, 52, 255),     // OK
    IM_COL32(150, 88, 0, 255),      // WARN
    IM_COL32(190, 40, 32, 255),     // BAD
    IM_COL32(210, 210, 210, 255),   // PRESSED
    IM_COL32(150, 150, 150, 255),   // GRAB
    IM_COL32(255, 255, 255, 255),   // ON_ACCENT
    IM_COL32(255, 255, 255, 255),   // POPUP: white, so its buttons and fields (RAISED) show on it
    IM_COL32(0, 0, 0, 102),         // SHADE: black at 40 %, a light page needs less to step back
    IM_COL32(0, 195, 227, 110),     // FOCUS_OFF
    IM_COL32(0, 0, 0, 14),          // LINE_OFF
    IM_COL32(47, 95, 208, 255),     // CHANGED
    IM_COL32(150, 88, 0, 255),      // MOD_RISK
    IM_COL32(190, 40, 32, 255),     // MOD_BAD
};

// Its dark theme: kDark's page, slot, text, accent and ring. The accent is light here, so what is written on it is
// dark (ON_ACCENT). Dim text is lighter than the main page's (176, not 160): 160 has 4.3:1 on a row.
static const ImU32 kHomeDark[LK_COUNT] = {
    IM_COL32(45, 45, 45, 255),      // BG
    IM_COL32(45, 45, 45, 255),      // PANEL
    IM_COL32(58, 58, 58, 255),      // RAISED: its slots
    IM_COL32(72, 72, 72, 255),      // HOVER
    IM_COL32(76, 201, 240, 255),    // ACCENT: its label blue
    IM_COL32(120, 216, 246, 255),   // ACCENT_HOT
    IM_COL32(52, 170, 208, 255),    // ACCENT_DOWN
    IM_COL32(240, 240, 240, 255),   // TEXT
    IM_COL32(200, 200, 200, 255),   // HEADING
    IM_COL32(176, 176, 176, 255),   // DIM
    IM_COL32(120, 120, 120, 255),   // OFF
    IM_COL32(0, 224, 208, 255),     // FOCUS: its ring
    IM_COL32(58, 58, 58, 255),      // ROW
    IM_COL32(70, 70, 70, 255),      // ROW_HOT
    IM_COL32(255, 255, 255, 26),    // LINE: white at 10 %
    IM_COL32(92, 208, 106, 255),    // OK
    IM_COL32(245, 180, 80, 255),    // WARN
    IM_COL32(255, 134, 124, 255),   // BAD
    IM_COL32(86, 86, 86, 255),      // PRESSED
    IM_COL32(120, 120, 120, 255),   // GRAB
    IM_COL32(16, 24, 32, 255),      // ON_ACCENT: 9.3:1 on the accent, 6.6:1 on its darker step
    IM_COL32(52, 52, 52, 255),      // POPUP: between the page and what is raised on it
    IM_COL32(0, 0, 0, 140),         // SHADE: black at 55 %
    IM_COL32(0, 224, 208, 110),     // FOCUS_OFF
    IM_COL32(255, 255, 255, 12),    // LINE_OFF
    IM_COL32(76, 201, 240, 255),    // CHANGED
    IM_COL32(245, 180, 80, 255),    // MOD_RISK
    IM_COL32(255, 134, 124, 255),   // MOD_BAD
};

const ImU32 *launcher_look_pal = kClassic;
OptLook launcher_look_rows;
static LookSet g_set = LOOK_SET_CLASSIC;

bool launcher_look_home(void) { return g_set == LOOK_SET_HOME_LIGHT || g_set == LOOK_SET_HOME_DARK; }

// The settings rows in the active palette. Classic: the selection is a white border, the blue stays for the one main
// action and for progress. Racing: a yellow border, and a changed value's dot in a light blue. Home: the main page's
// ring, 3 px as there, on rounder rows; a changed value is written in the accent, as a console's settings show the
// choice made (a default one stays grey, as in the other looks).
static void rows_fill(void) {
    bool racing = g_set == LOOK_SET_RACING, home = launcher_look_home();
    OptLook &r = launcher_look_rows;
    r.select = LOOK_FOCUS;
    r.select_off = launcher_look_pal[LK_FOCUS_OFF];
    r.divider = LOOK_LINE;
    r.dim = LOOK_DIM;
    r.off = LOOK_OFF;
    r.arrow = LOOK_DIM;
    r.label = LOOK_TEXT;
    r.value = home ? LOOK_ACCENT : LOOK_TEXT;
    r.value_default = LOOK_HEADING;
    r.note = LOOK_WARN;
    r.note_off = LOOK_WARN;
    r.fill = LOOK_ROW;
    r.fill_hot = LOOK_ROW_HOT;
    r.border = LOOK_LINE;
    r.border_off = r.cell_off = launcher_look_pal[LK_LINE_OFF];
    r.group = LOOK_HEADING;
    r.warn = LOOK_WARN;
    r.radius = home ? 8 : racing ? 2 : 3;
    r.quiet = true;
    r.changed = launcher_look_pal[LK_CHANGED];
    r.ring = home ? 3 : 0;
    // home: the cyan ring has 2.0:1 on the light theme's row, too little for the arrows; the accent has 5.7:1 there
    r.arrow_hot = home ? LOOK_ACCENT : 0;
}

bool launcher_look_set(LookSet which) {
    static const ImU32 *const kPal[] = {kClassic, kRacing, kHomeLight, kHomeDark};   // in LookSet's order
    static bool set;
    if ((unsigned)which >= sizeof kPal / sizeof *kPal) which = LOOK_SET_CLASSIC;
    if (set && which == g_set) return false;
    bool changed = set;   // the first call only fills the rows: no style was made from another palette yet
    set = true;
    g_set = which;
    launcher_look_pal = kPal[which];
    rows_fill();
    return changed;
}

// Every colour ImGui draws by itself is set here, the scrollbar, the text selection and the progress bar too: a default
// left in one corner reads as unfinished. Racing: sharper corners (its shapes are cut, not rounded), and what shows a
// selection (the tab's line, a check mark, a slider's grab, selected text) in the cursor's yellow, not in the action's
// red. Home: round corners as its main page's shapes, a hairline around every frame (a button or a field is a light
// surface on a light page: its fill alone does not show), and ImGui's remaining defaults replaced too, since on a
// light page a dark default (a dialog's title bar, a table's header) is the first thing seen.
void launcher_look_style(ImGuiStyle &s) {
    bool racing = g_set == LOOK_SET_RACING, home = launcher_look_home(), light = g_set == LOOK_SET_HOME_LIGHT;
    s = ImGuiStyle();   // the sizes too: the style made for another look is handed in when the look changes
    ImGui::StyleColorsDark(&s);
    float round = home ? 8 : racing ? 2 : 3;
    // a dialog (BeginPopupModal) takes the window's rounding, a list that drops down the popup's
    s.WindowRounding = home ? 10 : racing ? 0 : 4; s.FrameRounding = round; s.GrabRounding = round; s.TabRounding = round;
    s.ChildRounding = round; s.PopupRounding = home ? 10 : round; s.ScrollbarRounding = round;
    s.WindowPadding = ImVec2(32, 26); s.FramePadding = ImVec2(18, 9); s.ItemSpacing = ImVec2(14, 12);
    s.WindowBorderSize = 1; s.ScrollbarSize = 12; s.TabBarBorderSize = 1; s.TabBarOverlineSize = racing ? 3 : 2;
    if (home) s.FrameBorderSize = 1;
    ImVec4 *c = s.Colors;
    auto rgb = [](ImU32 u) { return ImGui::ColorConvertU32ToFloat4(u); };
    ImVec4 accent = rgb(LOOK_ACCENT), raised = rgb(LOOK_RAISED), hover = rgb(LOOK_HOVER),
           pressed = rgb(launcher_look_pal[LK_PRESSED]), clear(0, 0, 0, 0);
    ImVec4 mark = racing ? rgb(LOOK_FOCUS) : accent;
    // Racing: the selected tab in the backdrop's blue (white on it: 6.6:1). ImGui draws the line over a selected tab
    // only for a tab bar that asks for it (ImGuiTabBarFlags_DrawSelectedOverline), which the settings' does not: the
    // fill alone says which page is up, and LOOK_RAISED on the navy is too close to it for that.
    ImVec4 tab = racing ? rgb(IM_COL32(30, 84, 200, 255)) : raised;
    c[ImGuiCol_WindowBg] = rgb(LOOK_PANEL);
    c[ImGuiCol_PopupBg] = rgb(launcher_look_pal[LK_POPUP]);
    c[ImGuiCol_ChildBg] = clear;
    c[ImGuiCol_Border] = rgb(LOOK_LINE);
    c[ImGuiCol_Text] = rgb(LOOK_TEXT);
    c[ImGuiCol_TextDisabled] = rgb(LOOK_DIM);
    c[ImGuiCol_TextSelectedBg] = ImVec4(mark.x, mark.y, mark.z, racing ? 0.35f : 0.45f);
    c[ImGuiCol_Button] = raised;
    c[ImGuiCol_ButtonHovered] = hover;
    c[ImGuiCol_ButtonActive] = pressed;
    c[ImGuiCol_FrameBg] = raised;
    c[ImGuiCol_FrameBgHovered] = hover;
    c[ImGuiCol_FrameBgActive] = pressed;
    c[ImGuiCol_Header] = raised;
    c[ImGuiCol_HeaderHovered] = hover;
    c[ImGuiCol_HeaderActive] = pressed;
    c[ImGuiCol_Tab] = clear;
    c[ImGuiCol_TabHovered] = hover;
    c[ImGuiCol_TabSelected] = tab;
    c[ImGuiCol_TabSelectedOverline] = mark;
    c[ImGuiCol_TabDimmed] = clear;
    c[ImGuiCol_TabDimmedSelected] = tab;
    c[ImGuiCol_TabDimmedSelectedOverline] = mark;
    c[ImGuiCol_CheckMark] = mark;
    c[ImGuiCol_SliderGrab] = mark;
    c[ImGuiCol_SliderGrabActive] = racing ? rgb(IM_COL32(255, 228, 110, 255)) : rgb(LOOK_ACCENT_HOT);
    c[ImGuiCol_PlotHistogram] = accent;
    c[ImGuiCol_ScrollbarBg] = clear;
    c[ImGuiCol_ScrollbarGrab] = hover;
    c[ImGuiCol_ScrollbarGrabHovered] = pressed;
    c[ImGuiCol_ScrollbarGrabActive] = rgb(launcher_look_pal[LK_GRAB]);
    c[ImGuiCol_NavCursor] = rgb(LOOK_FOCUS);
    c[ImGuiCol_Separator] = rgb(LOOK_LINE);
    c[ImGuiCol_ModalWindowDimBg] = rgb(launcher_look_pal[LK_SHADE]);
    if (!home) return;
    // selected text under the ring's colour; the text on it stays the page's
    ImVec4 ring = rgb(LOOK_FOCUS);
    c[ImGuiCol_TextSelectedBg] = ImVec4(ring.x, ring.y, ring.z, 0.40f);
    // the scrollbar in the text's colour, thinned: HOVER, its colour in the other looks, is a surface's here and
    // nearly the page's
    ImVec4 ink = rgb(LOOK_TEXT);
    c[ImGuiCol_ScrollbarGrab] = ImVec4(ink.x, ink.y, ink.z, 0.26f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(ink.x, ink.y, ink.z, 0.40f);
    c[ImGuiCol_ScrollbarGrabActive] = ImVec4(ink.x, ink.y, ink.z, 0.55f);
    // the hairline is too faint for a line that divides a page (10 % of black on the light page: 1.2:1)
    c[ImGuiCol_Separator] = ImVec4(ink.x, ink.y, ink.z, light ? 0.22f : 0.26f);
    c[ImGuiCol_BorderShadow] = clear;
    ImVec4 popup = rgb(launcher_look_pal[LK_POPUP]);
    c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = c[ImGuiCol_TitleBgCollapsed] = popup;   // a dialog's empty bar
    c[ImGuiCol_MenuBarBg] = popup;
    c[ImGuiCol_TableHeaderBg] = raised;
    c[ImGuiCol_TableBorderStrong] = c[ImGuiCol_TableBorderLight] = rgb(LOOK_LINE);
    c[ImGuiCol_TableRowBg] = clear;
    c[ImGuiCol_TableRowBgAlt] = ImVec4(ink.x, ink.y, ink.z, 0.04f);
    c[ImGuiCol_TextLink] = accent;
    // a progress bar writes its count over the bar in the text's colour (ImGui::ProgressBar), which the accent itself
    // does not carry (2.4:1 light, 1.7:1 dark): the bar is the accent thinned over the frame (6.6:1 and 4.6:1)
    c[ImGuiCol_PlotHistogram] = ImVec4(accent.x, accent.y, accent.z, light ? 0.45f : 0.40f);
    c[ImGuiCol_SeparatorHovered] = c[ImGuiCol_SeparatorActive] = c[ImGuiCol_ResizeGripHovered] =
        c[ImGuiCol_ResizeGripActive] = c[ImGuiCol_DragDropTarget] = ring;
    c[ImGuiCol_ResizeGrip] = clear;
    c[ImGuiCol_PlotLines] = c[ImGuiCol_PlotLinesHovered] = accent;
    c[ImGuiCol_PlotHistogramHovered] = c[ImGuiCol_PlotHistogram];
    c[ImGuiCol_NavWindowingHighlight] = ring;
    c[ImGuiCol_NavWindowingDimBg] = rgb(launcher_look_pal[LK_SHADE]);
}
