// SPDX-License-Identifier: GPL-3.0-only
// The Linux launcher's window, drawn with Dear ImGui on a 1000 by 570 canvas that is scaled to the window: the same
// picture as the Windows launcher's GDI+ one (LauncherView.cpp), from lines and shapes. Nothing of the game is in it.
#include "LinuxView.h"
#include "channel.h"
#include "linux_assets.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

namespace linux_view {
namespace {
constexpr float canvas_w = 1000, canvas_h = 570, left = 322;
constexpr float pi = 3.14159265f;

ImU32 rgb(int r, int g, int b, int a = 255) { return IM_COL32(r, g, b, a); }
const ImU32 background = rgb(9, 17, 36), panel = rgb(13, 25, 48), input = rgb(20, 36, 62);
const ImU32 white = rgb(234, 242, 250), secondary = rgb(163, 183, 204), cyan = rgb(96, 214, 244);
const ImU32 gold = rgb(255, 196, 84), ink = rgb(23, 27, 33), footer = rgb(15, 28, 52), dim_text = rgb(135, 152, 176);

ImFont *body_font, *action_font, *title_font, *heading_font, *mono_font;
bool windowed;
float k = 1;      // (canvas units to pixels)
ImVec2 origin;    // (where the canvas's corner is)
Page page;
State state;
ImDrawList* draw;

ImVec2 at(float x, float y) { return {origin.x + x * k, origin.y + y * k}; }

void fill(ImU32 c, float x, float y, float w, float h) { draw->AddRectFilled(at(x, y), at(x + w, y + h), c); }
void line(ImU32 c, float width, float x, float y, float xx, float yy) { draw->AddLine(at(x, y), at(xx, yy), c, width * k); }
void outline(ImU32 c, float x, float y, float w, float h) {
    draw->AddRect(at(x, y), at(x + w, y + h), c, 0, 0, std::max(1.0f, k));
}

// Text in a box, as the Windows view prints it: one line, centred up and down, cut with an ellipsis if too long
enum Align { Left, Centre };
std::string fitted(ImFont* font, float size, const std::string& text, float width, bool middle) {
    auto wide = [&](const std::string& s) { return font->CalcTextSizeA(size, FLT_MAX, 0, s.c_str()).x; };
    if (wide(text) <= width) return text;
    const std::string dots = "\xE2\x80\xA6";
    // (byte positions that start a letter, so that a letter of UTF-8 is never cut)
    std::vector<size_t> starts;
    for (size_t i = 0; i < text.size(); ++i)
        if ((static_cast<unsigned char>(text[i]) & 0xC0) != 0x80) starts.push_back(i);
    starts.push_back(text.size());
    const size_t letters = starts.size() - 1;
    for (size_t keep = letters; keep > 0; --keep) {
        std::string tried;
        if (middle) {
            const size_t head = keep / 3, tail = keep - head;
            tried = text.substr(0, starts[head]) + dots + text.substr(starts[letters - tail]);
        } else
            tried = text.substr(0, starts[keep]) + dots;
        if (wide(tried) <= width) return tried;
    }
    return dots;
}
void print(float x, float y, float w, float h, ImFont* font, float size, const std::string& text, ImU32 c, Align align = Left,
           bool middle = false) {
    const float px = size * k;
    const std::string shown = fitted(font, px, text, w * k, middle);
    const ImVec2 measured = font->CalcTextSizeA(px, FLT_MAX, 0, shown.c_str());
    ImVec2 p = at(x, y);
    p.y += (h * k - measured.y) / 2;
    if (align == Centre) p.x += (w * k - measured.x) / 2;
    draw->AddText(font, px, ImVec2(std::round(p.x), std::round(p.y)), c, shown.c_str());
}

// Points of an ellipse turned by `turn` degrees about (cx, cy), from angle `from` through `sweep`
void arc(float cx, float cy, float a, float b, float turn, float from, float sweep, ImU32 c, float width) {
    std::vector<ImVec2> points;
    const float t = turn * pi / 180;
    for (int i = 0; i <= 48; ++i) {
        const float angle = (from + sweep * i / 48) * pi / 180;
        const float x = a * std::cos(angle), y = b * std::sin(angle);
        points.push_back(at(cx + x * std::cos(t) - y * std::sin(t), cy + x * std::sin(t) + y * std::cos(t)));
    }
    draw->AddPolyline(points.data(), int(points.size()), c, 0, width * k);
}

ImU32 mix(ImU32 a, ImU32 b, float t) {
    const ImVec4 x = ImGui::ColorConvertU32ToFloat4(a), y = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(x.x + (y.x - x.x) * t, x.y + (y.y - x.y) * t, x.z + (y.z - x.z) * t,
                                                 x.w + (y.w - x.w) * t));
}

// The Home page's picture: a ringed planet over a ground of dots and lines (LauncherView.cpp: hero)
void hero() {
    draw->PushClipRect(at(345, 19), at(975, 493), true);
    draw->AddRectFilledMultiColor(at(345, 19), at(975, 493), rgb(16, 34, 66), rgb(13, 26, 53), rgb(9, 18, 40), rgb(13, 26, 53));
    for (int x = 345; x < 975; x += 28)
        for (int y = 25; y < 493; y += 28) fill(rgb(96, 132, 176, 64), float(x), float(y), 1.2f, 1.2f);
    for (int x = 115; x < 1240; x += 55) line(rgb(46, 82, 128, 70), 1, 670.0f + (x - 670) * .26f, 330, float(x), 495);
    for (int y : {342, 358, 382, 416, 458}) line(rgb(46, 82, 128, 70), 1, 345, float(y), 975, float(y));
    // (a few stars, where the same numbers always put them)
    unsigned seed = 8;
    for (int i = 0; i < 46; ++i) {
        seed = seed * 1103515245u + 12345u;
        const float x = 352 + float(seed >> 8 & 0x3ff) * 616 / 1023;
        seed = seed * 1103515245u + 12345u;
        const float y = 26 + float(seed >> 8 & 0x3ff) * 280 / 1023;
        const float size = i % 7 == 0 ? 2.4f : 1.4f;
        draw->AddCircleFilled(at(x + size / 2, y + size / 2), size / 2 * k, rgb(205, 232, 255, i % 3 == 0 ? 220 : 130));
    }

    const float cx = 668, cy = 196, radius = 92;
    // (the glow behind it: fading rings of colour, in place of a gradient)
    for (int i = 24; i >= 1; --i) {
        const float t = i / 24.0f;
        draw->AddEllipseFilled(at(cx, cy), ImVec2(215 * t * k, 170 * t * k), rgb(30, 104, 170, int(10 * (1 - t) + 1)));
    }
    arc(cx, cy, 188, 44, -16, 180, 180, rgb(70, 150, 196, 150), 2.0f); // (the half of the rings behind the planet)
    arc(cx, cy, 158, 34, -16, 180, 180, rgb(96, 214, 244, 110), 1.0f);

    // (the planet, lit from its upper left: circles from its rim inwards, each a little lighter and nearer the light)
    const ImU32 rim = rgb(24, 70, 142), light = rgb(168, 232, 250);
    for (int i = 0; i <= 40; ++i) {
        const float t = i / 40.0f;
        const float r = radius * (1 - t * 0.92f);
        draw->AddCircleFilled(at(cx - 34 * t, cy - 40 * t), r * k, mix(rim, light, t * t * 0.9f + t * 0.1f), 64);
    }
    // (its bands: strips across it, turned with the rings and cut to its edge)
    const float turn = -16 * pi / 180;
    for (const auto& band : {std::array<float, 3>{-52, 9, 42}, {-24, 5, 30}, {6, 13, 48}, {38, 7, 36}, {62, 10, 54}}) {
        std::vector<ImVec2> points;
        const float top = band[0], bottom = band[0] + band[1];
        auto add = [&](float u, float v) {
            points.push_back(at(cx + u * std::cos(turn) - v * std::sin(turn), cy + u * std::sin(turn) + v * std::cos(turn)));
        };
        for (int i = 0; i <= 12; ++i) {
            const float v = std::clamp(top + (bottom - top) * i / 12, -radius, radius);
            add(-std::sqrt(radius * radius - v * v), v);
        }
        for (int i = 12; i >= 0; --i) {
            const float v = std::clamp(top + (bottom - top) * i / 12, -radius, radius);
            add(std::sqrt(radius * radius - v * v), v);
        }
        draw->AddConvexPolyFilled(points.data(), int(points.size()), rgb(12, 44, 104, int(band[2])));
    }
    draw->AddCircle(at(cx, cy), radius * k, rgb(150, 226, 250, 200), 64, 1.2f * k);

    arc(cx, cy, 188, 44, -16, 0, 180, rgb(255, 196, 84), 3.2f); // (and the half in front)
    arc(cx, cy, 158, 34, -16, 0, 180, rgb(150, 226, 250, 235), 1.4f);
    draw->AddCircleFilled(at(848.5f, 102.5f), 6.5f * k, rgb(222, 240, 250));
    line(rgb(110, 190, 230, 170), 1, 848, 110, 848, 142);
    line(rgb(110, 190, 230, 170), 1, 848, 142, 884, 142);
    fill(rgb(255, 196, 84, 252), 882, 140, 4, 4);
    draw->PopClipRect();
}

const char* name_of(Page which) {
    switch (which) {
    case Page::Home: return "Home";
    case Page::Options: return "Options";
    case Page::Controls: return "Controls";
    case Page::Build: return "Build";
    }
    return "";
}

// What each Saturn button is on a keyboard and on a gamepad, as the port has them until the player changes them.
constexpr std::array<std::array<const char*, 3>, 5> controls_table{{
    {"Directions", "Arrow keys", "D-pad"},
    {"Start", "Enter", "Start"},
    {"A, B, C", "Z, X, C", "West, south and east buttons"},
    {"X, Y, Z", "A, S, D", "Left shoulder, north, right shoulder"},
    {"L, R", "Q, E", "Triggers"},
}};

void surface() {
    draw->AddRectFilled(origin, at(canvas_w, canvas_h), background);
    draw->AddRectFilledMultiColor(at(0, 0), at(left, 512), rgb(20, 40, 74), rgb(17, 33, 62), rgb(12, 22, 44), rgb(15, 28, 54));
    const ImVec2 corner[] = {at(0, 0), at(202, 0), at(0, 199)};
    draw->AddConvexPolyFilled(corner, 3, rgb(21, 42, 78));
    for (int n = 0; n < 4; ++n) line(rgb(53, 86, 128, 110), 1, 7 + n * 18.f, 0, 0, 7 + n * 18.f);
    line(rgb(43, 62, 94), 1, left, 0, left, 512);
    fill(cyan, 29, 31, 30, 3);
    fill(gold, 63, 31, 15, 3);

    // (the frame on the right, and the Home page's picture in it)
    const ImU32 edge = rgb(44, 64, 96);
    fill(panel, 345, 19, 630, 474);
    if (page == Page::Home) hero();
    outline(edge, 345, 19, 630, 474);
    line(cyan, 2, 345, 41, 345, 19);
    line(cyan, 2, 345, 19, 386, 19);
    line(edge, 1, 956, 493, 975, 474);
    if (page != Page::Home) line(edge, 1, 373, 103, 947, 103);
    if (page == Page::Controls)
        for (int row = 0; row <= 5; ++row) line(edge, 1, 373, 160.f + row * 34, 947, 160.f + row * 34);
    if (page == Page::Home && state.progress >= 0) {
        fill(rgb(30, 50, 82), 375, 480, 572, 4);
        fill(gold, 375, 480, float(572 * std::min(1.0, state.progress)), 4);
    }
    fill(footer, 0, 512, canvas_w, 58);
    line(rgb(50, 72, 104), 1, 0, 512, canvas_w, 512);
    fill(state.has_disc && state.current ? cyan : gold, 28, 535, 7, 7);

    print(29, 40, 260, 22, action_font, 19, "SATURN RECOMPILATION", cyan);
    print(25, 66, 291, 53, title_font, 48, "MEGA MAN", white);
    print(25, 108, 60, 53, title_font, 48, "8", gold);
    print(30, 169, 264, 19, mono_font, 13, "RECOMP   /   v" MM8_VERSION "   /   LINUX", secondary);
    if (page == Page::Home) {
        print(375, 381, 400, 25, mono_font, 13, MM8_DISC_PRODUCT "   /   SEGA SATURN", cyan);
        print(374, 407, 577, 38, heading_font, 31, state.heading, white);
        print(375, 448, 574, 23, body_font, 15, state.detail, secondary, Left, true);
    } else {
        print(374, 49, 554, 45, heading_font, 31, name_of(page), white);
        if (page == Page::Controls) {
            print(376, 128, 150, 30, mono_font, 13, "SATURN", cyan);
            print(536, 128, 150, 30, mono_font, 13, "KEYBOARD", cyan);
            print(696, 128, 250, 30, mono_font, 13, "GAMEPAD", cyan);
            for (size_t row = 0; row < controls_table.size(); ++row) {
                const int y = 162 + int(row) * 34;
                print(376, float(y), 150, 30, body_font, 15, controls_table[row][0], secondary);
                print(536, float(y), 150, 30, body_font, 15, controls_table[row][1], white);
                print(696, float(y), 250, 30, body_font, 15, controls_table[row][2], white);
            }
        }
    }
}

ImFont* font(const unsigned char* data, size_t size) {
    ImFontConfig config;
    config.FontDataOwnedByAtlas = false; // (it is the program's own, not to be freed)
    return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(data), int(size), 15, &config);
}

