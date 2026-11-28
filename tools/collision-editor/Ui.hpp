#ifndef KIT2D_COLLISION_EDITOR_UI_HPP
#define KIT2D_COLLISION_EDITOR_UI_HPP

#include "kit2d/sprite/Vec2.hpp"

#include <SDL3/SDL.h>

#include <functional>
#include <string_view>
#include <vector>

namespace collision_editor {

    struct Layout {
        SDL_Rect header;
        SDL_Rect tools;
        SDL_Rect canvas;
        SDL_Rect inspector;
        SDL_Rect frames;
        SDL_Rect footer;

        explicit Layout(SDL_Window* window);
    };

    bool contains(const SDL_Rect& box, float x, float y);

    class Ui {
    public:
        static constexpr SDL_Color background { 22, 25, 30, 255 };
        static constexpr SDL_Color panel { 32, 37, 46, 255 };
        static constexpr SDL_Color border { 55, 64, 77, 255 };
        static constexpr SDL_Color textColor { 231, 235, 242, 255 };
        static constexpr SDL_Color muted { 155, 169, 189, 255 };
        static constexpr SDL_Color accent { 125, 183, 255, 255 };

        explicit Ui(SDL_Renderer* renderer);
        void begin();
        void fill(SDL_Rect box, SDL_Color color);
        void fillFloat(SDL_FRect box, SDL_Color color);
        void borderBox(SDL_Rect box, SDL_Color color);
        void line(kit2d::Vec2 a, kit2d::Vec2 b, SDL_Color color);
        void text(
            int x, int y, std::string_view value, SDL_Color color = textColor, int width = -1,
            float size = 1.5f
        );
        void button(
            SDL_Rect box, std::string_view label, std::function<void()> action,
            bool selected = false, bool enabled = true
        );
        void hotZone(SDL_Rect box, std::function<void()> action);
        void clearActions();
        bool click(float x, float y);

    private:
        struct Action {
            SDL_Rect box;
            std::function<void()> call;
        };

        SDL_Renderer* renderer;
        float mouseX { 0 };
        float mouseY { 0 };
        std::vector<Action> actions;
    };

}

#endif
