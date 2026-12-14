#include "Ui.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>

namespace collision_editor {
    namespace {

        constexpr std::uint8_t font[95][7] {
            { 0, 0, 0, 0, 0, 0, 0 },
            { 4, 4, 4, 4, 4, 0, 4 },
            { 10, 10, 10, 0, 0, 0, 0 },
            { 10, 10, 31, 10, 31, 10, 10 },
            { 4, 15, 20, 14, 5, 30, 4 },
            { 25, 26, 4, 8, 19, 3, 0 },
            { 12, 18, 20, 8, 21, 18, 13 },
            { 4, 4, 8, 0, 0, 0, 0 },
            { 2, 4, 8, 8, 8, 4, 2 },
            { 8, 4, 2, 2, 2, 4, 8 },
            { 0, 21, 14, 31, 14, 21, 0 },
            { 0, 4, 4, 31, 4, 4, 0 },
            { 0, 0, 0, 0, 0, 4, 8 },
            { 0, 0, 0, 31, 0, 0, 0 },
            { 0, 0, 0, 0, 0, 0, 4 },
            { 1, 2, 2, 4, 8, 8, 16 },
            { 14, 17, 19, 21, 25, 17, 14 },
            { 4, 12, 4, 4, 4, 4, 14 },
            { 14, 17, 1, 2, 4, 8, 31 },
            { 30, 1, 1, 14, 1, 1, 30 },
            { 2, 6, 10, 18, 31, 2, 2 },
            { 31, 16, 16, 30, 1, 17, 14 },
            { 6, 8, 16, 30, 17, 17, 14 },
            { 31, 1, 2, 4, 8, 8, 8 },
            { 14, 17, 17, 14, 17, 17, 14 },
            { 14, 17, 17, 15, 1, 2, 12 },
            { 0, 0, 4, 0, 4, 0, 0 },
            { 0, 0, 4, 0, 4, 4, 8 },
            { 2, 4, 8, 16, 8, 4, 2 },
            { 0, 0, 31, 0, 31, 0, 0 },
            { 8, 4, 2, 1, 2, 4, 8 },
            { 14, 17, 1, 6, 4, 0, 4 },
            { 14, 17, 23, 21, 23, 16, 14 },
            { 14, 17, 17, 31, 17, 17, 17 },
            { 30, 17, 17, 30, 17, 17, 30 },
            { 15, 16, 16, 16, 16, 16, 15 },
            { 30, 17, 17, 17, 17, 17, 30 },
            { 31, 16, 16, 30, 16, 16, 31 },
            { 31, 16, 16, 30, 16, 16, 16 },
            { 14, 17, 16, 23, 17, 17, 14 },
            { 17, 17, 17, 31, 17, 17, 17 },
            { 14, 4, 4, 4, 4, 4, 14 },
            { 7, 2, 2, 2, 18, 18, 12 },
            { 17, 18, 20, 24, 20, 18, 17 },
            { 16, 16, 16, 16, 16, 16, 31 },
            { 17, 27, 21, 21, 17, 17, 17 },
            { 17, 17, 25, 21, 19, 17, 17 },
            { 14, 17, 17, 17, 17, 17, 14 },
            { 30, 17, 17, 30, 16, 16, 16 },
            { 14, 17, 17, 17, 21, 18, 13 },
            { 30, 17, 17, 30, 20, 18, 17 },
            { 15, 16, 16, 14, 1, 1, 30 },
            { 31, 4, 4, 4, 4, 4, 4 },
            { 17, 17, 17, 17, 17, 17, 14 },
            { 17, 17, 17, 17, 17, 10, 4 },
            { 17, 17, 17, 21, 21, 27, 17 },
            { 17, 17, 10, 4, 10, 17, 17 },
            { 17, 17, 10, 4, 4, 4, 4 },
            { 31, 1, 2, 4, 8, 16, 31 },
            { 14, 8, 8, 8, 8, 8, 14 },
            { 16, 8, 8, 4, 2, 2, 1 },
            { 14, 2, 2, 2, 2, 2, 14 },
            { 4, 10, 17, 0, 0, 0, 0 },
            { 0, 0, 0, 0, 0, 0, 31 },
            { 8, 4, 0, 0, 0, 0, 0 },
            { 0, 0, 14, 1, 15, 17, 15 },
            { 16, 16, 22, 25, 17, 17, 30 },
            { 0, 0, 15, 16, 16, 16, 15 },
            { 1, 1, 13, 19, 17, 17, 15 },
            { 0, 0, 14, 17, 31, 16, 14 },
            { 6, 9, 8, 30, 8, 8, 8 },
            { 0, 15, 17, 17, 15, 1, 14 },
            { 16, 16, 22, 25, 17, 17, 17 },
            { 4, 0, 12, 4, 4, 4, 14 },
            { 2, 0, 6, 2, 2, 18, 12 },
            { 16, 16, 18, 20, 24, 20, 18 },
            { 12, 4, 4, 4, 4, 4, 14 },
            { 0, 0, 26, 21, 21, 21, 21 },
            { 0, 0, 22, 25, 17, 17, 17 },
            { 0, 0, 14, 17, 17, 17, 14 },
            { 0, 30, 17, 17, 30, 16, 16 },
            { 0, 15, 17, 17, 15, 1, 1 },
            { 0, 0, 22, 25, 16, 16, 16 },
            { 0, 0, 15, 16, 14, 1, 30 },
            { 8, 8, 30, 8, 8, 9, 6 },
            { 0, 0, 17, 17, 17, 19, 13 },
            { 0, 0, 17, 17, 17, 10, 4 },
            { 0, 0, 17, 21, 21, 21, 10 },
            { 0, 0, 17, 10, 4, 10, 17 },
            { 0, 17, 17, 17, 15, 1, 14 },
            { 0, 0, 31, 2, 4, 8, 31 },
            { 2, 4, 4, 8, 4, 4, 2 },
            { 4, 4, 4, 4, 4, 4, 4 },
            { 8, 4, 4, 2, 4, 4, 8 },
            { 0, 0, 9, 22, 0, 0, 0 },
        };