// A control's place: an invisible button over the canvas box, for the mouse, the keyboard and a gamepad
bool place(const char* id, int x, int y, int w, int h, bool enabled, bool* hover, bool* held) {
    ImGui::SetCursorScreenPos(at(float(x), float(y)));
    ImGui::BeginDisabled(!enabled);
    // (EnableNav: an invisible button is left out of the keyboard's and the gamepad's way round the window otherwise)
    const bool used = ImGui::InvisibleButton(id, ImVec2(std::max(1.0f, w * k), std::max(1.0f, h * k)), ImGuiButtonFlags_EnableNav);
    ImGui::EndDisabled();
    *hover = enabled && ImGui::IsItemHovered();
    *held = enabled && ImGui::IsItemActive();
    return used && enabled;
}
} // namespace

void initialize(SDL_Window* window, SDL_Renderer* renderer) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // (nothing of the window's is kept)
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    body_font = font(font_regular, font_regular_size);
    action_font = heading_font = font(font_bold, font_bold_size);
    title_font = font(font_title, font_title_size);
    mono_font = font(font_medium, font_medium_size);
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowPadding = ImVec2(0, 0);
    style.WindowBorderSize = 0;
    style.FrameRounding = 0;
    style.PopupRounding = 0;
    style.PopupBorderSize = 1;
    style.AntiAliasedLinesUseTex = false; // (thin lines from triangles alone: the software renderer of pictures draws them whole)
    style.Colors[ImGuiCol_PopupBg] = ImGui::ColorConvertU32ToFloat4(input);
    style.Colors[ImGuiCol_Border] = ImGui::ColorConvertU32ToFloat4(rgb(52, 76, 108));
    style.Colors[ImGuiCol_Header] = ImGui::ColorConvertU32ToFloat4(rgb(24, 60, 96));
    style.Colors[ImGuiCol_HeaderHovered] = ImGui::ColorConvertU32ToFloat4(rgb(30, 52, 84));
    style.Colors[ImGuiCol_HeaderActive] = ImGui::ColorConvertU32ToFloat4(rgb(33, 60, 94));
    style.Colors[ImGuiCol_Text] = ImGui::ColorConvertU32ToFloat4(white);
    style.Colors[ImGuiCol_NavCursor] = ImGui::ColorConvertU32ToFloat4(cyan);
    style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.02f, 0.04f, 0.1f, 0.6f);
    style.Colors[ImGuiCol_WindowBg] = ImGui::ColorConvertU32ToFloat4(panel);
    windowed = window != nullptr;
    if (windowed) ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);
}

