// The menu. Three threads, one job each:
//   the game's window    says "the menu key was pressed" (VISE's key callback), nothing more
//   a clear window       over the game's takes keyboard and mouse while the menu is open; the game reads some of them past any
//                        window, so its controls are off as well (view.hpp)
//   the overlay          draws the last picture the tick made (no natives there)
// Everything that is decided is decided on the tick. Included inside soulswapper.cpp's namespace.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "layer_names.hpp"
#include "women_groups.hpp"
enum class Page { Main, People, Person, Sliders, Eyes, Skin, Characters, Character, Others, Find };
struct MenuRow {
    std::string text, value;
    int act = 0;         // 0: only text
    bool adjust = false;
    bool mark = false;   // this one is on Lucia
    bool head = false;   // the name of a group of rows
    bool reset = false;  // it is not at its own value: a "reset" button shows
    bool step = false;   // one of a list: arrows show
    std::string file;
    int arg = 0, arg2 = 0;
    int rgb = -1;    // a colour to show
    float bar = -1;  // 0..1: where a value stands between its ends
    int tick = -1;   // a switch: 0 off, 1 on
    int fold = -1;   // a list that folds out: 0 closed, 1 open
    bool field = false;  // the box what is typed goes into
    int track = 0;   // its bar is painted: 1 with every hue, 2 from colour c0 to colour c1
    int c0 = 0, c1 = 0, knob = -1;  // and the colour its knob shows
};
enum Typing { T_NONE, T_PERSON, T_CHAR, T_EYE_NEW, T_EYE };
int g_menu_side = 0;  // the giant tab that is open: 0 Lucia, 1 Jason
struct Menu {
    bool open = false;
    Page page = Page::Main;
    int cur = 0;
    int top = 0;         // the first row shown
    int drag = -1;       // the row whose bar the mouse holds
    bool hot = false;    // the mouse is on Back
    std::vector<std::pair<Page, int>> back;  // the pages Back leads through, and the row that was chosen there
    std::string file;    // the person of the Person page
    std::string chr;     // the character of the Character page
    std::string find;    // what is searched for on the Find page
    int fold = -1;       // ... and the list that is open there
    int typing = T_NONE;
    std::string text;
    int sure = 0;        // the row that asked "sure?"
    int rgb = 0x525E45;  // the colour being mixed
    float hsv[3] = {};   // the same as hue, saturation and brightness, each 0..1: what the bars move
    bool eye_wait = false;  // the mouse is moving a bar: the colour goes on when it lets go
    int eye_at = -1;     // the saved colour that was chosen last: the one to rename or delete
    std::vector<MenuRow> rows;
    int tab = 0;         // of the Sliders page
    bool beside = false, turning = false, panning = false;  // the mouse is next to the menu; it holds her and turns her, or moves the picture
    float mx = 0, my = 0;  // ... from here
    std::map<uint32_t, float> live;  // her body controls as they are, for the ones the game moves
    double near_at = 0, drawn_at = 0, live_at = 0;
    bool dirty = true;
} g_menu;
enum Act {
    A_NONE, A_ADD, A_PEOPLE, A_OPEN, A_BODY, A_EYES, A_PUT, A_COPY, A_RENAME, A_REMOVE, A_SLIDE, A_SLIDE_CLEAR, A_TAB_CLEAR, A_BOUNCE, A_BOUNCE_CLEAR,
    A_MIX, A_EYES_ON, A_EYES_OFF, A_PRESET, A_EYE_SAVE, A_EYE_USE, A_EYE_RENAME, A_EYE_REMOVE, A_SKIN, A_SKIN_SET, A_SKIN_CLEAR, A_PICK, A_TAN_SHAPE, A_VEIN_KIND, A_NUDE,
    A_CHARS, A_CHAR_NEW, A_CHAR_OPEN, A_CHAR_USE, A_CHAR_OVER, A_CHAR_RENAME, A_CHAR_REMOVE, A_TRY, A_CAM_RESET, A_TAB, A_RESET, A_BACK,
    A_OTHERS, A_OTHER, A_UNDO, A_FIND, A_FETCH, A_FIELD, A_FOLD, A_BODY_VARIANT, A_OWN_WEIGHT, A_HAIR, A_GLASSES
};
struct Preset {
    const char* name;
    int rgb;
};
constexpr Preset PRESETS[] = {{"Green-grey", 0x525E45}, {"Dark brown", 0x3B2616}, {"Brown", 0x6B4A2E}, {"Hazel", 0x7A6238}, {"Amber", 0x9A6B25},
                              {"Green", 0x4F7446}, {"Blue", 0x4E7396}, {"Light blue", 0x86A9C2}, {"Grey", 0x77808A}};
// Each tab and page keeps the zoom and the push the user gave it, and gets them back; the turn round her is one for all.
struct Framing {
    float closer = 1, aside = 0, higher = 0;
};
std::map<int, Framing> g_framings;
int g_framing_of = -1;
// A colour as hue, saturation and brightness (each 0..1), and back. A grey or a black has no hue: the one given stays.
int hsv_rgb(float h, float s, float v)
{
    h = (h - std::floor(h)) * 6;
    const int i = static_cast<int>(h) % 6;
    const float f = h - std::floor(h), p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    const float c[6][3] = {{v, t, p}, {q, v, p}, {p, v, t}, {p, q, v}, {t, p, v}, {v, p, q}};
    return static_cast<int>(std::lround(c[i][0] * 255)) << 16 | static_cast<int>(std::lround(c[i][1] * 255)) << 8 | static_cast<int>(std::lround(c[i][2] * 255));
}
void rgb_hsv(int rgb, float* o)
{
    const float r = (rgb >> 16 & 255) / 255.f, g = (rgb >> 8 & 255) / 255.f, b = (rgb & 255) / 255.f, mx = std::max({r, g, b}), d = mx - std::min({r, g, b});
    o[2] = mx, o[1] = mx > 0 ? d / mx : 0;
    if (d <= 0)
        return;
    const float h = (mx == r ? std::fmod((g - b) / d, 6.f) : mx == g ? (b - r) / d + 2 : (r - g) / d + 4) / 6;
    o[0] = h < 0 ? h + 1 : h;
}
// The Sliders page: the body's tabs, then the hat fit, the bounce and the skin.
constexpr int BODY_TABS = static_cast<int>(std::size(people::TABS)), HAT_TAB = BODY_TABS, BOUNCE_TAB = BODY_TABS + 1, SKIN_TAB = BODY_TABS + 2, TABS = BODY_TABS + 3;
int tabs() { return TABS; }  // Jason has "Hair" where Lucia has "Bounce"
const char* tab_name(int k) { return k < BODY_TABS ? people::TABS[k] : k == HAT_TAB ? "Gear" : k == SKIN_TAB ? "Skin" : g_side ? "Hair" : "Bounce"; }

// ---- Keys: from the window's thread to the tick
enum class In { Key, Move, Down, Up, Wheel, MDown };
struct Input {
    In what = In::Key;
    int key = 0;         // a key code, or 0x10000 + a typed character; the wheel's steps
    float x = 0, y = 0;  // the mouse: 0..1 of the game's picture
};
std::mutex g_key_mx;
std::vector<Input> g_keys;
void push_key(int k)
{
    std::lock_guard<std::mutex> lk(g_key_mx);
    if (g_keys.size() < 64)
        g_keys.push_back({In::Key, k});
}
void push_mouse(In what, float x, float y, int steps = 0)
{
    std::lock_guard<std::mutex> lk(g_key_mx);
    if (what == In::Move && !g_keys.empty() && g_keys.back().what == In::Move)
        g_keys.back() = {what, 0, x, y};  // only where it is now counts
    else if (g_keys.size() < 64 || what == In::Up)
        g_keys.push_back({what, steps, x, y});
}
std::atomic<bool> g_want_open{false}, g_want_add{false};
std::atomic<bool> g_grabbed{false};  // the keyboard should be ours
std::atomic<HWND> g_game_window{nullptr};
HANDLE g_ui_thread = nullptr;
std::atomic<bool> g_ui_stop{false};
LRESULT CALLBACK ui_proc(HWND w, UINT m, WPARAM a, LPARAM b)
{
    if (m == WM_KEYDOWN || (m == WM_SYSKEYDOWN && a == VK_F10)) {
        const bool held = (b & (1 << 30)) != 0;  // a key held down moves the bar and the values, nothing else
        if (!held || (a >= VK_PRIOR && a <= VK_DOWN) || a == VK_BACK)
            push_key(static_cast<int>(a));
        return 0;
    }
    if (m == WM_CHAR) {
        if (a >= 32 && a < 127)
            push_key(0x10000 + static_cast<int>(a));
        return 0;
    }
    const bool down = m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK || m == WM_MBUTTONDOWN || m == WM_MBUTTONDBLCLK, up = m == WM_LBUTTONUP || m == WM_MBUTTONUP;
    if (m == WM_MOUSEMOVE || down || up) {
        static POINT last{-1, -1};  // Windows also sends moves when nothing moved
        const POINT at{static_cast<short>(LOWORD(b)), static_cast<short>(HIWORD(b))};
        RECT c{};
        GetClientRect(w, &c);
        if (c.right < 2 || c.bottom < 2 || (m == WM_MOUSEMOVE && at.x == last.x && at.y == last.y))
            return 0;
        last = at;
        if (up)
            ReleaseCapture();
        else if (down)
            SetCapture(w);  // a bar can be pulled past its end
        push_mouse(m == WM_MOUSEMOVE ? In::Move : up ? In::Up : m == WM_MBUTTONDOWN || m == WM_MBUTTONDBLCLK ? In::MDown : In::Down, float(at.x) / c.right, float(at.y) / c.bottom);
        return 0;
    }
    if (m == WM_CAPTURECHANGED) {
        push_mouse(In::Up, -1, -1);
        return 0;
    }
    if (m == WM_MOUSEWHEEL) {
        static int rest = 0;
        rest += GET_WHEEL_DELTA_WPARAM(a);
        if (const int n = rest / WHEEL_DELTA)
            rest -= n * WHEEL_DELTA, push_mouse(In::Wheel, 0, 0, n);
        return 0;
    }
    if (m == WM_CLOSE)
        return 0;
    return DefWindowProcW(w, m, a, b);
}
DWORD WINAPI ui_run(void* self)
{
    WNDCLASSW c{};
    c.lpfnWndProc = &ui_proc, c.hInstance = static_cast<HINSTANCE>(self), c.lpszClassName = L"soulswapper_keys", c.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassW(&c);
    HWND w = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, c.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, c.hInstance, nullptr);
    if (w)
        SetLayeredWindowAttributes(w, 0, 1, LWA_ALPHA);
    bool shown = false;
    while (w && !g_ui_stop.load()) {
        MsgWaitForMultipleObjects(0, nullptr, FALSE, g_grabbed.load() ? 30 : 100, QS_ALLINPUT);
        for (MSG m; PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE);)
            TranslateMessage(&m), DispatchMessageW(&m);
        const HWND game = g_game_window.load(), front = GetForegroundWindow();
        if (g_grabbed.load() && IsWindow(game)) {
            if (front == game) {  // only from the game: never from another program the user went to
                POINT o{0, 0};
                RECT area{};
                ClientToScreen(game, &o);
                GetClientRect(game, &area);
                SetWindowPos(w, HWND_TOP, o.x, o.y, std::max(1L, area.right), std::max(1L, area.bottom), SWP_SHOWWINDOW | SWP_NOACTIVATE);
                SetForegroundWindow(w);
                SetFocus(w);
                ClipCursor(nullptr);  // the game keeps the pointer in its middle
                if (!shown)
                    SetCursorPos(o.x + static_cast<int>(area.bottom * 0.42f), o.y + static_cast<int>(area.bottom * 0.23f));  // on the menu
                shown = true;
            }
        } else if (shown) {
            ShowWindow(w, SW_HIDE);
            shown = false;
            if ((front == w || !front) && IsWindow(game))
                SetForegroundWindow(game);
        }
    }
    if (w)
        DestroyWindow(w);
    UnregisterClassW(c.lpszClassName, c.hInstance);
    return 0;
}
void VISE_CALL on_key(void*, uint32_t vk, int32_t down, uint32_t mods)
{
    if (!down || (mods & VISE_KEY_MOD_REPEAT) || g_grabbed.load())
        return;
    const bool shift = mods & VISE_KEY_MOD_SHIFT, ctrl = mods & VISE_KEY_MOD_CTRL, alt = mods & VISE_KEY_MOD_ALT;
    const bool open = key_hit(g_menu_key.load(), vk, shift, ctrl, alt);
    if (open || key_hit(g_add_key.load(), vk, shift, ctrl, alt)) {
        DWORD pid = 0;
        const HWND f = GetForegroundWindow();
        if (f && GetWindowThreadProcessId(f, &pid) && pid == GetCurrentProcessId())
            g_game_window.store(f);
        (open ? g_want_open : g_want_add).store(true);
    }
}