        void color(SDL_Renderer* renderer, SDL_Color value) {
            SDL_SetRenderDrawColor(renderer, value.r, value.g, value.b, value.a);
        }

    }

    Layout::Layout(SDL_Window* window) {
        int width, height;
        SDL_GetWindowSize(window, &width, &height);
        constexpr int head = 58, left = 178, right = 244, strip = 136, bottom = 28;
        const int middle = height - head - strip - bottom;
        header = { 0, 0, width, head };
        tools = { 0, head, left, middle };
        canvas = { left, head, width - left - right, middle };
        inspector = { width - right, head, right, middle };
        frames = { 0, head + middle, width, strip };
        footer = { 0, height - bottom, width, bottom };
    }

    bool contains(const SDL_Rect& box, float x, float y) {
        return x >= box.x && x < box.x + box.w && y >= box.y && y < box.y + box.h;
    }

    Ui::Ui(SDL_Renderer* renderer) : renderer(renderer) {
    }

    void Ui::begin() {
        actions.clear();
        SDL_GetMouseState(&mouseX, &mouseY);
        color(renderer, background);
        SDL_RenderClear(renderer);
    }

    void Ui::fill(SDL_Rect box, SDL_Color value) {
        SDL_FRect rect;
        SDL_RectToFRect(&box, &rect);
        fillFloat(rect, value);
    }

    void Ui::fillFloat(SDL_FRect box, SDL_Color value) {
        color(renderer, value);
        SDL_RenderFillRect(renderer, &box);
    }

    void Ui::borderBox(SDL_Rect box, SDL_Color value) {
        SDL_FRect rect;
        SDL_RectToFRect(&box, &rect);
        color(renderer, value);
        SDL_RenderRect(renderer, &rect);
    }

    void Ui::line(kit2d::Vec2 a, kit2d::Vec2 b, SDL_Color value) {
        const auto visible = [](float coordinate) {
            return std::clamp(coordinate, -100000.0f, 100000.0f);
        };
        color(renderer, value);
        SDL_RenderLine(renderer, visible(a.x), visible(a.y), visible(b.x), visible(b.y));
    }

    void Ui::text(int x, int y, std::string_view value, SDL_Color ink, int width, float size) {
        const float advance = size * 6;
        const auto max = width < 0 ? value.size() : static_cast<std::size_t>(width / advance);
        std::string label;
        if (value.size() > max && max > 3) {
            label = std::string(value.substr(0, max - 3)) + "...";
            value = label;
        } else {
            value = value.substr(0, max);
        }

        std::vector<SDL_FRect> marks;
        marks.reserve(value.size() * 16);
        float cursor = static_cast<float>(x);
        for (const unsigned char ch : value) {
            const auto& pixels = font[(ch < 32 || ch > 126 ? '?' : ch) - 32];
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 5; ++col) {
                    if (pixels[row] & (16 >> col))
                        marks.push_back({ cursor + col * size, y + row * size, size, size });
                }
            }
            cursor += advance;
        }
        if (!marks.empty()) {
            color(renderer, ink);
            SDL_RenderFillRects(renderer, marks.data(), static_cast<int>(marks.size()));
        }
    }

    void Ui::button(
        SDL_Rect box, std::string_view label, std::function<void()> action, bool selected,
        bool enabled
    ) {
        const bool hovered = enabled && contains(box, mouseX, mouseY);
        const SDL_Color idle { 41, 48, 60, 255 };
        const SDL_Color hover { 59, 70, 88, 255 };
        const SDL_Color active { 44, 67, 98, 255 };
        const SDL_Color disabled { 104, 115, 133, 255 };
        fill(box, selected ? active : hovered ? hover : idle);
        borderBox(box, selected ? accent : border);
        text(box.x + 8, box.y + (box.h - 10) / 2, label,
            enabled ? selected ? accent : textColor : disabled, box.w - 15);
        if (enabled)
            hotZone(box, std::move(action));
    }

    void Ui::hotZone(SDL_Rect box, std::function<void()> action) {
        actions.push_back({ box, std::move(action) });
    }

    void Ui::clearActions() {
        actions.clear();
    }

    bool Ui::click(float x, float y) {
        for (auto action = actions.rbegin(); action != actions.rend(); ++action) {
            if (contains(action->box, x, y)) {
                action->call();
                return true;
            }
        }
        return false;
    }

}
