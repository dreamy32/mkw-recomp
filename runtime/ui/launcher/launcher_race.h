// The start screen's "racing" skin (ui/launcher/launcher_race.cpp): its main page as an arcade kart racer's menu, a
// column of slanted cards on the left with Play first and a panel on the right with the profile, the controllers and
// the game files' state, over a blue backdrop with a chequered band. Picked with MKW_LAUNCHER_SKIN=racing (General tab
// on the start screen). The main page is drawn here, with the home skin's context and actions (launcher_home.h):
// launcher.cpp fills one and does the other the same way for both. The other pages (Settings, Game files, Mods,
// Profiles, Tools, the file browser) stay launcher.cpp's, in the skin's palette (launcher_look.h) and with its chrome:
// the backdrop, a navy slab under their column and their title on a yellow tab. ImGui's thread only.
#pragma once
#include "imgui.h"
#include "ui/launcher/launcher_home.h"   // HomeCtx, HomeAction

bool launcher_race_on(void);    // MKW_LAUNCHER_SKIN is "racing"
ImU32 launcher_race_bg(void);   // the page's colour (a page's fade)
// The blue backdrop, its band, stripes and strip. foot: the dark bar over the strip that the main page's foot is on.
void launcher_race_backdrop(ImDrawList *dl, float w, float h, bool foot = true);
HomeAction launcher_race_page(const HomeCtx &c);   // the main page, once a frame
// A page other than the main one, in a window w by h at scale s. In: its window as the classic look lays it (pos, size,
// its padding). Out: the same clear of the window's edges and of the chequered strip, the slab drawn under it on dl.
void launcher_race_slab(ImDrawList *dl, float w, float h, float s, ImVec2 *pos, ImVec2 *size, ImVec2 *pad);
// That page's title, first in its window: the yellow tab at the slab's upper left corner, drawn on dl (under the
// window), and one item as high as the tab, so what comes next is laid out under it.
void launcher_race_title(ImDrawList *dl, const char *title, float s);
void launcher_race_free(void);   // what the skin holds, before the renderer goes