// ---- The picture: made on the tick, drawn by the overlay
struct Picture {
    bool open = false;
    std::string title, sub, foot, foot2, say, edit;
    std::vector<MenuRow> rows;
    int cur = 0, top = 0;
    bool hot = false, main = false;
    int side = 0;
};
// Where things are, in a picture 1080 high. The drawing and the mouse go by the same numbers.
namespace at {
constexpr float NOTE_Y = 70, WHO_Y = 60, WHO_H = 104, WHO_W = 326, WHO_STEP = 334;  // a notice while the menu is closed; the two giant tabs over the menu
constexpr float X = 48, Y = 150, W = 660, HEAD = 116, ROWS = Y + HEAD + 12, LINE = 34, BAR = 360, BAR_END = 540, TAB_W = (W - 16) / static_cast<float>(TABS), BACK = X + W - 98, BACK_W = 84, BACK_Y = Y + 12, BACK_H = 30;
constexpr float RESET = X + W - 70, RESET_W = 54, VALUE = RESET - 10;  // on a row with a bar: its value ends at VALUE, then the reset button
constexpr float STEP_L = X + W - 236, STEP_R = X + W - 46, STEP_W = 30;   // the arrows of a row that is one of a list
constexpr int SHOWN = 19;
constexpr float FACE = 104, FACE_X = X + 26, FACE_Y = Y - 10, TITLE = X + 158;  // the face on its blob at the left of the head, over the top edge; the title beside it
float scale(float height) { return std::clamp(height / 1080.f, 0.6f, 3.f); }
}  // namespace at
std::atomic<float> g_view_w{1920}, g_view_h{1080};
std::mutex g_pic_mx;
Picture g_pic;
std::atomic<bool> g_pic_any{false};
void VISE_CALL on_hud(void*, const vise_draw_api_v1* d)
{
    eyes_while_paused();
    if (d && d->viewport_height >= 200)
        g_view_w.store(d->viewport_width), g_view_h.store(d->viewport_height);
    if (!g_pic_any.load() || !d || d->viewport_height < 200 || !d->draw_rect || !d->draw_text)
        return;
    Picture p;
    {
        std::lock_guard<std::mutex> lk(g_pic_mx);
        p = g_pic;
    }
    const float s = at::scale(d->viewport_height);
    const bool px = d->size >= offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void*) && d->draw_text_px;
    const auto text = [&](float x, float y, const std::string& t, float size, int weight, float r, float g, float b, int align = VISE_TEXT_ALIGN_LEFT) {
        const vise_str_view_t v{t.data(), static_cast<decltype(vise_str_view_t::len)>(t.size())};
        if (px)
            d->draw_text_px(d->ctx, x, y, v, size * s, weight, r, g, b, 1, align);
        else
            d->draw_text(d->ctx, x, y, v, size * s / 13.f, r, g, b, 1, align);
    };
    const auto box = [&](float x, float y, float w, float h, float r, float g, float b, float a, float round) { d->draw_rect(d->ctx, x * s, y * s, w * s, h * s, r, g, b, a, round * s); };
    // The look: a near-black panel with a hot pink edge, an orange head with pink paint across it and the face on a
    // lime blob, white capitals, the row the keys are on in lime, values in orange, a pink foot that drips. All of it is
    // plain boxes and the overlay's own bold text, a few hundred of them: nothing here is costly to draw.
    struct C {
        float r, g, b;
    };
    const C BG{0.071f, 0.031f, 0.071f}, PINK = p.side ? C{0.f, 0.984f, 1.f} : C{1.f, 0.106f, 0.608f}, LIME{0.549f, 1.f, 0.102f}, ORANGE{1.f, 0.416f, 0.f}, AMBER = p.side ? C{1.f, 0.482f, 0.f} : C{1.f, 0.541f, 0.122f}, HEAD = p.side ? AMBER : ORANGE, WHITE{1, 1, 1}, GREY{0.42f, 0.353f, 0.42f}, DIM{0.74f, 0.68f, 0.74f};
    static constexpr int LEFT = VISE_TEXT_ALIGN_LEFT, MID = VISE_TEXT_ALIGN_CENTER, RIGHT = VISE_TEXT_ALIGN_RIGHT, BOLD = VISE_TEXT_WEIGHT_BOLD;
    const auto rect = [&](float rx, float ry, float rw, float rh, C c, float a = 1, float round = 0) { d->draw_rect(d->ctx, rx, ry, rw, rh, c.r, c.g, c.b, a, round); };
    const auto frame = [&](float rx, float ry, float rw, float rh, C c, float th) { rect(rx, ry, rw, th, c), rect(rx, ry + rh - th, rw, th, c), rect(rx, ry + th, th, rh - 2 * th, c), rect(rx + rw - th, ry + th, th, rh - 2 * th, c); };
    const auto disc = [&](float cx, float cy, float rad, C c) { rect(cx - rad, cy - rad, 2 * rad, 2 * rad, c, 1, rad); };
    const auto upper = [](std::string t) {  // capitals, as the look has them: the plain letters only, so that other writing stays whole
        for (char& c : t)
            if (c >= 'a' && c <= 'z')
                c = static_cast<char>(c - 32);
        return t;
    };
    const auto width = [&](const std::string& t, float size) {
        float tw = 0, th = 0;
        if (px && d->measure_text_px)
            d->measure_text_px(d->ctx, vise_str_view_t{t.data(), static_cast<decltype(vise_str_view_t::len)>(t.size())}, size * s, BOLD, &tw, &th);
        return tw > 0 ? tw : t.size() * size * s * 0.62f;
    };
    // Makes a text go in the room it has: smaller first, down to seven tenths, then cut short. Gives the size to draw at.
    const auto fit = [&](std::string& t, float size, float room) {
        float z = size;
        while (z > size * 0.7f && width(t, z) > room)
            z -= 0.5f;
        while (t.size() > 4 && width(t, z) > room)
            t.resize(t.size() - 4), t += "..";
        return z;
    };
    const auto say = [&](float tx, float ty, const std::string& t, float size, C c, int align = LEFT, bool fat = true) {
        text(tx, ty, t, size, BOLD, c.r, c.g, c.b, align);
        if (fat)  // the same again a hair to the side: thicker than the overlay's boldest
            text(tx + 0.6f * s, ty, t, size, BOLD, c.r, c.g, c.b, align);
    };
    const auto lit = [&](float tx, float ty, const std::string& t, float size, C c, int align = LEFT, bool fat = true) { say(tx + 1.5f * s, ty + 1.5f * s, t, size, C{0, 0, 0}, align, false), say(tx, ty, t, size, c, align, fat); };
    const float w = at::W * s, x = at::X * s, line = at::LINE * s;
    float y = at::NOTE_Y * s;
    if (!p.open) {
        if (p.say.empty())
            return;
        std::string t = upper(p.say);
        const float z = fit(t, 16, w - 44 * s);
        rect(x, y, w, 46 * s, BG, 0.96f);
        frame(x, y, w, 46 * s, PINK, 3 * s);
        rect(x, y, 8 * s, 46 * s, LIME);
        lit(x + 24 * s, y + 13 * s, t, z, WHITE);
        return;
    }
    y = at::Y * s;
    const int n = static_cast<int>(p.rows.size()), from = std::clamp(p.top, 0, std::max(0, n - at::SHOWN)), to = std::min(n, from + at::SHOWN);
    const float rows_h = at::LINE * (to - from), h = (at::HEAD + rows_h + 92) * s, bottom = y + h, head = at::HEAD * s;
    for (const auto& [dx, dw, len] : std::initializer_list<std::array<float, 3>>{{10, 14, 20}, {36, 13, 46}, {58, 20, 78}, {148, 17, 50}, {176, 13, 26}, {300, 14, 44}, {322, 20, 92}, {352, 12, 22}, {436, 15, 38}, {460, 13, 20}, {556, 19, 64}, {586, 14, 34}, {630, 16, 18}})
        rect(x + dx * s, bottom - dw * s, dw * s, (len + dw) * s, PINK, 1, dw * s / 2);  // the foot's paint runs down
    for (const int k : {1 - p.side, p.side}) {  // the giant tabs: the open one is higher, in its colour, and goes over into the menu
        const bool on = k == p.side;
        const float bx = x + at::WHO_STEP * k * s, by = (at::WHO_Y + (on ? 0 : 14)) * s, bw = at::WHO_W * s, bh = at::WHO_H * s;
        rect(bx - 4 * s, by - 4 * s, bw + 8 * s, bh + 6 * s, on ? PINK : GREY, 1, 16 * s);
        rect(bx, by, bw, bh, on ? PINK : BG, 1, 13 * s);
        const std::string name = upper(WHOS[k]->name);
        const float size = on ? 34.f : 24.f, tx = bx + bw / 2, ty = by + (on ? 14 : 13) * s;
        if (on)
            for (const auto& [ox, oy] : std::initializer_list<std::array<float, 2>>{{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-0.7f, -0.7f}, {0.7f, -0.7f}, {-0.7f, 0.7f}, {0.7f, 0.7f}})
                say(tx + ox * 3 * s, ty + oy * 3 * s, name, size, BG, MID, false);
        say(tx, ty, name, size, on ? WHITE : DIM, MID, on);
    }
    rect(x - 4 * s, y - 4 * s, w + 8 * s, h + 8 * s, PINK);  // the edge
    rect(x, y, w, h, BG);
    rect(x, y, w, head, HEAD);  // the head, and pink paint across it
    rect(x, y + 12 * s, 260 * s, 64 * s, PINK, 1, 32 * s);
    rect(x + 180 * s, y + 34 * s, 270 * s, 66 * s, PINK, 1, 33 * s);
    rect(x + 400 * s, y + 6 * s, 260 * s, 62 * s, PINK, 1, 31 * s);
    rect(x + 520 * s, y + 50 * s, 140 * s, 46 * s, PINK, 1, 23 * s);
    rect(x + 226 * s, y + 80 * s, 12 * s, 34 * s, PINK, 1, 6 * s);
    rect(x + 470 * s, y + 50 * s, 10 * s, 52 * s, PINK, 1, 5 * s);
    rect(x + 600 * s, y + 80 * s, 13 * s, 32 * s, PINK, 1, 6.5f * s);
    for (const auto& [dx, dy, rad] : std::initializer_list<std::array<float, 3>>{{150, 100, 7}, {166, 88, 4}, {500, 20, 6}, {516, 10, 3}, {640, 96, 8}, {622, 104, 4}, {446, 104, 4}})
        disc(x + dx * s, y + dy * s, rad * s, LIME);
    {  // the face, on a lime blob that sticks out over the top
        const float fs = at::FACE * s, cell = fs / face::CELLS, fx = at::FACE_X * s, fy = at::FACE_Y * s, cx = fx + fs / 2, cy = fy + fs / 2, rad = fs / 2 + 10 * s;
        disc(cx, cy, rad + 5 * s, BG), disc(cx + rad * 0.72f, cy + rad * 0.62f, 16 * s, BG), disc(cx - rad * 0.8f, cy - rad * 0.5f, 13 * s, BG);
        disc(cx, cy, rad, LIME), disc(cx + rad * 0.72f, cy + rad * 0.62f, 11 * s, LIME), disc(cx - rad * 0.8f, cy - rad * 0.5f, 8 * s, LIME);
        for (const auto& r : face::RUNS)
            d->draw_rect(d->ctx, fx + r.x * cell, fy + r.y * cell, r.n * cell + 0.5f, cell + 0.5f, (r.rgb >> 16 & 255) / 255.f, (r.rgb >> 8 & 255) / 255.f, (r.rgb & 255) / 255.f, 1, 0);
    }
    {  // the title, painted: white with a thick dark edge
        std::string t = upper(p.title), sub = upper(p.sub);
        const float tx = at::TITLE * s, ty = y + 18 * s, z = fit(t, 40, (at::BACK - 14 - at::TITLE) * s), e = 3 * s;
        say(tx + 5 * s, ty + 6 * s, t, z, PINK, LEFT, false);
        for (const auto& [ox, oy] : std::initializer_list<std::array<float, 2>>{{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-0.7f, -0.7f}, {0.7f, -0.7f}, {-0.7f, 0.7f}, {0.7f, 0.7f}})
            say(tx + ox * e, ty + oy * e, t, z, BG, LEFT, false);
        say(tx, ty, t, z, WHITE);
        const float zs = fit(sub, 14, (at::X + at::W - 16 - at::TITLE) * s);
        say(tx, y + 80 * s, sub, zs, BG, LEFT, false);
        say((at::BACK + at::BACK_W / 2) * s, y + 50 * s, "V" SOULSWAPPER_VERSION, 13, BG, MID, false);
    }
    rect(at::BACK * s, at::BACK_Y * s, at::BACK_W * s, at::BACK_H * s, p.hot ? LIME : BG);
    say((at::BACK + at::BACK_W / 2) * s, (at::BACK_Y + 6) * s, p.main ? "CLOSE" : "BACK", 15, p.hot ? BG : WHITE, MID);
    if (n > at::SHOWN) {  // where the shown rows are among all of them
        const float all = rows_h - 8, len = std::max(24.f, all * at::SHOWN / n), pos = (all - len) * from / std::max(1, n - at::SHOWN);
        rect((at::X + at::W - 7) * s, (at::ROWS + 4) * s, 4 * s, all * s, GREY, 0.6f, 2 * s);
        rect((at::X + at::W - 7) * s, (at::ROWS + 4 + pos) * s, 4 * s, len * s, PINK, 1, 2 * s);
    }
    y = at::ROWS * s;
    for (int i = from; i < to; ++i, y += line) {
        const MenuRow& r = p.rows[i];
        const bool on = i == p.cur;
        if (r.act == A_TAB) {
            constexpr int count = TABS;
            const float tab_w = (at::W - 16) / count;
            for (int k = 0; k < count; ++k) {
                const float tx = x + (8 + tab_w * k) * s, tw = tab_w * s - 4 * s, th = line - 5 * s;
                const bool now = k == r.arg;
                if (now)
                    rect(tx + 2 * s, y, tw, th, ORANGE);
                frame(tx + 2 * s, y, tw, th, now ? (on ? LIME : ORANGE) : GREY, (now && on ? 3 : 2) * s);  // lime round it: the keys are on the tabs
                const char* tn = k < BODY_TABS ? people::TABS[k] : k == HAT_TAB ? "Gear" : k == SKIN_TAB ? "Skin" : p.side ? "Hair" : "Bounce";
                say(tx + tab_w * s / 2, y + 7 * s, upper(tn), 14, now ? BG : WHITE, MID, now);
            }
            continue;
        }
        if (r.head) {
            say(x + 24 * s, y + 10 * s, upper(r.text), 13, LIME, LEFT, false);
            rect(x + 24 * s, y + line - 6 * s, w - 48 * s, 3 * s, PINK);
            continue;
        }
        if (r.field) {  // the search box: what is typed, or what to do
            rect(x + 24 * s, y + 1 * s, w - 48 * s, line - 6 * s, BG);
            frame(x + 24 * s, y + 1 * s, w - 48 * s, line - 6 * s, on ? LIME : GREY, (on ? 3 : 2) * s);
            std::string t = upper(r.text.empty() ? "Type a name to search" : r.text + "_");
            const float z = fit(t, 15, w - 72 * s);
            say(x + 36 * s, y + 7 * s, t, z, r.text.empty() ? DIM : WHITE, LEFT, !r.text.empty());
            continue;
        }
        if (on)  // the row the keys are on: a lime strip a little wider than the panel
            rect(x - 8 * s, y, w + 16 * s, line - 2 * s, LIME);
        const C ink = on ? BG : r.fold >= 0 ? LIME : r.act ? WHITE : DIM, dim = on ? BG : r.act ? AMBER : DIM;
        const auto put = [&](float tx, float ty, const std::string& t, float size, C c, int align = LEFT, bool fat = false) { on ? say(tx, ty, t, size, c, align, fat) : lit(tx, ty, t, size, c, align, fat); };
        if (r.mark)
            disc(x + 16 * s, y + 16 * s, 5 * s, on ? BG : PINK);
        float right = x + w - 24 * s;
        std::string value = upper(r.value);
        if (r.rgb >= 0) {
            rect(right - 50 * s, y + 5 * s, 50 * s, 22 * s, on ? BG : WHITE);
            d->draw_rect(d->ctx, right - 48 * s, y + 7 * s, 46 * s, 18 * s, ((r.rgb >> 16) & 255) / 255.f, ((r.rgb >> 8) & 255) / 255.f, (r.rgb & 255) / 255.f, 1, 0);
            right -= 62 * s;
        }
        float room = right - x - 28 * s;  // what the name has; a value takes its share below
        if (r.bar >= 0) {
            const float bar = at::BAR * s, len = (at::BAR_END - at::BAR) * s, knob = bar + len * r.bar, mid = r.adjust && r.arg2 == 1 ? bar + len / 2 : bar, cy = y + 16 * s;
            const auto shade = [](int c) { return C{(c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f}; };
            if (r.track) {  // a painted bar: every hue, or from one colour to another, in 30 steps
                constexpr int STEPS = 30;
                rect(bar - 2 * s, cy - 8 * s, len + 4 * s, 16 * s, on ? BG : WHITE);
                for (int k = 0; k < STEPS; ++k) {
                    const float f = (k + 0.5f) / STEPS;
                    const C a = shade(r.c0), b = shade(r.c1), c = r.track == 1 ? shade(hsv_rgb(f, 1, 1)) : C{a.r + (b.r - a.r) * f, a.g + (b.g - a.g) * f, a.b + (b.b - a.b) * f};
                    rect(bar + len * k / STEPS, cy - 6 * s, len / STEPS + 0.5f, 12 * s, c);
                }
            } else {
                rect(bar, cy - 5 * s, len, 10 * s, on ? BG : GREY, on ? 0.45f : 1.f, 5 * s);
                rect(std::min(mid, knob), cy - 5 * s, std::fabs(knob - mid), 10 * s, PINK, 1, 5 * s);  // from its own value (or the start) to where it stands
                if (mid != bar)
                    rect(mid - 1.5f * s, cy - 8 * s, 3 * s, 16 * s, on ? BG : WHITE);
            }
            disc(knob, cy, 12 * s, BG), disc(knob, cy, 10 * s, WHITE), disc(knob, cy, 5.5f * s, r.knob >= 0 ? shade(r.knob) : C{0.25f, 0.62f, 0.2f}), disc(knob, cy, 2.5f * s, BG);  // the knob is one of the face's eyes
            room = bar - x - 44 * s;
            const float z = fit(value, 14, (at::VALUE - at::BAR_END - 14) * s);
            put(at::VALUE * s, y + 8 * s, value, z, dim, RIGHT);
            value.clear();
            if (r.reset) {
                rect(at::RESET * s, y + 5 * s, at::RESET_W * s, line - 13 * s, BG);
                frame(at::RESET * s, y + 5 * s, at::RESET_W * s, line - 13 * s, on ? BG : GREY, 2 * s);
                say((at::RESET + at::RESET_W / 2) * s, y + 9 * s, "RESET", 12, WHITE, MID, false);
            }
        }
        if (r.fold >= 0) {  // a list: "+" folds it out, "-" folds it in
            const float bw = 26 * s;
            rect(right - bw, y + 5 * s, bw, line - 13 * s, on ? BG : r.fold ? PINK : ORANGE);
            say(right - bw / 2, y + 6 * s, r.fold ? "-" : "+", 15, on ? LIME : BG, MID);
            right -= bw + 12 * s, room = right - x - 32 * s;
        }
        if (r.tick >= 0) {  // a switch: a box that is orange and says ON, or hollow and says OFF
            const float sw = 48 * s, sh = 22 * s, sx = right - sw, sy = y + 5 * s;
            rect(sx, sy, sw, sh, r.tick ? ORANGE : BG);
            frame(sx, sy, sw, sh, r.tick ? (on ? BG : ORANGE) : GREY, 2 * s);
            say(sx + sw / 2, sy + 4 * s, r.tick == 2 ? "ALL" : r.tick ? "ON" : "OFF", 12, r.tick ? BG : DIM, MID, r.tick > 0);
            right = sx - 12 * s;
            room = right - x - 32 * s;
        }
        if (r.step) {
            for (const float ax : {at::STEP_L, at::STEP_R}) {
                rect(ax * s, y + 5 * s, at::STEP_W * s, line - 13 * s, on ? BG : ORANGE);
                say((ax + at::STEP_W / 2) * s, y + 6 * s, ax == at::STEP_L ? "<" : ">", 15, on ? LIME : BG, MID);
            }
            const float z = fit(value, 14, (at::STEP_R - at::STEP_L - at::STEP_W - 12) * s);
            put((at::STEP_L + at::STEP_W + at::STEP_R) / 2 * s, y + 8 * s, value, z, dim, MID);
            value.clear();
            room = at::STEP_L * s - x - 44 * s;
        }
        std::string name = upper(r.text);
        if (!value.empty()) {  // a name and a value share the row: the name keeps what it needs, up to three fifths
            const float need = width(name, 17), vz = fit(value, 14, std::max(room * 0.4f, room - need - 20 * s));
            put(right, y + 8 * s, value, vz, dim, RIGHT);
            room -= width(value, vz) + 16 * s;
        }
        const float z = fit(name, 17, room);
        put(x + 32 * s, y + 5 * s + (17 - z) * 0.6f * s, name, z, ink, LEFT, true);
    }
    y += 8 * s;
    if (!p.edit.empty())  // what is being typed stays as typed
        lit(x + 24 * s, y, p.edit, 15, WHITE);
    else if (std::string t = upper(p.say); !t.empty()) {
        const float z = fit(t, 15, w - 48 * s);
        lit(x + 24 * s, y, t, z, LIME, LEFT, false);
    }
    y += 28 * s;
    rect(x, y, w, bottom - y, PINK);  // the foot: what the keys and the mouse do
    for (int k = 0; k < 2; ++k) {
        std::string t = upper(k ? p.foot2 : p.foot);
        const float z = fit(t, 12.5f, w - 48 * s);
        say(x + 24 * s, y + (6 + 19 * k) * s, t, z, BG, LEFT, false);
    }
}