void destroy() {
    ImGui_ImplSDLRenderer3_Shutdown();
    if (windowed) ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void begin(float width, float height, Page shown, const State& now) {
    page = shown;
    state = now;
    ImGuiIO& io = ImGui::GetIO();
    if (windowed)
        ImGui_ImplSDL3_NewFrame();
    else {
        io.DisplaySize = ImVec2(width, height);
        io.DisplayFramebufferScale = ImVec2(1, 1);
        io.DeltaTime = 1.0f / 60;
    }
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui::NewFrame();
    const ImVec2 size = io.DisplaySize;
    k = std::min(size.x / canvas_w, size.y / canvas_h);
    origin = ImVec2(std::floor((size.x - canvas_w * k) / 2), std::floor((size.y - canvas_h * k) / 2));
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(size);
    ImGui::Begin("launcher", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollWithMouse);
    draw = ImGui::GetWindowDrawList();
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(0, 0), size, background);
    surface();
    ImGui::PushFont(body_font, 15 * k);
}

void end(SDL_Renderer* renderer) {
    ImGui::PopFont();
    ImGui::End();
    ImGui::Render();
    SDL_SetRenderDrawColor(renderer, 9, 17, 36, 255);
    SDL_RenderClear(renderer);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
}

bool button(const char* text, int x, int y, int w, int h, Look look, bool enabled, bool current) {
    bool hover = false, held = false;
    const bool used = place(text, x, y, w, h, enabled, &hover, &held);
    const float fx = float(x), fy = float(y), fw = float(w), fh = float(h);
    const bool sidebar = look != Look::Plain;
    fill(sidebar ? rgb(15, 30, 56) : panel, fx, fy, fw, fh);
    const ImU32 fg = !enabled ? dim_text : look == Look::Primary ? ink : current ? cyan : white;
    const ImU32 accent = !enabled                ? rgb(41, 56, 82)
                         : look == Look::Primary ? (held ? rgb(238, 168, 60) : hover ? rgb(255, 214, 124) : gold)
                         : current               ? rgb(24, 60, 96)
                         : held                  ? rgb(33, 60, 94)
                         : hover                 ? rgb(30, 52, 84)
                                                 : rgb(20, 36, 62);
    // (the caption's text: up to a "##", which only names the control)
    std::string caption(text);
    caption = caption.substr(0, caption.find("##"));
    if (look == Look::Primary) {
        const float tip = 11;
        const ImVec2 points[] = {at(fx, fy), at(fx + fw, fy), at(fx + fw, fy + fh - tip), at(fx + fw - tip, fy + fh), at(fx, fy + fh)};
        draw->AddConvexPolyFilled(points, 5, accent);
        const float sx = fx + fw - 30, sy = fy + fh / 2;
        line(fg, 2, sx - 5, sy - 5, sx, sy);
        line(fg, 2, sx, sy, sx - 5, sy + 5);
        print(fx + 15, fy, fw - 50, fh, action_font, 19, caption, fg);
    } else if (look == Look::Nav) {
        if (current || hover || held) fill(accent, fx, fy, fw, fh);
        if (current)
            fill(cyan, fx, fy + 7, 3, fh - 14);
        else
            line(rgb(61, 80, 108), 1, fx + 1, fy + fh - 1, fx + fw - 1, fy + fh - 1);
        print(fx + 15, fy, fw - 20, fh, body_font, 15, caption, fg);
    } else {
        fill(accent, fx, fy, fw, fh);
        outline(rgb(60, 82, 110), fx, fy, fw, fh);
        print(fx + 6, fy, fw - 12, fh, body_font, 15, caption, fg, Centre);
    }
    return used;
}

