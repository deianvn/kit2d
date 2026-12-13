#ifndef KIT2D_COLLISION_EDITOR_EDITOR_HPP
#define KIT2D_COLLISION_EDITOR_EDITOR_HPP

#include "Artwork.hpp"
#include "CanvasGeometry.hpp"
#include "Ui.hpp"

#include <deque>

namespace collision_editor {

    class Editor {
    public:
        Editor(SDL_Window* window, SDL_Renderer* renderer, bool trustedPages = false);
        void openArtwork(const std::vector<fs::path>& paths);
        void openMasks(const fs::path& path);
        void run();

    private:
        enum class Tool { Select, Brush, Erase, Rectangle, Circle, Pen };
        enum class Gesture { None, Pan, Paint, CreateShape, EditShape, Pen };
        enum class Dialog { None, Artwork, Masks, SaveAs, Quit };

        struct Knot {
            Vec2 point;
            Vec2 tangent;
        };

        struct BrowseEntry {
            fs::path path;
            bool directory;
        };

        SDL_Window* window;
        SDL_Renderer* renderer;
        bool trustedPages;
        Ui ui;
        Artwork artwork;
        Document document;
        fs::path masksPath;
        std::vector<std::string> sprites;
        std::string sprite;
        std::vector<kit2d::CollisionFrameId> frames;
        std::size_t frameIndex { 0 };
        std::size_t firstFrame { 0 };
        bool shared { true };
        std::size_t layer { 0 };
        Tool tool { Tool::Select };
        bool showAll { false };
        bool showSelection { false };
        bool fitCircle { false };
        bool paintPixels { false };
        int brushSize { 5 };

        std::map<std::pair<std::string, kit2d::CollisionFrameId>, Mask> selections;
        Mask pixelDraft;
        Texture pixelOverlay { nullptr, SDL_DestroyTexture };
        Texture selectionOverlay { nullptr, SDL_DestroyTexture };
        bool overlaysDirty { true };
        float zoom { 1 };
        Vec2 imageOrigin {};
        bool fitOnResize { true };

        Gesture gesture { Gesture::None };
        Vec2 gestureStart {};
        Vec2 previousPoint {};
        Vec2 pointer {};
        Layer originalLayer;
        Layer draftLayer;
        std::optional<std::size_t> selected;
        std::optional<std::size_t> selectedHandle;
        std::optional<std::size_t> selectedCorner;
        std::vector<Knot> knots;

        Dialog dialog { Dialog::None };
        std::vector<BrowseEntry> entries;
        fs::path directory;
        std::string pathText;
        std::size_t firstEntry { 0 };
        bool selectPath { false };
        bool confirmed { false };
        bool acceptingDrops { false };
        std::vector<fs::path> droppedPaths;
        bool running { true };
        bool dirty { false };
        std::deque<Document> undo;
        std::deque<Document> redo;
        std::string status;

        void refreshSprites();
        void changeSprite(int delta);
        void chooseFrame(std::size_t index);
        void scrollFrames(int delta);
        std::size_t visibleFrameCount(const Layout& layout) const;
        kit2d::CollisionFrameId frameId() const;
        kit2d::CollisionFrameId scope() const;
        const Frame* frame() const;
        SDL_Point frameSize() const;
        const Layer& activeLayer(std::size_t index) const;
        const Layer& displayLayer(std::size_t index) const;
        void switchLayer(std::size_t index);
        bool canUseTool(Tool candidate) const;
        void switchTool(Tool candidate);
        void switchScope(bool allFrames);
        void resetGesture();
        Mask& selection();
        const Mask* findSelection() const;
        void selectAlpha();
        void clearSelection();
        void generateLayers();
        void checkPixelSize(const Layer& data, kit2d::CollisionFrameId id, const Frame& image) const;
        void validateArtwork(const Document& candidate) const;
        void commit(Layers layers, bool changedPixelLayer);
        void commitLayer(Layer data);
        void setLayerState(Layer data);
        void deleteShape();
        void applyHistory(bool forward);

        void handle(const SDL_Event& event);
        void key(SDL_Keycode key, SDL_Keymod modifiers);
        void mouseDown(const SDL_MouseButtonEvent& event);
        void mouseMove(const SDL_MouseMotionEvent& event);
        void mouseUp(const SDL_MouseButtonEvent& event);
        void wheel(const SDL_MouseWheelEvent& event);
        void startPaint(Vec2 where);
        void stroke(Vec2 where);
        void pick(Vec2 where);
        void updateShape(Vec2 where);
        void finishPath();
        void setBrushSize(int size);
        void fit();
        void zoomAt(Vec2 at, float factor);
        Vec2 canvasPoint(Vec2 point) const;
        Vec2 imagePoint(Vec2 point) const;

        void openDialog(Dialog mode, const fs::path& suggested = {});
        void browse(const fs::path& path);
        void closeDialog();
        void submitDialog();
        void typePath(std::string_view input);
        void save(const fs::path& destination);
        void loadDroppedPaths();
        void requestQuit();

        void draw();
        void drawTools(const SDL_Rect& area);
        void drawInspector(const SDL_Rect& area);
        void drawFrameStrip(const Layout& layout);
        void drawCanvas(const SDL_Rect& area);
        void drawDialog(const Layout& layout);
        void drawLineStrip(const std::vector<Vec2>& points, SDL_Color color);
        void drawLayer(const Layer& data, std::size_t index);
        void drawHandles(const std::vector<Vec2>& points, SDL_Color color);
        void drawPaths(const kit2d::VectorCollisionPaths& paths, SDL_Color color);
        void updateOverlays();
        void uploadOverlay(Texture& texture, const Mask& mask, SDL_Color color);
    };

}

#endif