// ---- What the pages hold
bool on_her(const people::Person& p) { return g_look == p.file || g_shape_of == p.file || g_marks_of == p.file || g_tints_of == p.file; }
std::string state_of(const people::Person& p)
{
    if (g_change.on && g_change.file == p.file)
        return "loading...";
    const bool is[4] = {g_look == p.file, g_shape_of == p.file, g_marks_of == p.file, g_tints_of == p.file};
    if (is[0] && is[1] && is[2] && is[3])
        return "all of her on Lucia";
    if (std::string t; on_her(p)) {
        for (int i = 0; i < 4; ++i)
            if (is[i])
                t += (t.empty() ? "" : ", ") + std::string(bring_name(i));
        return t + " on Lucia";
    }
    if (p.builtin)
        return "";
    const auto f = people::fit(p, g_kinds);
    if (f.no.empty())
        return "";
    return std::any_of(p.items.begin(), p.items.end(), [](const auto& i) { return !i.place && !people::known_place(i.h); }) ? "not tried yet" : "proportions only";
}
std::string signed_text(float v)
{
    char b[16];
    snprintf(b, sizeof b, "%+.0f", v * 100.f);
    return std::fabs(v) < 0.005f ? "0" : b;
}
// Her proportions as they are set: whoever's are on, with the user's sliders over them.
std::map<uint32_t, float> shape_now()
{
    std::map<uint32_t, float> shape;
    if (const people::Person* p = person(g_shape_of)) {
        for (const auto& [id, v] : people::shape(*p))
            shape[id] = v;
        if (p->builtin && !p->plain)
            for (const auto& [id, v] : g_cfg.sliders)
                if (!rule::in(OUTFIT_OWNED, id))
                    shape[id] = v;
    }
    for (const auto& [id, v] : g_sliders)
        if (!own_weight(id) && (!rule::in(OUTFIT_OWNED, id) || id == GLASSES_POSE))
            shape[id] = v;
    return shape;
}
// Where a slider stands. Fat and muscle the user has not touched: where the game has them now.
bool games_own(const people::Slider& s) { return s.game() && (g_own_weight || !g_sliders.count(s.up)); }
float slider_at(const people::Slider& s) { return people::slider_of(games_own(s) ? g_menu.live : shape_now(), s); }
bool slid(const people::Slider& s) { return g_sliders.count(s.up) || g_sliders.count(s.down); }
int sliders_moved()
{
    int n = 0;
    for (const auto& x : people::SLIDERS)
        n += slid(x);
    return n;
}
bool bounce_plain()
{
    for (int i = 0; i < jiggle::N; ++i)
        if (jiggle::g_amount[i].load() != jiggle::DEF[i])
            return false;
    return true;
}
bool all_plain()
{
    return g_look == rule::who->file && g_shape_of == rule::who->file && g_marks_of.empty() && g_tints_of.empty() && (!g_side || std::all_of(std::begin(g_hair.mode), std::end(g_hair.mode), [](int m) { return !m; })) && g_sliders.empty() && g_kept.empty() && !skin::any() && iris::want < 0 && (g_side || !jiggle::any());
}
std::string name_of(const std::string& file)
{
    const people::Person* p = person(file);
    return p ? p->name : "";
}
std::string on_lucia()
{
    std::string t = name_of(g_look);
    const std::pair<const std::string*, const char*> more[] = {{&g_shape_of, "proportions"}, {&g_marks_of, bring_name(2)}, {&g_tints_of, bring_name(3)}};
    for (const auto& [who, what] : more)
        if (!who->empty() && *who != g_look && person(*who))
            t += " + " + name_of(*who) + "'s " + what;
    return t;
}
constexpr const char* BRING_ROWS[2][4] = {{"Head, face and body (with their skin colour)", "Proportions", "Freckles and moles", "Tan and flush"},
                                                 {"Head, face and body (with their skin colour)", "Proportions", "Body hair and freckles", "Tan and flush"}};