bool checkbox(const char* text, bool* value, int x, int y, int w, bool enabled) {
    bool hover = false, held = false;
    const bool used = place(text, x, y, w, 22, enabled, &hover, &held);
    if (used) *value = !*value;
    const float fx = float(x), fy = float(y);
    fill(input, fx, fy + 4, 14, 14);
    outline(enabled ? (hover ? cyan : rgb(96, 128, 168)) : rgb(52, 76, 108), fx, fy + 4, 14, 14);
    if (*value) {
        const ImU32 mark = enabled ? cyan : dim_text;
        line(mark, 2, fx + 3, fy + 11, fx + 6, fy + 14);
        line(mark, 2, fx + 6, fy + 14, fx + 11, fy + 7);
    }
    std::string caption(text);
    caption = caption.substr(0, caption.find("##"));
    print(fx + 21, fy, float(w) - 21, 22, body_font, 15, caption, enabled ? white : dim_text);
    return used;
}

bool combo(const char* id, int* index, const char* const* items, int count, int x, int y, int w, int h, bool enabled) {
    bool changed = false;
    const float fx = float(x), fy = float(y), fw = float(w), fh = float(h);
    ImGui::SetCursorScreenPos(at(fx, fy));
    ImGui::BeginDisabled(!enabled);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::ColorConvertU32ToFloat4(input));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImGui::ColorConvertU32ToFloat4(rgb(30, 52, 84)));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImGui::ColorConvertU32ToFloat4(rgb(33, 60, 94)));
    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4(input));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4(rgb(30, 52, 84)));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(enabled ? white : secondary));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10 * k, std::max(0.0f, (fh * k - 15 * k) / 2)));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8 * k, 6 * k));
    ImGui::SetNextItemWidth(fw * k);
    const int current = std::clamp(*index, 0, count - 1);
    if (ImGui::BeginCombo(id, items[current], ImGuiComboFlags_NoArrowButton)) {
        for (int i = 0; i < count; ++i) {
            const bool chosen = i == current;
            if (ImGui::Selectable(items[i], chosen, 0, ImVec2(0, 25 * k - 6 * k))) {
                changed = i != current;
                *index = i;
            }
            if (chosen) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(6);
    ImGui::EndDisabled();
    const float ax = fx + fw - 17, ay = fy + fh / 2;
    line(enabled ? cyan : secondary, 1, ax - 4, ay - 2, ax, ay + 2);
    line(enabled ? cyan : secondary, 1, ax, ay + 2, ax + 4, ay - 2);
    return changed;
}

void label(const std::string& text, int x, int y, int w, int h, bool path, bool wrap, bool dim) {
    const ImU32 c = dim ? secondary : white;
    if (path || !wrap) {
        print(float(x), float(y), float(w), float(h), body_font, 15, text, c, Left, path);
        return;
    }
    draw->PushClipRect(at(float(x), float(y)), at(float(x + w), float(y + h)), true);
    const ImVec2 p = at(float(x), float(y) + 1);
    draw->AddText(body_font, 15 * k, ImVec2(std::round(p.x), std::round(p.y)), c, text.c_str(), nullptr, w * k);
    draw->PopClipRect();
}

int question(const char* text, const char* yes, const char* no) {
    int answer = -1;
    if (!ImGui::IsPopupOpen("question")) ImGui::OpenPopup("question");
    ImGui::SetNextWindowPos(at(300, 200));
    ImGui::SetNextWindowSize(ImVec2(400 * k, 150 * k));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20 * k, 18 * k));
    if (ImGui::BeginPopupModal("question", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove)) {
        ImDrawList* outer = draw;
        draw = ImGui::GetWindowDrawList();
        label(text, 320, 218, 360, 60);
        if (button(yes, 320, 300, 175, 34, Look::Plain)) answer = 1;
        if (button(no, 505, 300, 175, 34, Look::Plain) || ImGui::IsKeyPressed(ImGuiKey_Escape)) answer = 0;
        if (answer >= 0) ImGui::CloseCurrentPopup();
        draw = outer;
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
    return answer;
}

int picture_width(int percent) { return int(canvas_w * percent / 100); }
int picture_height(int percent) { return int(canvas_h * percent / 100); }
} // namespace linux_view
