// The start screen's "home" skin (ui/launcher/launcher_home.cpp): its main page as a console's home menu, a row of
// tiles with the game first and a dock of round buttons under it, in place of launcher.cpp's column. Picked with
// MKW_LAUNCHER_SKIN=home (General tab on the start screen), light or dark with MKW_HOME_THEME. The main page is drawn
// here; the dock opens launcher.cpp's own pages, which take the theme's palette (launcher_look.h) and this file's
// header and footer (launcher_home_frame, _title, _foot). ImGui's thread only.
// The racing skin (launcher_race.h) takes the same context and gives the same actions, and draws this one's icons.
#pragma once
#include <SDL3/SDL.h>

#include "imgui.h"

// What the player chose on the page this frame; launcher.cpp does it (page_main_skin) as its own main page would.
enum HomeAction {
    HOME_NONE,
    HOME_PLAY,       // the game's tile
    HOME_FILES,
    HOME_SETTINGS,
    HOME_CONTROLS,   // Settings, on its Controls tab
    HOME_MODS,
    HOME_TOOLS,
    HOME_PLAYERS,    // the profile's avatar
    HOME_QUIT,
};

// What the page shows of launcher.cpp's state, filled every frame.
struct HomeCtx {
    SDL_Renderer *ren;
    float w, h, scale;        // the window in pixels; the start screen's scale (1 at 1080 lines)
    ImFont *head, *item;      // launcher.cpp's fonts: the clock and the avatar's letter; the labels
    ImFont *big;              // its largest: the racing skin's Play and title (a smaller one scaled up blurs)
    bool ready;               // the game files are there: the tile plays, else it opens their page
    const char *exe_dir;      // tile.png, else splash.png, beside the executable is the tile's picture
    const char *player;       // the profile that plays
    const char *state_text;   // the game files' state, on the tile while they are not ready
    const char *news_url, *chat_url;   // what News and Chat open until the player gives them an address
    int pads;                 // the gamepads SDL sees
    bool take_focus;          // the page was just opened: the cursor goes back to where it was (first: the tile)
    // launcher.cpp's own notices (the last run's end, the update, the GPU warning, the shortcut offered), drawn inside
    // the page's window so the controller's cursor reaches their buttons: w wide from (x, y), as tall as they need
    void (*notices)(float x, float y, float w);
};

// The start screen's look, MKW_LAUNCHER_SKIN: launcher.cpp's own column, this file's, launcher_race.h's.
enum LauncherSkin { SKIN_CLASSIC, SKIN_HOME, SKIN_RACING };
LauncherSkin launcher_skin(void);

// The dock's line drawings (launcher_home.cpp kIcon), white on clear: the racing skin's cards show the same marks.
enum HomeIcon {
    ICON_GLOBE, ICON_CHAT, ICON_NEWS, ICON_BAG, ICON_PICTURE, ICON_FOLDER, ICON_PAD, ICON_TOOLBOX, ICON_GEAR,
    ICON_POWER, ICON_COUNT
};
// Icon i as a texture px pixels square, 0 when it could not be made. One size is kept per icon: a second size asked
// for in the same frame would make the texture again every frame.
ImTextureID launcher_home_icon(SDL_Renderer *ren, HomeIcon i, int px);
// A profile's disc: its colour (from the name, so a profile keeps it) and in letter the name's first character.
ImU32 launcher_home_avatar(const char *name, char letter[5]);

bool launcher_home_on(void);                                     // MKW_LAUNCHER_SKIN is "home"
bool launcher_home_dark(void);                                   // MKW_HOME_THEME is "dark"
ImU32 launcher_home_bg(void);                                    // the page's colour in the theme (a page's fade)
void launcher_home_backdrop(ImDrawList *dl, float w, float h);   // the page's flat background
HomeAction launcher_home_page(const HomeCtx &c);                 // the main page, once a frame
void launcher_home_free(void);                                   // its textures, before the renderer goes

// A page other than the main one (launcher.cpp panel_begin and panel_back_row, launcher_browse.cpp), laid out as a
// console's system settings in a window w wide at scale s: its name at the upper left over a line across the window,
// a second line over its bottom row and, at the lower right, what the buttons do, where the main page says it.
// In: the page's window as the classic look lays it (pos, size, its padding). Out: the whole width, the contents
// where they were (the padding takes the column's margin) and never left of the title.
void launcher_home_frame(float w, float s, ImVec2 *pos, ImVec2 *size, ImVec2 *pad);
// The header, first in the page's window: title, note (nullptr: none) at its right end and the line, on dl (under
// the window), and one item down to the line, so what comes next is laid out under it.
void launcher_home_title(ImDrawList *dl, float w, float s, const char *title, const char *note);
float launcher_home_left(float w, float s);   // where the title starts: the bottom row's button stands under it
// The footer, on dl: the line over the bottom row (row_h high from top) and the hints, B with back and A with ok.
void launcher_home_foot(ImDrawList *dl, float w, float s, float top, float row_h, const char *back, const char *ok);
