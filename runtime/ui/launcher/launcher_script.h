// A scripted input for the start screen's tests (ui/launcher/launcher_script.cpp): MKW_LAUNCHER_INPUT plays keys, pad
// buttons, the mouse and typed text at given frames and names the frames to save, so a page's input can be checked
// with nobody at the machine and no window on its screen. ImGui's thread.
#pragma once

// The steps of this frame, between the back ends' NewFrame and ImGui::NewFrame (the events go to ImGui's queue, after
// the back ends' own). w, h: the window in pixels, for the mouse steps. Returns the name of a shot to save once the
// frame is drawn (nullptr: none) and sets *quit on the script's "quit". Without MKW_LAUNCHER_INPUT it does nothing.
const char *launcher_script(long frame, float w, float h, bool *quit);