std::string clipped(std::string t, size_t most = 60) { return t.size() > most ? t.substr(0, most - 3) + "..." : t; }
std::string pick_text(int k, int zone)
{
    const int at = skin::choice_at(k, zone, skin::g_pick[k][zone].load());
    return at ? std::to_string(at) + " of " + std::to_string(skin::choices(k, zone).n) : "none";
}
// Every word that was typed is in the name, whatever the case and the order.
bool finds(const std::string& name, const std::string& words)
{
    const auto low = [](std::string s) {
        for (char& c : s)
            c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        return s;
    };
    const std::string n = low(name);
    std::istringstream f(low(words));
    for (std::string w; f >> w;)
        if (n.find(w) == std::string::npos)
            return false;
    return true;
}
std::string moved_text()
{
    const int n = sliders_moved();
    return n ? std::to_string(n) + " moved" : "nothing moved";
}
std::string key_name(uint32_t vk);
// One line under the rows: what the chosen one does, where its name does not say it all.
const char* row_help(const MenuRow& r)
{
    constexpr const char* BRING[5] = {"Her face, head and body, in her own skin colour.", "Her sizes: breasts, waist, hips, legs. Not fat or muscle.", "Hers in place of the ones on Lucia now.",
                                      "Her tan lines, sunburn and tint, in place of Lucia's.", "Off: Lucia keeps her own. On: as fat or fit as this woman."};
    if (g_side && r.act == A_COPY) {
        constexpr const char* HIS[5] = {"His face, head and body, in his own skin colour.", "His sizes: chest, waist, hips, legs. Not fat or muscle.", "His body hair, freckles and moles, in place of Jason's.",
                                        "His tan lines, sunburn and tint, in place of Jason's.", "Off: Jason keeps his own. On: as fat or fit as this man."};
        return r.arg >= 0 && r.arg < 5 ? HIS[r.arg] : "";
    }
    switch (r.act) {
    case A_COPY: return r.arg >= 0 && r.arg < 5 ? BRING[r.arg] : "";
    case A_PUT: return "Puts on what is switched on below. The rest of Lucia stays.";
    case A_OTHERS: return "Scars, marks and other extras of hers, one by one.";
    case A_REMOVE: return "Takes her off this list. Lucia stays as she is.";
    case A_OWN_WEIGHT: return "On: over every woman, character and fat or muscle slider.";
    case A_PEOPLE: return "Choose whose head, body and skin Lucia has.";
    case A_CHARS: return "A character is all of Lucia as you saved her.";
    case A_CHAR_NEW: return "Keeps all of Lucia as she is now, under a new name.";
    case A_CHAR_USE: return "Lucia becomes all that was saved in it.";
    case A_CHAR_OVER: return "Replaces what was saved in it.";
    case A_TRY: return "Closes the menu and lets you play as shown.";
    case A_RESET: return "Takes everything of the mod off her.";
    }
    return "";
}
bool selectable(const MenuRow& r) { return r.act != A_NONE; }
void menu_rows()
{
    auto& m = g_menu;
    m.rows.clear();
    if (m.page != Page::Person || m.file != g_live)
        g_live.clear();
    const auto add = [&](std::string text, int act, std::string value = "", bool adjust = false, int arg = 0) -> MenuRow& {
        MenuRow r;
        r.text = std::move(text), r.value = std::move(value), r.act = act, r.adjust = adjust, r.arg = arg;
        m.rows.push_back(r);
        return m.rows.back();
    };
    const auto head = [&](const char* text) { add(text, A_NONE).head = true; };
    const SkinOwn own = m.page == Page::Sliders && m.tab == SKIN_TAB ? skin_own() : SkinOwn{};
    const auto amount = [&](const char* name, int what) {  // a bar of the skin's
        const int v = skin::g_amount[what];
        const bool two = skin::two_way(what);
        auto& r = add(name, A_SKIN_SET, v ? (two && v > 0 ? "+" : "") + std::to_string(v) + " %" : two ? "as it is" : "off", true, what);
        r.bar = two ? (v + 100) / 200.f : v / 100.f, r.reset = v != own.amount[what], r.arg2 = two;
    };
    const auto nude = [&] { add(g_side ? "View him nude" : "View her nude", A_NUDE, "for the sliders", true).tick = g_nude_on; };
    people::Person* p = person(m.file);
    if ((m.page == Page::Person || m.page == Page::Others) && !p)
        m.page = Page::Main, m.back.clear(), m.cur = 0;
    if (m.page == Page::Character && !character(m.chr))
        m.page = Page::Characters, m.cur = 0;
    char nearby[80] = "nobody near";
    if (!g_near.name.empty())
        snprintf(nearby, sizeof nearby, "%.40s, %.1f m", g_near.ok ? g_near.name.c_str() : g_side ? "only somebody else" : "only a man", g_near.away);
    if (m.page == Page::Main) {
        const Character* c = character(g_character);
        const int moved = sliders_moved();
        head("Lucia now");
        add("Saved women", A_PEOPLE, g_change.on ? "loading..." : clipped(on_lucia(), 44));
        if (g_side)
            add("Body, skin and hair", A_BODY, moved ? std::to_string(moved) + (moved == 1 ? " slider moved" : " sliders moved") : skin::any() ? "skin changed" : g_hair.any() ? "hair changed" : "");
        else
            add("Body and skin", A_BODY, moved ? std::to_string(moved) + (moved == 1 ? " slider moved" : " sliders moved") : skin::any() ? "skin changed" : jiggle::any() ? "bounce on" : "");
        add("Eye colour", A_EYES, iris::want < 0 ? (g_side ? "his own" : "her own") : "").rgb = iris::want;
        add("Use Lucia's weight and muscle", A_OWN_WEIGHT, "always", true).tick = g_own_weight;
        head("Characters");
        add("Save as a new character", A_CHAR_NEW);
        if (c)
            add(m.sure == A_CHAR_OVER ? "Save over " + c->name + ": once more to confirm" : "Save over " + c->name, A_CHAR_OVER).file = c->file;
        add("Load a character", A_CHARS, g_characters.empty() ? "none saved" : std::to_string(g_characters.size()) + " saved");
        head("View");
        nude();
        if (const uintptr_t me = player_ptr(); me && !is_mine(me))
            add("Test in game", A_NONE, "requires playing as character");  // grey, and the keys pass over it
        else
            add("Test in game", A_TRY, "play as shown");
        add("Reset camera", A_CAM_RESET);
        head("");
        add("Undo", A_UNDO, g_undo.empty() ? "nothing to undo" : std::to_string(g_undo.size()) + (g_undo.size() == 1 ? " step" : " steps"));
        add(m.sure == A_RESET ? "Back to normal Lucia: once more to confirm" : "Back to normal Lucia", A_RESET, all_plain() ? "on" : "");
    } else if (m.page == Page::People) {
        add("Save the woman nearest to you", A_ADD, nearby);
        add("Search all the women of the game", A_FIND, std::to_string(people::folk().size()));
        head("The bucket");
        for (const auto& x : g_people) {
            auto& r = add(x.name, A_OPEN, state_of(x));
            r.file = x.file, r.mark = on_her(x);
        }
    } else if (m.page == Page::Find) {  // letters go into the search all the time, the arrows and Enter choose
        add(m.find, A_FIELD).field = true;
        const auto woman = [&](int i) { add(people::folk()[i].name, A_FETCH, g_fetch.step != Fetch::Off && g_fetch.step != Fetch::Late && g_fetch.at == i ? "fetching..." : "", false, i); };
        if (m.find.empty()) {  // the four lists, one open at a time
            for (int g = 0; g < women::GROUPS; ++g) {
                add(women::NAMES[g], A_FOLD, std::to_string(women::of(g, g_side != 0).size()), false, g).fold = m.fold == g;
                if (m.fold == g)
                    for (const int i : women::of(g, g_side != 0))
                        woman(i);
            }
        } else {  // everybody whose name fits, the saved ones first
            const auto close = [&] {  // a heading with nobody under it goes
                if (m.rows.back().head)
                    m.rows.pop_back();
            };
            head("Saved women");
            for (const auto& x : g_people)
                if (finds(x.name, m.find)) {
                    auto& r = add(x.name, A_OPEN, state_of(x));
                    r.file = x.file, r.mark = on_her(x);
                }
            close();
            for (int g = 0; g < women::GROUPS; ++g) {
                head(women::NAMES[g]);
                for (const int i : women::of(g, g_side != 0))
                    if (finds(people::folk()[i].name, m.find))
                        woman(i);
                close();
            }
            if (m.rows.size() == 1)
                add("Nobody has that in her name", A_NONE);
        }
    } else if (m.page == Page::Person) {
        const auto f = p->builtin ? people::Fit{} : people::fit(*p, g_kinds);
        add("Put on Lucia", A_PUT, bring_text(*p) == "nothing switched on" ? "nothing switched on" : on_her_now(*p) ? "on her now" : "").file = p->file;
        if (!f.no.empty())
            add(f.no, A_NONE);
        head("What comes across from her");
        for (int i = 0; i < 4; ++i)
            add(BRING_ROWS[g_side][i], A_COPY, i > 1 && !p->plain && !has_own(*p, i) ? "she has none" : "", true, i).tick = p->bring[i];
        if (brings_build(*p))
            add("Her build, over Lucia's own fat and muscle", A_COPY, g_own_weight ? "Lucia's is on" : !p->bring[0] ? "only with her body" : "", true, 4).tick = p->build && !g_own_weight;
        if (!p->builtin) {
            const auto others = people::other_layers(*p, g_kinds);
            int on = 0;
            for (const auto& o : others)
                on += p->extra.count(o.h) != 0 || is_kept(o.h);
            add("Other layers", A_OTHERS, others.empty() ? "none" : std::to_string(on) + " of " + std::to_string(others.size()) + " on").file = p->file;
        }
        if (!p->builtin) {
            head("This saved woman");
            add("Rename", A_RENAME);
            add(m.sure == A_REMOVE ? "Remove: once more to confirm" : "Remove from the bucket", A_REMOVE);
        }
    } else if (m.page == Page::Others) {
        if (static double learn_at = 0; g_now >= learn_at)  // named by the game's groups while she is in memory
            if (learn_at = g_now + 2; learn_groups(*p))
                keep_learned(*p);
        const auto others = people::other_layers(*p, g_kinds);
        if (static double ask_at = 0; g_base && g_now >= ask_at) {  // what is not known yet is read off her model: it is loaded for that
            ask_at = g_now + 3;
            for (const auto& o : others)
                if (const uint32_t g = people::group(*p, o.h); (!g || (g == people::GROUP_SKIN && !people::drawn(*p, o.h))) && !owners::g_wants.count(o.h)) {
                    owners::need(o.h, false);
                    break;
                }
        }
        head("ON: with her body.  ALL: on every body, Lucia's too");
        std::map<std::string, int> all, n;
        const size_t first = m.rows.size();
        for (const auto& o : others) {
            char at[24];
            snprintf(at, sizeof at, "%08x", o.h);
            auto& r = add(layer_names::name(*p, o), A_OTHER, at, true);
            r.tick = is_kept(o.h) ? 2 : p->extra.count(o.h) != 0, r.file = p->file, r.arg = static_cast<int>(o.h & 0x7fffffff), r.arg2 = static_cast<int>(o.h >> 31);
            ++all[r.text];
        }
        for (size_t i = first; i < m.rows.size(); ++i)
            if (const std::string t = m.rows[i].text; all[t] > 1)
                m.rows[i].text += " " + std::to_string(++n[t]);
        if (others.empty())
            add("She has none", A_NONE);
    } else if (m.page == Page::Sliders) {
        add("", A_TAB, "", true, m.tab);
        if (m.tab < BODY_TABS || m.tab == HAT_TAB) {
            if (m.tab == HAT_TAB)
                head("Hat and hood fit");
            for (int i = 0; i < static_cast<int>(std::size(people::SLIDERS)); ++i)
                if (const auto& s = people::SLIDERS[i]; s.tab == m.tab && !(g_side && people::hers_only(s))) {
                    const float v = slider_at(s);
                    auto& r = add(s.name, A_SLIDE, games_own(s) ? "game's" : signed_text(v), true, i);
                    r.bar = std::clamp((v + 1) / 2, 0.f, 1.f), r.reset = slid(s), r.arg2 = 1;
                }
            if (m.tab == HAT_TAB) {
                head("Glasses");
                const auto it = g_sliders.find(GLASSES_POSE);
                auto& r = add("Glasses position", A_GLASSES, it == g_sliders.end() ? "game's" : it->second >= 0.5f ? "raised" : "down", true);
                r.step = true, r.reset = it != g_sliders.end();
            }
            head("");
            add("Reset this tab", A_TAB_CLEAR);
            add(m.sure == A_SLIDE_CLEAR ? "Reset every slider: once more to confirm" : "Reset every slider", A_SLIDE_CLEAR, moved_text());
        } else if (g_side && m.tab == BOUNCE_TAB) {
            head("Body hair");
            for (const int z : {people::CHEST_HAIR, people::LEG_HAIR, people::ARMPIT_HAIR}) {
                const people::Person* from = hair_source(z);
                auto& r = add(people::HAIR_NAMES[z], A_HAIR, g_hair.mode[z] == Hair::NONE ? "none" : g_hair.mode[z] == Hair::AS_IS && from ? (hair_of(*from, z).empty() ? "none, like " : "") + clipped(from->name, 22) : "Jason's own", true, z);
                r.step = true, r.reset = g_hair.mode[z] != Hair::AS_IS;
            }
            head("");
            add("Bring another man's: his page, in \"Saved men\"", A_PEOPLE);
        } else if (m.tab == SKIN_TAB) {
            head("Whole body");
            amount("Lighter / darker", skin::TONE);
            amount("Paler / redder", skin::WARM);
            amount("Pigment mix", skin::HUE);
            constexpr const char* HEADS[skin::PICKS] = {"Tan lines", "Sunburn and flush", "Freckles and moles", "Areolas", "Marks"};
            for (int k = 0; k < skin::PICKS; ++k) {
                if (g_side && k == skin::PICK_AREOLA)
                    continue;
                head(HEADS[k]);
                amount("Strength", skin::PICK_WHAT[k]);
                m.rows.back().arg2 = 0;
                if (k == skin::PICK_TAN) {
                    const int set = skin::tan_set();
                    auto& r = add("Matching set", A_TAN_SHAPE, set < 0 ? "your own mix" : std::to_string(set + 1) + " of " + std::to_string(skin::TAN_SHAPES), true);
                    r.step = true;
                }
                for (int z = 0; z < 3; ++z) {
                    if (!skin::choices(k, z).n)
                        continue;
                    auto& r = add(k == skin::PICK_AREOLA ? std::string("Kind") : std::string("On the ") + skin::ZONE_NAMES[z] + (k == skin::PICK_MARK && skin::g_pick[k][z] ? std::string(": ") + skin::mark_name(skin::g_pick[k][z]) : ""), A_PICK, pick_text(k, z), true, k);
                    r.arg2 = z, r.step = true;
                }
            }
            head("Skin texture");
            if (!g_side) {
                const people::Person* p = person(g_look);
                const bool any = p && body_choice(*p);
                add("Body skin", A_BODY_VARIANT, any ? skin::body_name(skin::g_body_variant.load()) : "one kind only", true).step = any;
            }
            amount("Cellulite", skin::CELLULITE);
            amount("Stretch marks", skin::STRETCH);
            if (!g_side) {
            head("Veins");
            amount("Chest", skin::VEINS);
            add("Kind on the chest", A_VEIN_KIND, skin::CHEST_KINDS[skin::g_chest_kind], true, 1).step = true;
            amount("Arms", skin::ARM_VEINS);
            amount("Belly", skin::BELLY_VEINS);
            amount("Legs", skin::LEG_VEINS);
            add("Kind on the legs", A_VEIN_KIND, skin::LEG_KINDS[skin::g_leg_kind], true).step = true;
            amount("Blue", skin::BLUE_VEINS);
            }
            head("Misc");
            amount("Cold / blue tint", skin::COLD);
            head("");
            add(m.sure == A_SKIN_CLEAR ? "Reset all of the skin: once more to confirm" : "Reset all of the skin", A_SKIN_CLEAR, skin_is(own) ? "nothing changed" : "");
        } else {
            for (int i = 0; i < jiggle::N; ++i) {
                const int v = jiggle::g_amount[i];
                auto& r = add(jiggle::NAMES[i], A_BOUNCE, v || i >= jiggle::SOFT ? std::to_string(v) + " %" : "game's", true, i);
                r.bar = v / static_cast<float>(jiggle::MAX[i]), r.reset = v != jiggle::DEF[i];
            }
            head("");
            add("Reset bounce", A_BOUNCE_CLEAR, bounce_plain() ? "nothing changed" : "");
        }
        head("View");
        nude();
    } else if (m.page == Page::Characters) {
        const Character* c = character(g_character);
        add("Save her as a new character", A_CHAR_NEW);
        if (c)
            add(m.sure == A_CHAR_OVER ? "Save over " + c->name + ": once more to confirm" : "Save over " + c->name, A_CHAR_OVER).file = c->file;
        head("Saved characters");
        for (const auto& x : g_characters) {
            auto& r = add(x.name, A_CHAR_OPEN, g_character == x.file ? "last used" : "");
            r.file = x.file, r.mark = g_character == x.file;
        }
        if (g_characters.empty())
            add("None yet. A character is Lucia as she is now, whole, under a name.", A_NONE);
    } else if (m.page == Page::Character) {
        add("Put on Lucia", A_CHAR_USE).file = m.chr;
        add(m.sure == A_CHAR_OVER ? "Overwrite: once more to confirm" : "Overwrite with her as she is now", A_CHAR_OVER).file = m.chr;
        add("Rename", A_CHAR_RENAME);
        add(m.sure == A_CHAR_REMOVE ? "Delete: once more to confirm" : "Delete", A_CHAR_REMOVE);
    } else {
        const char* names[] = {"Hue", "Saturation", "Brightness"};
        for (int i = 0; i < 3; ++i) {  // each bar is painted with what it would give; moving one puts the colour on
            auto& r = add(names[i], A_MIX, i ? std::to_string(std::lround(m.hsv[i] * 100)) + " %" : std::to_string(std::lround(m.hsv[0] * 360) % 360), true, i);
            r.bar = m.hsv[i], r.track = i ? 2 : 1, r.knob = m.rgb;
            r.c0 = i == 1 ? hsv_rgb(m.hsv[0], 0, m.hsv[2]) : 0, r.c1 = i == 1 ? hsv_rgb(m.hsv[0], 1, m.hsv[2]) : hsv_rgb(m.hsv[0], m.hsv[1], 1);
        }
        char b[16];
        snprintf(b, sizeof b, "%06X", m.rgb);
        add("This colour", A_EYES_ON, b).rgb = m.rgb;
        add(g_side ? "His own eyes instead" : "Her own eyes instead", A_EYES_OFF).tick = iris::want < 0;
        head("Saved colours");
        const int saved = static_cast<int>(g_eye_colours.size());
        for (int i = 0; i < saved; ++i) {
            auto& r = add(g_eye_colours[i].name, A_EYE_USE, i == m.eye_at ? "chosen" : "", false, i);
            r.rgb = g_eye_colours[i].rgb, r.mark = iris::want == g_eye_colours[i].rgb;
        }
        add("Save this colour under a name", A_EYE_SAVE);
        if (m.eye_at >= 0 && m.eye_at < saved) {
            add("Rename " + g_eye_colours[m.eye_at].name, A_EYE_RENAME);
            add(m.sure == A_EYE_REMOVE ? "Delete: once more to confirm" : "Delete " + g_eye_colours[m.eye_at].name, A_EYE_REMOVE);
        }
        head("Ready-made");
        for (int i = 0; i < static_cast<int>(std::size(PRESETS)); ++i)
            add(PRESETS[i].name, A_PRESET, "", false, i).rgb = PRESETS[i].rgb;
    }
    if (g_side)  // (what the user or the game named stays as it is)
        for (auto& r : m.rows) {
            if (!r.field && r.act != A_FETCH && r.act != A_OPEN && r.act != A_CHAR_OPEN && r.act != A_CHAR_OVER && r.act != A_OTHER)
                r.text = worded(r.text);
            if (r.act != A_PEOPLE && r.act != A_ADD)
                r.value = worded(r.value);
        }
    const int n = static_cast<int>(m.rows.size());
    m.cur = std::clamp(m.cur, 0, std::max(0, n - 1));
    for (int i = 0; i < n && !selectable(m.rows[m.cur]); ++i)  // never on a heading
        m.cur = (m.cur + 1) % n;
    m.top = std::clamp(m.top, 0, std::max(0, n - at::SHOWN));
}
void menu_show_cur()
{
    auto& m = g_menu;
    int first = m.cur;  // a heading over the chosen row is shown with it
    while (first > 0 && !selectable(m.rows[first - 1]))
        --first;
    m.top = std::clamp(m.top, m.cur - at::SHOWN + 1, std::max(first, m.cur - at::SHOWN + 1));
}
void menu_go(Page to, const std::string& file = "")
{
    auto& m = g_menu;
    m.back.emplace_back(m.page, m.cur);
    m.page = to, m.sure = 0, m.typing = T_NONE;
    if (!file.empty())
        (to == Page::Character ? m.chr : m.file) = file;
    m.cur = to == Page::Sliders ? 1 : 0;
    m.drag = -1, m.top = 0;
}
void menu_who(int side)  // the other giant tab
{
    auto& m = g_menu;
    if (side == g_menu_side)
        return;
    g_menu_side = side, enter(side);
    m.page = Page::Main, m.back.clear(), m.file.clear(), m.chr.clear(), m.find.clear(), m.live.clear();
    m.cur = m.top = m.tab = m.sure = 0, m.typing = T_NONE, m.drag = -1, m.near_at = 0, m.eye_wait = false, m.dirty = true;
    g_say_until = 0;
}
void menu_close()
{
    g_menu.open = false, g_menu.typing = T_NONE, g_menu.sure = 0;
    g_grabbed.store(false);
}
void menu_back()
{
    auto& m = g_menu;
    if (m.back.empty())
        return menu_close();
    m.page = m.back.back().first, m.cur = m.back.back().second;
    m.back.pop_back();
    m.sure = 0, m.typing = T_NONE, m.drag = -1, m.top = std::max(0, m.cur - at::SHOWN + 1);
}
void shape_again()
{
    set_shape();
    save_active();
}
void slide_to(const people::Slider& s, float v)
{
    if (own_weight(s.up))
        return say("\"Use Lucia's weight and muscle\" is on: switch it off to move this.");
    people::slide(g_sliders, s, v);
    shape_again();
}
// A layer chosen with its strength at nothing would not show: the strength comes up with it.
void pick_shown(int k)
{
    if (!skin::g_amount[skin::PICK_WHAT[k]] && (skin::g_pick[k][0] || skin::g_pick[k][1] || skin::g_pick[k][2]))
        skin::set(skin::PICK_WHAT[k], 70);
}
// A strength pulled up with nothing chosen: the commonest of each part of her; of the marks, only one on the face.
void strength_shown(int what)
{
    for (int k = 0; k < skin::PICKS; ++k)
        if (skin::PICK_WHAT[k] == what && skin::g_amount[what] > 0 && !skin::g_pick[k][0] && !skin::g_pick[k][1] && !skin::g_pick[k][2]) {
            if (k == skin::PICK_TAN)
                skin::tan_shape(skin::g_tan);
            else
                for (int z = 0; z < (k == skin::PICK_MARK ? 1 : 3); ++z)
                    skin::pick_step(k, z, 1);
        }
}
void eye_put()  // the mixed colour goes on her
{
    g_menu.eye_wait = false;
    iris::wish(g_menu.rgb);
    save_active();
}
// A value put where the mouse holds it: 0..1 of its bar.
void menu_set(const MenuRow& r, float to)
{
    auto& m = g_menu;
    to = std::clamp(to, 0.f, 1.f);
    if (r.act == A_MIX) {  // the eyes are made anew for a colour: once, when the mouse lets go
        if (std::fabs(m.hsv[r.arg] - to) > 0.001f)
            m.hsv[r.arg] = to, m.rgb = hsv_rgb(m.hsv[0], m.hsv[1], m.hsv[2]), m.eye_wait = true;
    } else if (r.act == A_SKIN_SET) {
        if (const int v = skin::two_way(r.arg) ? static_cast<int>(std::lround(to * 40)) * 5 - 100 : static_cast<int>(std::lround(to * 20)) * 5; v != skin::g_amount[r.arg])
            skin::set(r.arg, v), strength_shown(r.arg), save_active();
    } else if (r.act == A_BOUNCE) {
        if (const int v = static_cast<int>(std::lround(to * jiggle::MAX[r.arg] / 5)) * 5; v != jiggle::g_amount[r.arg])
            jiggle::set(r.arg, v), save_active();
    } else if (r.act == A_SLIDE) {
        const auto& s = people::SLIDERS[r.arg];
        if (const float v = std::lround((to * 2 - 1) * 20) / 20.f; std::fabs(v - slider_at(s)) > 0.001f)
            slide_to(s, v);
    }
}
void hair_set(int zone, int mode)
{
    g_hair.mode[zone] = mode;
    ++g_rev, g_look_now.store(true);
    save_active();
}
// A value back to its own: the person's, the game's, or nothing.
void menu_reset(const MenuRow& r)
{
    if (r.act == A_SLIDE) {
        g_sliders.erase(people::SLIDERS[r.arg].up), g_sliders.erase(people::SLIDERS[r.arg].down);
        shape_again();
    } else if (r.act == A_HAIR)
        hair_set(r.arg, Hair::AS_IS);
    else if (r.act == A_GLASSES) {
        g_sliders.erase(GLASSES_POSE);
        shape_again();
    } else if (r.act == A_SKIN_SET)
        skin::set(r.arg, skin_own().amount[r.arg]), save_active();
    else if (r.act == A_BOUNCE)
        jiggle::set(r.arg, jiggle::DEF[r.arg]), save_active();
    else if (r.act == A_VEIN_KIND)
        r.arg ? skin::chest_kind(skin_own().chest) : skin::leg_kind(skin_own().legs), save_active();
    else if (r.act == A_PICK) {
        const SkinOwn own = skin_own();
        skin::pick(r.arg, r.arg2, own.pick[r.arg][r.arg2]), skin::share(r.arg, r.arg2, own.share[r.arg][r.arg2]), save_active();
    }
}
void menu_adjust(const MenuRow& r, int dir)
{
    auto& m = g_menu;
    if (r.act == A_MIX) {
        m.hsv[r.arg] = std::clamp(m.hsv[r.arg] + dir * (r.arg ? 0.02f : 5 / 360.f), 0.f, 1.f);  // five degrees of hue, or two in a hundred
        m.rgb = hsv_rgb(m.hsv[0], m.hsv[1], m.hsv[2]);
        eye_put();
    } else if (r.act == A_SKIN_SET) {
        skin::set(r.arg, skin::g_amount[r.arg] + dir * 5);
        strength_shown(r.arg);
        save_active();
    } else if (r.act == A_BOUNCE) {
        jiggle::set(r.arg, jiggle::g_amount[r.arg] + dir * 5);
        save_active();
    } else if (r.act == A_VEIN_KIND) {
        r.arg ? skin::chest_kind(skin::g_chest_kind + dir) : skin::leg_kind(skin::g_leg_kind + dir);
        if (const int what = r.arg ? skin::VEINS : skin::LEG_VEINS; !skin::g_amount[what])
            skin::set(what, 70);
        save_active();
    } else if (r.act == A_TAN_SHAPE) {
        const int set = skin::tan_set();
        skin::tan_shape(set < 0 ? (dir > 0 ? 0 : skin::TAN_SHAPES - 1) : set + dir);
        pick_shown(skin::PICK_TAN);
        save_active();
    } else if (r.act == A_PICK) {
        skin::pick_step(r.arg, r.arg2, dir);
        pick_shown(r.arg);
        save_active();
    } else if (r.act == A_TAB) {
        m.tab = (m.tab + dir + tabs()) % tabs(), m.top = 0;
    } else if (r.act == A_OWN_WEIGHT) {
        own_weight_set(!g_own_weight);
        say(g_own_weight ? "Lucia's own weight and muscle, whoever is on her." : "Each woman's own switch counts again.");
    } else if (r.act == A_BODY_VARIANT) {
        if (const people::Person* cur = person(g_look); !cur || !body_choice(*cur))
            return say(cur && cur->plain ? "Lucia's own body has one kind of skin. Put another woman on her first." : name_of(g_look) + "'s body has one kind of skin.");
        const int was = skin::g_body_variant.load();
        skin::body_variant((was + (dir < 0 ? 3 : 1)) % 4);
        if (skin::g_body_variant.load() != was) {
            save_active();
            look_again(g_look);
        }
    } else if (r.act == A_HAIR) {  // as it is, off, and his own over another man's
        int& mode = g_hair.mode[r.arg];
        const int order[] = {Hair::AS_IS, Hair::OWN, Hair::NONE};
        const bool from = hair_source(r.arg) != nullptr;
        int at = static_cast<int>(std::find(std::begin(order), std::end(order), mode) - std::begin(order));
        do
            at = (at + (dir < 0 ? 2 : 1)) % 3;
        while (order[at] == Hair::OWN && !from);
        hair_set(r.arg, order[at]);
    } else if (r.act == A_GLASSES) {
        int state = -1;
        if (const auto it = g_sliders.find(GLASSES_POSE); it != g_sliders.end())
            state = it->second >= 0.5f ? 1 : 0;
        const int next = ((state + 1) + (dir < 0 ? 2 : 1)) % 3 - 1;
        if (next < 0)
            g_sliders.erase(GLASSES_POSE);
        else
            g_sliders[GLASSES_POSE] = static_cast<float>(next);
        shape_again();
        say(next < 0 ? "Glasses position: the game's." : next ? "Glasses position: raised." : "Glasses position: down.", 4);
    } else if (r.act == A_NUDE) {
        g_nude_on = !g_nude_on;
        save_active();
    } else if (r.act == A_SLIDE) {
        const auto& s = people::SLIDERS[r.arg];
        slide_to(s, slider_at(s) + dir * 0.05f);
    } else if (people::Person* p = person(m.file); r.act == A_COPY && r.arg >= 0 && r.arg <= 4 && p) {
        if (r.arg == 4 && g_own_weight)
            return say("\"Use Lucia's weight and muscle\" is on, on the first page: switch it off first.");
        bool& on = r.arg == 4 ? p->build : p->bring[r.arg];
        const bool now = live(*p);
        on = !on;
        save_person(*p);
        if (now)
            switch_now(*p, r.arg);
    } else if (r.act == A_OTHER && p) {
        const uint32_t h = static_cast<uint32_t>(r.arg) | static_cast<uint32_t>(r.arg2) << 31;
        const int was = is_kept(h) ? 2 : p->extra.count(h) ? 1 : 0, now = (was + (dir < 0 ? 2 : 1)) % 3;  // off, with her, on every body
        const bool with = p->extra.count(h) != 0;
        now ? void(p->extra.insert(h)) : void(p->extra.erase(h));
        if ((now == 2) != (was == 2)) {
            std::erase_if(g_kept, [&](const auto& k) { return k.h == h; });
            if (now == 2)
                for (auto i : p->items)
                    if (i.h == h)
                        i.place = i.place ? i.place : people::known_place(h), keep_piece(i);
            kept_changed(), save_active();
        }
        if (with != (now != 0)) {
            save_person(*p);
            look_again(p->file);  // on her at once if she is the look on Lucia
        }
    }
}
// Only the name line of a character's file changes.
bool character_rename(const std::string& file, const std::string& name)
{
    Character* c = character(file);
    std::ifstream in(characters_dir() / (file + ".txt"));
    if (!c || !in)
        return false;
    std::vector<std::string> lines;
    for (std::string l; !!std::getline(in, l);)
        lines.push_back(l.rfind("name ", 0) == 0 ? "name " + name : l);
    in.close();
    if (!write_file(characters_dir() / (file + ".txt"), [&](std::ostream& f) {
            for (const auto& l : lines)
                f << l << "\n";
        }))
        return false;
    c->name = name;
    return true;
}
void menu_enter(const MenuRow& r)
{
    auto& m = g_menu;
    people::Person* p = person(m.file);
    const int sure = m.sure;
    m.sure = 0;
    const auto twice = [&](int act) {  // the second time it is meant
        if (sure == act)
            return true;
        m.sure = act;
        return false;
    };
    switch (r.act) {
    case A_ADD: grab_start(); break;
    case A_PEOPLE: menu_go(Page::People); break;
    case A_FIND: m.find.clear(), m.fold = -1, menu_go(Page::Find); break;
    case A_FIELD:  // on to the first one found
        for (size_t i = 1; i < m.rows.size(); ++i)
            if (selectable(m.rows[i])) {
                m.cur = static_cast<int>(i);
                break;
            }
        break;
    case A_FOLD:  // the lists over it are closed then: that is where it stands
        m.fold = m.fold == r.arg ? -1 : r.arg;
        m.cur = 1 + r.arg, m.top = 0;
        break;
    case A_FETCH: fetch_start(r.arg); break;
    case A_OPEN: menu_go(Page::Person, r.file); break;
    case A_BODY: m.tab = std::min(m.tab, tabs() - 1), menu_go(Page::Sliders); break;
    case A_EYES:
        if (iris::want >= 0)
            m.rgb = iris::want;
        rgb_hsv(m.rgb, m.hsv);
        menu_go(Page::Eyes);
        break;
    case A_SKIN: menu_go(Page::Sliders), m.tab = SKIN_TAB, m.dirty = true; break;
    case A_CHARS: menu_go(Page::Characters); break;
    case A_PUT: put_on(r.file); break;
    case A_TRY:
        if (const uintptr_t me = player_ptr(); me && !is_mine(me))
            break;  // (the character was switched just now: the row is grey from the next look on)
        g_try_out = true;
        menu_close();
        say("Test in game: she stays as the menu showed her. " + key_name(g_menu_key.load()) + " ends it.", 6);
        break;
    case A_CAM_RESET: view::reset(), g_framings.clear(); break;
    case A_CHAR_NEW:
        if (const std::string f = character_save(character_new_name()); !f.empty()) {
            save_active();
            say("Saved as " + character(f)->name + ". Rename it on its page.");
        }
        break;
    case A_CHAR_OPEN: menu_go(Page::Character, r.file); break;
    case A_CHAR_USE: character_use(r.file); break;
    case A_CHAR_OVER:
        if (const Character* c = character(r.file); c && twice(A_CHAR_OVER)) {
            const std::string name = c->name;
            if (!character_save(name, r.file).empty())
                save_active(), say(name + " is her as she is now.");
        }
        break;
    case A_CHAR_RENAME:
        if (const Character* c = character(m.chr))
            m.typing = T_CHAR, m.text = c->name;
        break;
    case A_CHAR_REMOVE:
        if (const Character* c = character(m.chr); c && twice(A_CHAR_REMOVE)) {
            const std::string name = c->name;
            character_remove(m.chr);
            menu_back();
            say(name + " was deleted.");
        }
        break;
    case A_RESET:
        if (!twice(A_RESET))
            break;
        settings_clear();
        iris::wish(-1);
        g_character.clear(), g_nude_on = false;
        change_to(rule::who->file);
        break;
    case A_SKIN_CLEAR:
        if (!twice(A_SKIN_CLEAR))
            break;
        {
            const int was_body = skin::g_body_variant.load();
            skin_back(skin_own());
            save_active();
            if (skin::g_body_variant.load() != was_body)
                if (const people::Person* cur = person(g_look); cur && body_choice(*cur))
                    look_again(cur->file);
        }
        break;
    case A_TAB:
    case A_TAN_SHAPE:
    case A_VEIN_KIND:
    case A_PICK:
    case A_GLASSES:
    case A_NUDE:
    case A_COPY: menu_adjust(r, 1); break;
    case A_BODY_VARIANT:
    case A_HAIR:
    case A_OWN_WEIGHT: menu_adjust(r, 1); break;
    case A_OTHER: menu_adjust(r, 1); break;
    case A_OTHERS: menu_go(Page::Others, r.file); break;
    case A_UNDO: undo(); break;
    case A_RENAME: m.typing = T_PERSON, m.text = p ? p->name : ""; break;
    case A_REMOVE:
        if (twice(A_REMOVE)) {
            remove_person(m.file);
            if (!person(m.file))
                menu_back();
        }
        break;
    case A_TAB_CLEAR:
        for (const auto& s : people::SLIDERS)
            if (s.tab == m.tab)
                g_sliders.erase(s.up), g_sliders.erase(s.down);
        if (m.tab == HAT_TAB)
            g_sliders.erase(GLASSES_POSE);
        shape_again();
        break;
    case A_SLIDE_CLEAR:
        if (twice(A_SLIDE_CLEAR)) {
            g_sliders.clear();
            shape_again();
        }
        break;
    case A_BOUNCE_CLEAR:
        for (int i = 0; i < jiggle::N; ++i)
            jiggle::set(i, jiggle::DEF[i]);
        save_active();
        break;
    case A_PRESET: m.rgb = PRESETS[r.arg].rgb, rgb_hsv(m.rgb, m.hsv); [[fallthrough]];
    case A_EYES_ON:
        eye_put();
        say("Eye colour chosen.", 3);
        break;
    case A_EYE_USE:
        if (r.arg >= 0 && r.arg < static_cast<int>(g_eye_colours.size())) {
            m.eye_at = r.arg, m.rgb = g_eye_colours[r.arg].rgb, rgb_hsv(m.rgb, m.hsv);
            eye_put();
            say(g_eye_colours[r.arg].name + " is on.", 3);
        }
        break;
    case A_EYE_SAVE:
        if (g_eye_colours.size() >= 40)
            say("No room for more saved colours: delete one first.");
        else
            m.typing = T_EYE_NEW, m.text.clear();
        break;
    case A_EYE_RENAME:
        if (m.eye_at >= 0 && m.eye_at < static_cast<int>(g_eye_colours.size()))
            m.typing = T_EYE, m.text = g_eye_colours[m.eye_at].name;
        break;
    case A_EYE_REMOVE:
        if (m.eye_at >= 0 && m.eye_at < static_cast<int>(g_eye_colours.size()) && twice(A_EYE_REMOVE)) {
            g_eye_colours.erase(g_eye_colours.begin() + m.eye_at);
            m.eye_at = -1;
            eyes_write();
            say("Deleted.", 3);
        }
        break;
    case A_EYES_OFF:  // a switch: her own eyes, or the mixed colour again
        if (iris::want < 0) {
            eye_put();
            say("Eye colour chosen.", 3);
            break;
        }
        iris::wish(-1);
        save_active();
        say(g_side ? "His own eyes." : "Her own eyes.", 3);
        break;
    default: break;
    }
}
void typed(const std::string& name)  // Enter, after a name was typed
{
    auto& m = g_menu;
    const int what = m.typing;
    m.typing = T_NONE;
    if (name.empty())
        return;
    if (people::Person* p = person(m.file); what == T_PERSON && p) {
        p->name = name;
        if (save_person(*p))
            say("Renamed.", 3);
    } else if (what == T_CHAR) {
        if (character_rename(m.chr, name))
            say("Renamed.", 3);
    } else if (what == T_EYE_NEW || what == T_EYE) {
        const int n = static_cast<int>(g_eye_colours.size()), same = static_cast<int>(std::find_if(g_eye_colours.begin(), g_eye_colours.end(), [&](const EyeColour& e) { return e.name == name; }) - g_eye_colours.begin());
        if (same < n && (what == T_EYE_NEW || same != m.eye_at))
            return say("Another saved colour has that name.");
        if (what == T_EYE_NEW)
            g_eye_colours.push_back({name, m.rgb}), m.eye_at = n;
        else if (m.eye_at >= 0 && m.eye_at < n)
            g_eye_colours[m.eye_at].name = name;
        eyes_write();
        say(what == T_EYE_NEW ? "Saved as " + name + "." : "Renamed.", 3);
    }
}
void menu_key(int k)
{
    auto& m = g_menu;
    if (m.typing) {
        if (k >= 0x10000) {
            if (m.text.size() < 40)
                m.text += static_cast<char>(k - 0x10000);
        } else if (k == VK_BACK && !m.text.empty())
            m.text.pop_back();
        else if (k == VK_ESCAPE)
            m.typing = T_NONE;
        else if (k == VK_RETURN)
            typed(people::clean_name(m.text));
        return;
    }
    if (m.page == Page::Find) {
        const size_t was = m.find.size();
        if (k > 0x10000 + 32 || (k == 0x10000 + 32 && was)) {
            if (was < 40)
                m.find += static_cast<char>(k - 0x10000);
        } else if (k == VK_BACK && was)
            m.find.pop_back();
        if (k == VK_BACK && !was)
            return menu_back();
        if (m.find.size() != was)
            m.cur = m.top = 0;
        if (k == VK_BACK || k == VK_SPACE || (k >= '0' && k <= 'Z'))
            return;  // a letter, not one of the menu's keys
    }
    if (k >= 0x10000)
        return;
    {  // (the menu's own keys come without their modifiers: they are asked for here)
        const bool shift = GetKeyState(VK_SHIFT) < 0, ctrl = GetKeyState(VK_CONTROL) < 0, alt = GetKeyState(VK_MENU) < 0;
        if (key_hit(g_menu_key.load(), static_cast<uint32_t>(k), shift, ctrl, alt))
            return menu_close();
        if (key_hit(g_add_key.load(), static_cast<uint32_t>(k), shift, ctrl, alt))
            return grab_start();
    }
    if (k == VK_TAB && m.page != Page::Sliders)
        return menu_who(1 - g_menu_side);
    const int n = static_cast<int>(m.rows.size());
    if (!n)
        return;
    const MenuRow r = m.rows[m.cur];
    if (k != VK_RETURN)
        m.sure = 0;
    const auto move = [&](int by) {  // over the headings
        for (int i = 0; i < n; ++i)
            if (m.cur = (m.cur + by + n) % n; selectable(m.rows[m.cur]))
                break;
    };
    const auto land = [&](int at, int by) {
        m.cur = std::clamp(at, 0, n - 1);
        for (int i = 0; i < n && !selectable(m.rows[m.cur]); ++i)
            m.cur = std::clamp(m.cur + by, 0, n - 1);
        if (!selectable(m.rows[m.cur]))
            move(-by);
    };
    switch (k) {
    case VK_UP: move(-1); break;
    case VK_DOWN: move(1); break;
    case VK_PRIOR: land(m.cur - 10, -1); break;
    case VK_NEXT: land(m.cur + 10, 1); break;
    case VK_HOME: land(0, 1); break;
    case VK_END: land(n - 1, -1); break;
    case VK_LEFT:
    case VK_RIGHT:
        if (r.adjust)
            menu_adjust(r, k == VK_LEFT ? -1 : 1);
        break;
    case VK_RETURN: menu_enter(r); break;
    case VK_TAB:
        if (m.page == Page::Sliders)
            menu_adjust({.act = A_TAB}, 1), m.cur = 1;
        break;
    case VK_DELETE: menu_reset(r); break;
    case VK_ESCAPE:
    case VK_BACK: menu_back(); break;
    default: break;
    }
}
// The controls and the picture while the menu is open.
// Which shot that is: the eyes, a tab of the body, or all of her. The camera makes one eased move when it changes.
int shot_key() { return g_menu.page == Page::Eyes ? 1 : g_menu.page == Page::Sliders ? 2 + std::clamp(g_menu.tab, 0, TABS - 1) : 0; }
void framing_swap(int key)
{
    if (key == g_framing_of)
        return;
    if (g_framing_of >= 0)
        g_framings[g_framing_of] = {view::g_near, view::g_aside, view::g_higher};
    const auto f = g_framings.find(key);
    const Framing to = f == g_framings.end() ? Framing{} : f->second;
    view::g_near = to.closer, view::g_aside = to.aside, view::g_higher = to.higher, g_framing_of = key;
}
view::Shot shot_now()
{
    const auto& m = g_menu;
    if (m.page == Page::Eyes)
        return {0.57f, 0.5f};
    if (m.page == Page::Sliders) {
        constexpr view::Shot SHOTS[TABS] = {{0.32f, 1.05f}, {0.12f, 1.05f}, {-0.05f, 1.05f}, {-0.45f, 1.35f}, {0.25f, 1.25f}, {0.3f, 1.2f, true}, {0.05f, 1.5f}, {0.05f, 1.5f}, {0.05f, 1.5f}};
        return SHOTS[std::clamp(m.tab, 0, TABS - 1)];
    }
    return {-0.13f, 2.1f};
}
void menu_mouse(const Input& in)
{
    auto& m = g_menu;
    if (in.what == In::Up) {
        m.drag = -1, m.turning = m.panning = false;
        if (m.eye_wait)
            eye_put();
        return;
    }
    if (m.typing)
        return;
    const int n = static_cast<int>(m.rows.size());
    if (in.what == In::Wheel && m.beside) {  // next to the menu: her, closer and further away
        view::g_near = std::clamp(view::g_near * std::pow(0.88f, static_cast<float>(in.key)), 0.35f, 1.6f);
        return;
    }
    if (in.what == In::Wheel) {
        m.top = std::clamp(m.top - 3 * in.key, 0, std::max(0, n - at::SHOWN));
        m.cur = std::clamp(m.cur, m.top, std::max(m.top, std::min(n, m.top + at::SHOWN) - 1));
        return;
    }
    const float s = at::scale(g_view_h), x = in.x * g_view_w / s, y = in.y * g_view_h / s;
    const float along = (x - at::BAR) / (at::BAR_END - at::BAR);
    if (m.drag >= 0) {
        if (m.drag < n && in.what == In::Move)
            menu_set(m.rows[m.drag], along);
        return;
    }
    if (!m.turning && !m.panning)
        m.beside = x > at::X + at::W + 12;
    if (in.what == In::MDown && m.beside)
        m.panning = true, m.turning = false, m.mx = in.x, m.my = in.y;
    else if (in.what == In::Down && m.beside)
        m.turning = true, m.panning = false, m.mx = in.x;
    if (m.panning) {  // the picture goes with the mouse: so many metres at her place
        const float high = shot_now().span * std::clamp(view::g_near, 0.35f, 1.6f);
        view::pan((in.x - m.mx) * high * g_view_w / std::max(1.f, g_view_h.load()), (in.y - m.my) * high);
        m.mx = in.x, m.my = in.y;
        return;
    }
    if (m.turning) {
        view::g_turn -= (in.x - m.mx) * 6.f, m.mx = in.x;
        return;
    }
    if (in.what == In::MDown)
        return;
    m.hot = x >= at::BACK && x < at::BACK + at::BACK_W && y >= at::BACK_Y && y < at::BACK_Y + at::BACK_H;
    if (m.hot && in.what == In::Down)
        return menu_back();
    if (in.what == In::Down && y >= at::WHO_Y && y < at::Y - 4 && x >= at::X && x < at::X + at::W)
        return menu_who(x >= at::X + at::WHO_STEP - 4);
    const int row = y < at::ROWS ? -1 : static_cast<int>((y - at::ROWS) / at::LINE);
    if (x < at::X + 8 || x >= at::X + at::W - 8 || row < 0 || row >= at::SHOWN || m.top + row >= n || !selectable(m.rows[m.top + row]))
        return;
    if (m.cur != m.top + row)
        m.cur = m.top + row, m.sure = 0;
    if (in.what != In::Down)
        return;
    const MenuRow r = m.rows[m.cur];
    if (r.act == A_TAB)
        m.tab = std::clamp(static_cast<int>((x - at::X - 8) / ((at::W - 16) / tabs())), 0, tabs() - 1);
    else if (r.step)
        menu_adjust(r, x < at::STEP_L + at::STEP_W + 8 ? -1 : 1);
    else if (r.bar < 0)
        menu_enter(r);
    else if (r.reset && x >= at::RESET - 4 && x <= at::RESET + at::RESET_W + 4)
        menu_reset(r);
    else if (x >= at::BAR - 12 && x <= at::BAR_END + 12)
        m.drag = m.cur, menu_set(r, along);
}
// The keys soulswapper.ini can name beside F1 to F24, the letters and the digits. (Not the ones the menu itself uses.)
constexpr struct { const char* name; uint32_t vk; } KEY_NAMES[] = {
    {"INSERT", VK_INSERT}, {"HOME", VK_HOME}, {"END", VK_END}, {"PAGEUP", VK_PRIOR}, {"PAGEDOWN", VK_NEXT}, {"PAUSE", VK_PAUSE}, {"SCROLLLOCK", VK_SCROLL},
    {"`", VK_OEM_3}, {"-", VK_OEM_MINUS}, {"=", VK_OEM_PLUS}, {"[", VK_OEM_4}, {"]", VK_OEM_6}, {"\\", VK_OEM_5}, {"'", VK_OEM_7}, {",", VK_OEM_COMMA}, {".", VK_OEM_PERIOD}, {"/", VK_OEM_2}};
