// A scripted input for the start screen's tests (launcher_script.h). Why: the start screen's shots (MKW_LAUNCHER_SHOT)
// show a page but take no input, and tools/run/vpad.py drives it only on Linux (uinput inside gamescope). This plays
// the input inside the program, so the same test runs on Windows and with the window hidden (MKW_LAUNCHER_HIDDEN=1).
//
// MKW_LAUNCHER_INPUT=<frame>:<step>[;<frame>:<step>...], steps in rising frame order:
//   key=<left|right|up|down|enter|esc|tab|space|backspace|delete|e|ctrl+a>   a key, down for two frames
//   pad=<a|b|x|y|left|right|up|down>   a gamepad button by position (a: the lower face button, y: the upper one)
//   mouse=<x>,<y>                      the pointer, in thousandths of the window's width and height
//   click, rclick                      the left or right mouse button, down for two frames
//   text=<UTF-8>                       typed into the field that has the keyboard (no ';' in it)
//   shot=<name>                        this frame saved as <MKW_LAUNCHER_SHOT_OUT>-<name>.png
//   quit                               the start screen closes, as its Quit does
// Example: MKW_LAUNCHER_INPUT="20:key=down;30:shot=dock;40:key=enter;60:shot=page;70:quit"
// A step that does not parse is logged and the rest of the script dropped: a test must not go on from a wrong state.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "imgui.h"
#include "ui/launcher/launcher_script.h"

extern "C" void rt_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

namespace {
struct Step {
    long frame;
    char what[200];   // "key=down": the longest is a text step, an address typed into the link dialog
};
struct Held {   // a key or button to let go of
    long until;
    ImGuiKey key;   // ImGuiKey_None: a mouse button
    int button;
};
Step g_steps[96];
int g_count = -1, g_next;   // -1: MKW_LAUNCHER_INPUT not read yet
Held g_held[8];
char g_shot[64];

struct Name {
    const char *name;
    ImGuiKey key;
};
const Name kKeys[] = {
    {"left", ImGuiKey_LeftArrow}, {"right", ImGuiKey_RightArrow}, {"up", ImGuiKey_UpArrow}, {"down", ImGuiKey_DownArrow},
    {"enter", ImGuiKey_Enter},    {"esc", ImGuiKey_Escape},       {"tab", ImGuiKey_Tab},    {"space", ImGuiKey_Space},
    {"backspace", ImGuiKey_Backspace}, {"delete", ImGuiKey_Delete}, {"e", ImGuiKey_E},      {"a", ImGuiKey_A},
};
const Name kPad[] = {
    {"a", ImGuiKey_GamepadFaceDown},  {"b", ImGuiKey_GamepadFaceRight}, {"x", ImGuiKey_GamepadFaceLeft},
    {"y", ImGuiKey_GamepadFaceUp},    {"left", ImGuiKey_GamepadDpadLeft}, {"right", ImGuiKey_GamepadDpadRight},
    {"up", ImGuiKey_GamepadDpadUp},   {"down", ImGuiKey_GamepadDpadDown},
};

void parse(void) {
    g_count = 0;
    const char *s = getenv("MKW_LAUNCHER_INPUT");
    while (s && *s) {
        char *end;
        long frame = strtol(s, &end, 10);
        bool head = end != s && *end == ':';
        const char *body = head ? end + 1 : end, *stop = strchr(body, ';');
        size_t len = stop ? (size_t)(stop - body) : strlen(body);
        if (!head || frame < 1 || len == 0 || len >= sizeof g_steps[0].what ||
            g_count == (int)(sizeof g_steps / sizeof *g_steps) || (g_count && frame < g_steps[g_count - 1].frame)) {
            rt_log("launcher: MKW_LAUNCHER_INPUT: step %d does not parse (<frame>:<step>, rising frames, at most %d): "
                   "the script stops before it", g_count + 1, (int)(sizeof g_steps / sizeof *g_steps));
            return;
        }
        Step &st = g_steps[g_count++];
        st.frame = frame;
        memcpy(st.what, body, len);
        st.what[len] = 0;
        s = stop ? stop + 1 : nullptr;
    }
    if (g_count) rt_log("launcher: MKW_LAUNCHER_INPUT: %d steps, the last at frame %ld", g_count, g_steps[g_count - 1].frame);
}

void hold(long frame, ImGuiKey key, int button) {
    for (Held &h : g_held)
        if (!h.until) {
            h = {frame + 2, key, button};
            return;
        }
}

template <size_t N> ImGuiKey find(const Name (&table)[N], const char *name) {
    for (const Name &k : table)
        if (!strcmp(k.name, name)) return k.key;
    return ImGuiKey_None;
}
}   // namespace

const char *launcher_script(long frame, float w, float h, bool *quit) {
    if (g_count < 0) parse();
    if (!g_count) return nullptr;
    ImGuiIO &io = ImGui::GetIO();
    // ImGui reads pad buttons only when its back end reports a pad, and SDL's clears that each frame with none plugged
    io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
    for (Held &hd : g_held)
        if (hd.until && frame >= hd.until) {
            if (hd.key != ImGuiKey_None) io.AddKeyEvent(hd.key, false);
            else io.AddMouseButtonEvent(hd.button, false);
            hd.until = 0;
        }
    const char *shot = nullptr;
    for (; g_next < g_count && g_steps[g_next].frame <= frame; g_next++) {
        const char *s = g_steps[g_next].what;
        bool ok = true;
        if (!strncmp(s, "key=", 4)) {
            bool ctrl = !strncmp(s + 4, "ctrl+", 5);
            ImGuiKey k = find(kKeys, s + (ctrl ? 9 : 4));
            ok = k != ImGuiKey_None;
            if (ok && ctrl) io.AddKeyEvent(ImGuiMod_Ctrl, true), hold(frame, ImGuiMod_Ctrl, 0);
            if (ok) io.AddKeyEvent(k, true), hold(frame, k, 0);
        } else if (!strncmp(s, "pad=", 4)) {
            ImGuiKey k = find(kPad, s + 4);
            ok = k != ImGuiKey_None;
            if (ok) io.AddKeyEvent(k, true), hold(frame, k, 0);
        } else if (!strncmp(s, "mouse=", 6)) {
            int x, y;
            ok = sscanf(s + 6, "%d,%d", &x, &y) == 2 && x >= 0 && x <= 1000 && y >= 0 && y <= 1000;
            if (ok) io.AddMousePosEvent(w * x / 1000.0f, h * y / 1000.0f);
        } else if (!strcmp(s, "click") || !strcmp(s, "rclick")) {
            int b = *s == 'r';
            io.AddMouseButtonEvent(b, true), hold(frame, ImGuiKey_None, b);
        } else if (!strncmp(s, "text=", 5)) {
            io.AddInputCharactersUTF8(s + 5);
        } else if (!strncmp(s, "shot=", 5) && s[5]) {
            snprintf(g_shot, sizeof g_shot, "%s", s + 5);
            shot = g_shot;
        } else if (!strcmp(s, "quit")) {
            *quit = true;
        } else {
            ok = false;
        }
        if (!ok) {
            rt_log("launcher: MKW_LAUNCHER_INPUT: unknown step \"%s\" at frame %ld: the script stops there", s, frame);
            g_count = g_next;   // nothing after a wrong step
            *quit = true;       // and no window left waiting on a test that cannot finish
            break;
        }
    }
    return shot;
}
