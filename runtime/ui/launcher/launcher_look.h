// The start screen's own look (ui/launcher/launcher_look.cpp): its palette, its ImGui style and the colours it gives the
// settings rows it shares with the in-game menu (ui/menu/option_rows.h). The in-game menu keeps its own (menu_look.h).
// ImGui's thread only.
#pragma once
#include "imgui.h"
#include "ui/menu/option_rows.h"

// Four palettes behind one set of names, picked while the program runs (launcher_look_set): the racing skin
// (launcher_race.h) and the home skin's two themes (launcher_home.h) have their own for the pages behind their main
// page, the classic skin the one the start screen began with. A LOOK_ name is the active palette's colour when it is
// read, so it must not initialise a static: that would keep the colour of the palette that was active then.
//
// Classic: a dark application (blue-grey surfaces, flat, square corners) with one blue, the blue of the port's logo
// (tools/build/icon.py). The blue is for the one main action of a page, the selected tab and progress; the selection is
// a white border, so a page never shows two blues competing. White on LOOK_ACCENT: 5.4:1. Text on LOOK_PANEL: LOOK_TEXT
// 13:1, LOOK_HEADING 7.5:1, LOOK_DIM 5.6:1 (5.1:1 on a settings row's fill; WCAG wants 4.5:1).
//
// Racing: the same roles in the colours of its main page (launcher_race.cpp): navy surfaces, its red for the one main
// action and progress, its yellow for the selection (the border, the selected tab's line, a check mark, a slider's
// grab), so the cursor is the yellow one on every page of the skin. Text on the pages' slab (the navy at 94 % over the
// blue backdrop): LOOK_TEXT 14:1, LOOK_HEADING 8.9:1, LOOK_DIM 6.7:1 (6.1:1 on a settings row's fill, 5.1:1 on the
// row under the cursor, 5.6:1 on LOOK_RAISED); LOOK_BAD 6.4:1. White on LOOK_ACCENT: 4.4:1, as on its Play card.
//
// Home, light and dark (MKW_HOME_THEME): its main page's colours (launcher_home.cpp kLight, kDark) as a console's
// system settings. The page is flat; what can be pressed or holds a value (a row, a button, a field, a card) is a
// lighter, rounded surface with a hairline border; the one main action, progress and a changed value are in the
// accent (light: the blue under white text; dark: the light blue under dark text, LOOK_ON_ACCENT); the cursor is the
// main page's cyan ring. Contrast, on the page and on a row (launcher_look.cpp has the table's values):
//   light  LOOK_TEXT 11.6:1 and 12.9:1, LOOK_HEADING 6.6:1 and 7.3:1, LOOK_DIM 5.0:1 and 5.5:1, the accent as text
//          4.8:1 and 5.3:1, white on it 5.7:1; LOOK_OK 4.9:1, LOOK_WARN 4.8:1, LOOK_BAD 5.0:1 on the page
//   dark   LOOK_TEXT 12.1:1 and 10.0:1, LOOK_HEADING 8.2:1 and 6.8:1, LOOK_DIM 6.3:1 and 5.2:1, the accent as text
//          7.2:1 and 5.9:1, LOOK_ON_ACCENT on it 9.3:1; LOOK_OK 5.8:1, LOOK_WARN 6.2:1, LOOK_BAD 4.8:1 on a row
// The cyan ring is a cursor, not text: 1.8:1 on the light page (its main page's own colour), 8.2:1 on the dark one.
enum LookCol {
    LK_BG, LK_PANEL, LK_RAISED, LK_HOVER, LK_ACCENT, LK_ACCENT_HOT, LK_ACCENT_DOWN, LK_TEXT, LK_HEADING, LK_DIM, LK_OFF,
    LK_FOCUS, LK_ROW, LK_ROW_HOT, LK_LINE, LK_OK, LK_WARN, LK_BAD,
    LK_PRESSED, LK_GRAB,   // the style's own two (a button held, the scrollbar's grab held): no LOOK_ name
    // What the call sites had as literals until a palette could be light: classic and racing keep those values.
    LK_ON_ACCENT,              // text and marks on the accent's fill
    LK_POPUP, LK_SHADE,        // a dialog, a list that drops down, a tooltip; what dims the page behind a dialog
    LK_FOCUS_OFF, LK_LINE_OFF, // a settings row that takes no input: its border under the cursor, at rest
    LK_CHANGED,                // the dot after a changed setting's label
    LK_MOD_RISK, LK_MOD_BAD,   // the Mods page's own warning (mods.cpp) and error (mods_browse.cpp)
    LK_COUNT
};
extern const ImU32 *launcher_look_pal;   // the active palette: LK_COUNT colours
#define LOOK_BG launcher_look_pal[LK_BG]             // the window behind everything
#define LOOK_PANEL launcher_look_pal[LK_PANEL]       // a page, a bar
#define LOOK_RAISED launcher_look_pal[LK_RAISED]     // a button, a field
#define LOOK_HOVER launcher_look_pal[LK_HOVER]
#define LOOK_ACCENT launcher_look_pal[LK_ACCENT]
#define LOOK_ACCENT_HOT launcher_look_pal[LK_ACCENT_HOT]
#define LOOK_ACCENT_DOWN launcher_look_pal[LK_ACCENT_DOWN]
#define LOOK_TEXT launcher_look_pal[LK_TEXT]
#define LOOK_HEADING launcher_look_pal[LK_HEADING]
#define LOOK_DIM launcher_look_pal[LK_DIM]
#define LOOK_OFF launcher_look_pal[LK_OFF]           // a row or a button that takes no input
#define LOOK_FOCUS launcher_look_pal[LK_FOCUS]
#define LOOK_ROW launcher_look_pal[LK_ROW]           // a row's fill and its border, at rest and under the cursor
#define LOOK_ROW_HOT launcher_look_pal[LK_ROW_HOT]
#define LOOK_LINE launcher_look_pal[LK_LINE]
#define LOOK_OK launcher_look_pal[LK_OK]
#define LOOK_WARN launcher_look_pal[LK_WARN]
#define LOOK_BAD launcher_look_pal[LK_BAD]
#define LOOK_ON_ACCENT launcher_look_pal[LK_ON_ACCENT]
#define LOOK_MOD_RISK launcher_look_pal[LK_MOD_RISK]
#define LOOK_MOD_BAD launcher_look_pal[LK_MOD_BAD]

// The palette from now on. Before the first launcher_look_style, then once a frame (MKW_LAUNCHER_SKIN and
// MKW_HOME_THEME change while the start screen runs). true: it changed, launcher_look_rows was refilled and
// launcher_look_style now gives the other style, for the caller to put in place.
enum LookSet { LOOK_SET_CLASSIC, LOOK_SET_RACING, LOOK_SET_HOME_LIGHT, LOOK_SET_HOME_DARK };
bool launcher_look_set(LookSet which);
// The active palette is one of the home skin's: its pages get that skin's header, footer and hints (launcher_home.h).
// The same answer for a whole frame, where MKW_LAUNCHER_SKIN itself changes in the middle of one (its settings row).
bool launcher_look_home(void);
void launcher_look_style(ImGuiStyle &s);   // at scale 1: the caller ScaleAllSizes
extern OptLook launcher_look_rows;         // for opt_look: the settings rows in the active palette