std::string key_name(uint32_t key)
{
    const uint32_t vk = key & 0xffff;
    std::string s = std::string(key & KEY_CTRL ? "Ctrl+" : "") + (key & KEY_ALT ? "Alt+" : "") + (key & KEY_SHIFT ? "Shift+" : "");
    if (vk >= VK_F1 && vk <= VK_F24)
        return s + "F" + std::to_string(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
        return s + "Num" + std::to_string(vk - VK_NUMPAD0);
    for (const auto& k : KEY_NAMES)
        if (k.vk == vk) {
            std::string n = k.name;
            for (size_t i = 1; i < n.size(); ++i)
                n[i] = static_cast<char>(tolower(static_cast<unsigned char>(n[i])));
            return s + (n == "Pageup" ? "PageUp" : n == "Pagedown" ? "PageDown" : n == "Scrolllock" ? "ScrollLock" : n);
        }
    return vk ? s + std::string(1, static_cast<char>(vk)) : "";
}
uint32_t key_of(std::string s)  // "F5", "K", "PageUp", "Num3", "Ctrl+Shift+F12"; 0: not understood
{
    for (char& c : s)
        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
    uint32_t mods = 0;
    for (;;) {  // the modifiers in front, in any order
        if (s.rfind("CTRL+", 0) == 0)
            mods |= KEY_CTRL, s.erase(0, 5);
        else if (s.rfind("ALT+", 0) == 0)
            mods |= KEY_ALT, s.erase(0, 4);
        else if (s.rfind("SHIFT+", 0) == 0)
            mods |= KEY_SHIFT, s.erase(0, 6);
        else
            break;
    }
    int n = 0;
    char rest = 0;
    if (s.size() > 1 && s[0] == 'F' && sscanf(s.c_str() + 1, "%d%c", &n, &rest) == 1 && n >= 1 && n <= 24)
        return mods | (VK_F1 + n - 1);
    if (s.size() == 4 && s.rfind("NUM", 0) == 0 && isdigit(static_cast<unsigned char>(s[3])))
        return mods | (VK_NUMPAD0 + s[3] - '0');
    for (const auto& k : KEY_NAMES)
        if (s == k.name)
            return mods | k.vk;
    return s.size() == 1 && isalnum(static_cast<unsigned char>(s[0])) ? mods | static_cast<uint32_t>(s[0]) : 0;
}
void menu_view()
{
    const bool open = g_menu.open;
    if (g_loading)
        return view::close();
    view::controls(open);
    if (!open)
        g_framings.clear(), g_framing_of = -1;
    else
        framing_swap(shot_key());
    const uintptr_t me = open && g_cfg.camera ? shown() : 0;
    vise::NativeHandle h{};
    bool want = me && exists(h = entity_guid(me)) && !ask(nat::IS_CUTSCENE_PLAYING);
    if (want) {
        vise::NativeCall v{};
        v.push_handle(h), v.push_bool(false);
        want = call(vise::natives::PED::GET_VEHICLE_PED_IS_USING, v) && !v.return_handle().valid();
    }
    if (want || view::g_cam.id)
        view::camera(want, h, shot_now(), (at::X + at::W) * at::scale(g_view_h) / g_view_h, shot_key());
}
void menu_tick()
{
    auto& m = g_menu;
    if (g_want_open.exchange(false)) {
        if (m.open)
            menu_close();
        else if (g_loading)
            say("Not while the game is loading.", 3);
        else {
            if (g_try_out)
                say("The test in game is over.", 3);
            g_try_out = false;
            if (const int played = side_of(player_ptr()); played >= 0)
                menu_who(played);  // on the tab of whoever is played
            m.open = true, m.page = Page::Main, m.back.clear(), m.cur = 0, m.near_at = 0, m.drag = -1, m.hot = m.beside = m.turning = m.panning = false, m.top = 0;
            {
                std::lock_guard<std::mutex> lk(g_key_mx);
                g_keys.clear();
            }
            g_grabbed.store(true);
        }
        m.dirty = true;
    }
    if (g_want_add.exchange(false) && !g_loading)
        (m.open ? grab_start() : grab_any()), m.dirty = true;
    if (m.open && g_loading)
        menu_close(), m.dirty = true;
    std::vector<Input> keys;
    {
        std::lock_guard<std::mutex> lk(g_key_mx);
        keys.swap(g_keys);
    }
    if (m.open) {
        if (m.page == Page::Sliders && g_now >= m.live_at) {
            m.live_at = g_now + 0.3;
            if (const uintptr_t me = shown()) {
                const auto now = controls_now(me);
                m.live = {now.begin(), now.end()};
            }
        }
        if ((m.page == Page::Main || m.page == Page::People) && g_now >= m.near_at)
            m.near_at = g_now + 0.5, look_near(), m.dirty = true;
        menu_rows();
        for (const Input& k : keys) {
            if (k.what == In::Key)
                menu_key(k.key), menu_rows(), menu_show_cur();
            else
                menu_mouse(k), menu_rows();
            m.dirty = true;
            if (!m.open)
                break;
        }
    }
    // Nude: while the menu is open, and after "Test in game" until the menu is opened again.
    // Only for the one whose tab is open: the other has his or her clothes back.
    if (const bool b = (m.open || g_try_out) && g_nude_on; g_nude_now.exchange(b) != b || (b && g_nude_side != g_side))
        g_nude_side = g_side, g_look_now.store(true);
    owners::soon = m.open ? g_side : -1;
    if (const std::string f = std::exchange(g_fetch.done, ""); m.open && m.page == Page::Find && person(f))  // she was fetched: her page
        menu_go(Page::Person, f), menu_rows(), m.dirty = true;
    copy::tick(m.open);
    menu_view();
    if (!m.dirty && g_now < m.drawn_at)
        return;
    m.dirty = false, m.drawn_at = g_now + 0.2;
    Picture p;
    p.open = m.open, p.side = g_side;
    p.say = g_now < g_say_until ? g_say : "";
    if (m.open) {
        p.rows = m.rows, p.cur = m.cur, p.top = m.top, p.hot = m.hot, p.main = m.back.empty();
        const people::Person* who = person(m.file);
        const Character* chr = character(m.chr);
        const Character* last = character(g_character);
        switch (m.page) {
        case Page::Main: p.title = "Soul Swapper", p.sub = clipped(last ? "Last character: " + last->name : "On Lucia: " + on_lucia()); break;
        case Page::People: p.title = "Saved women", p.sub = clipped("On Lucia: " + on_lucia()); break;
        case Page::Find: p.title = "Search", p.sub = "Enter or click: fetches her and saves her"; break;
        case Page::Person: p.title = who ? clipped(who->name, 30) : "", p.sub = who && live(*who) ? "On Lucia: a switch works at once" : "Switch on what to bring, then \"Put on Lucia\""; break;
        case Page::Sliders: p.title = m.tab == SKIN_TAB ? "Body: skin" : m.tab == HAT_TAB ? "Gear" : "Body", p.sub = clipped(m.tab == SKIN_TAB ? "Freckles: " + (g_marks_of.empty() ? "nobody's" : name_of(g_marks_of)) + "   Tan: " + (g_tints_of.empty() ? "nobody's" : name_of(g_tints_of)) : m.tab == HAT_TAB ? "Hat and glasses fit" : "Proportions: " + name_of(g_shape_of)); break;
        case Page::Eyes: p.title = "Eye colour", p.sub = iris::want < 0 ? "The person's own" : "Your colour is on"; break;
        case Page::Skin: break;
        case Page::Characters: p.title = "Characters", p.sub = "Lucia as she is, whole, under a name"; break;
        case Page::Character: p.title = chr ? chr->name : "", p.sub = "A saved character"; break;
        case Page::Others: p.title = who ? clipped(who->name, 30) : "", p.sub = g_look == m.file ? "Switch one on: it goes on her now" : "Switched on: they come with \"Put on Lucia\""; break;
        }
        const bool bars = m.page == Page::Sliders;
        p.foot = m.typing ? "Type the name.  Enter: keep   Esc: leave it" : "Beside the menu:  drag: turn her   wheel: closer   middle button: move the picture";
        p.foot2 = m.typing ? "" : std::string(bars ? "\"reset\" or Del: back to its own value.   " : "") + "Esc: back   " + key_name(g_menu_key.load()) + ": close" + (bars ? "" : std::string("   Tab: ") + WHOS[1 - g_side]->name);
        const char* help = (m.page == Page::Main || m.page == Page::Person || m.page == Page::Character || m.page == Page::Characters) && m.cur >= 0 && m.cur < static_cast<int>(m.rows.size()) ? row_help(m.rows[m.cur]) : "";
        if (m.typing)
            p.edit = "New name: " + m.text + "_";
        else if (p.say.empty() && *help)
            p.say = help;
        else if (p.say.empty() && m.page == Page::Eyes)
            p.say = iris::note;
        else if (p.say.empty() && m.page == Page::Sliders && m.tab == HAT_TAB)
            p.say = "Hat and glasses: fit is on the hat or hood she wears; glasses can be overridden. Del: back to the person's.";
        else if (p.say.empty() && m.page == Page::Sliders && m.tab == SKIN_TAB)
            p.say = skin::note();
        else if (p.say.empty() && m.page == Page::Sliders && m.tab == BOUNCE_TAB && g_side)
            p.say = "The game's own till you change it here.";
        else if (p.say.empty() && m.page == Page::Sliders && m.tab == BOUNCE_TAB)
            p.say = !jiggle::g_note.empty() ? jiggle::g_note : jiggle::any() ? "Softness: a slower swing. Settling: how long it swings on." : "At 0 she moves as the game moves her.";
        else if (p.say.empty() && m.page == Page::People)
            p.say = "Each woman has her own switches for what comes across.";
        else if (p.say.empty() && m.page == Page::Others)
            p.say = "Enter or click: OFF, ON, ALL. Fat and muscle ones change the game's own.";
        else if (p.say.empty() && m.page == Page::Sliders)
            p.say = "Fat and muscle follow the game till you move them.";
        if (g_side) {
            if (m.page != Page::Person && m.page != Page::Others && m.page != Page::Character)
                p.title = worded(p.title);
            p.sub = worded(p.sub), p.say = worded(p.say), p.foot = worded(p.foot);
        }
    }
    const bool any = p.open || !p.say.empty();
    {
        std::lock_guard<std::mutex> lk(g_pic_mx);
        g_pic = std::move(p);
    }
    g_pic_any.store(any);
}
