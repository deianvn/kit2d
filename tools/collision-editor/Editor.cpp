#include "Editor.hpp"
#include "CollisionJson.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace collision_editor {
    namespace {

        using namespace kit2d;
        using Op = CollisionPathCommand::Op;
        constexpr std::size_t historyLimit = 24;
        constexpr int frameTile = 96;

        float segmentDistance(Vec2 point, Vec2 a, Vec2 b) {
            const auto delta = b - a;
            const auto lengthSquared = delta.dot(delta);
            const float t = lengthSquared > 0
                ? std::clamp((point - a).dot(delta) / lengthSquared, 0.0f, 1.0f)
                : 0.0f;
            return (point - (a + delta * t)).length();
        }

        bool insideOutline(Vec2 point, const std::vector<Vec2>& points) {
            bool inside = false;
            for (std::size_t i = 1; i < points.size(); ++i) {
                const auto a = points[i - 1], b = points[i];
                if ((a.y > point.y) != (b.y > point.y) &&
                    point.x < a.x + (b.x - a.x) * (point.y - a.y) / (b.y - a.y)) {
                    inside = !inside;
                }
            }
            return inside;
        }

        const PixelCollisionMask* pixelMask(const Layer& layer) {
            return layer ? std::get_if<PixelCollisionMask>(&*layer) : nullptr;
        }

        bool atlasManifest(const fs::path& path) {
            const auto contents = readText(path);
            const auto json = kit2d::detail::CollisionJsonParser(contents).parse();
            using Json = kit2d::detail::CollisionJson;
            const auto* fields = std::get_if<Json::Object>(&json.value);
            return fields && fields->count("pages") && fields->count("regions");
        }

        Layer simpleShape(const CollisionShape& shape) {
            if (const auto* rect = std::get_if<CollisionRect>(&shape))
                return SimpleCollisionShape { *rect };
            return SimpleCollisionShape { std::get<CollisionCircle>(shape) };
        }

    }

    Editor::Editor(SDL_Window* window, SDL_Renderer* renderer)
        : window(window), renderer(renderer), ui(renderer) {
    }

    void Editor::openArtwork(const std::vector<fs::path>& paths) {
        auto loaded = loadArtwork(renderer, paths);
        artwork = std::move(loaded);
        const auto found = artwork.find(sprite);
        if (found == artwork.end())
            sprite = artwork.begin()->first;
        selections.clear();
        refreshSprites();
        status = "Source frames loaded";
    }

    void Editor::openMasks(const fs::path& path) {
        auto loaded = Document::open(path);
        document = std::move(loaded);
        if (!document.profiles.empty() && !document.profiles.count(sprite))
            sprite = document.profiles.begin()->first;
        masksPath = path;
        dirty = false;
        undo.clear();
        redo.clear();
        selections.clear();
        refreshSprites();
        status = "Opened " + path.filename().u8string();
    }

    void Editor::refreshSprites() {
        const auto previous = frames.empty() ? CollisionFrameId {} : frameId();
        sprites.clear();
        for (const auto& entry : artwork)
            sprites.push_back(entry.first);
        for (const auto& entry : document.profiles) {
            if (!artwork.count(entry.first))
                sprites.push_back(entry.first);
        }
        std::sort(sprites.begin(), sprites.end());
        if (!sprites.empty() && !std::binary_search(sprites.begin(), sprites.end(), sprite))
            sprite = sprites.front();
        if (sprites.empty())
            sprite.clear();

        frames.clear();
        const auto image = artwork.find(sprite);
        if (image != artwork.end()) {
            for (const auto& frame : image->second)
                frames.push_back(frame.id);
        }
        for (const auto& entry : document.profile(sprite).frames)
            frames.push_back(entry.first);
        if (frames.empty() && !sprite.empty())
            frames.push_back(std::nullopt);
        std::sort(frames.begin(), frames.end());
        frames.erase(std::unique(frames.begin(), frames.end()), frames.end());
        const auto match = std::find(frames.begin(), frames.end(), previous);
        frameIndex = match == frames.end() ? 0 : static_cast<std::size_t>(match - frames.begin());
        firstFrame = 0;
        if (!frameId())
            shared = true;
        chooseFrame(frameIndex);
    }

    void Editor::changeSprite(int delta) {
        if (sprites.size() < 2)
            return;
        const auto current = std::find(sprites.begin(), sprites.end(), sprite);
        const auto size = static_cast<int>(sprites.size());
        const auto index = (static_cast<int>(current - sprites.begin()) + delta + size) % size;
        sprite = sprites[index];
        frames.clear();
        refreshSprites();
    }

    void Editor::chooseFrame(std::size_t index) {
        resetGesture();
        frameIndex = index;
        if (!frameId())
            shared = true;
        const auto visible = visibleFrameCount(Layout { window });
        if (index < firstFrame)
            firstFrame = index;
        if (index >= firstFrame + visible)
            firstFrame = index - visible + 1;
        overlaysDirty = true;
        fit();
    }

    void Editor::scrollFrames(int delta) {
        const auto visible = visibleFrameCount(Layout { window });
        const int maximum = frames.size() > visible ? static_cast<int>(frames.size() - visible) : 0;
        firstFrame = std::clamp(static_cast<int>(firstFrame) + delta, 0, maximum);
    }

    std::size_t Editor::visibleFrameCount(const Layout& layout) const {
        return std::max(1, (layout.frames.w - 32) / frameTile);
    }

    CollisionFrameId Editor::frameId() const {
        return frames.empty() ? CollisionFrameId {} : frames[frameIndex];
    }

    CollisionFrameId Editor::scope() const {
        return shared ? CollisionFrameId {} : frameId();
    }

    const Frame* Editor::frame() const {
        const auto found = artwork.find(sprite);
        if (found == artwork.end())
            return nullptr;
        const auto id = frameId();
        const auto& list = found->second;
        const auto match = std::lower_bound(list.begin(), list.end(), id, [](const Frame& a, auto b) {
            return a.id < b;
        });
        return match != list.end() && match->id == id ? &*match : nullptr;
    }

    SDL_Point Editor::frameSize() const {
        if (const auto* image = frame())
            return { image->alpha.width, image->alpha.height };
        const auto& profile = document.profile(sprite);
        if (const auto* mask = pixelMask(profile.effective(frameId(), 3)))
            return { mask->width, mask->height };
        if (const auto* mask = pixelMask(profile.shared[3]))
            return { mask->width, mask->height };
        Vec2 extent { 32, 32 };
        for (std::size_t i = 0; i < 2; ++i) {
            for (const auto& shape : shapes(profile.effective(frameId(), i))) {
                const auto edge = bounds(shape).high;
                extent.x = std::max(extent.x, edge.x);
                extent.y = std::max(extent.y, edge.y);
            }
        }
        const auto& vector = profile.effective(frameId(), 2);
        if (vector) {
            if (const auto* paths = std::get_if<VectorCollisionPaths>(&*vector)) {
                for (const auto& path : paths->paths) {
                    for (const auto point : handles(path)) {
                        extent.x = std::max(extent.x, point.x);
                        extent.y = std::max(extent.y, point.y);
                    }
                }
            }
        }
        return { static_cast<int>(std::ceil(std::min(extent.x, 4096.0f))),
            static_cast<int>(std::ceil(std::min(extent.y, 4096.0f))) };
    }

    const Layer& Editor::activeLayer(std::size_t index) const {
        return document.profile(sprite).effective(scope(), index);
    }

    const Layer& Editor::displayLayer(std::size_t index) const {
        return index == layer && gesture == Gesture::EditShape ? draftLayer : activeLayer(index);
    }

    void Editor::switchLayer(std::size_t index) {
        resetGesture();
        layer = index;
        if (!canUseTool(tool))
            tool = Tool::Select;
        if (layer != 3)
            paintPixels = false;
        overlaysDirty = true;
    }

    bool Editor::canUseTool(Tool candidate) const {
        switch (candidate) {
        case Tool::Rectangle: case Tool::Circle: return layer < 2;
        case Tool::Pen: return layer == 2;
        default: return true;
        }
    }

    void Editor::switchTool(Tool candidate) {
        if (!canUseTool(candidate))
            return;
        resetGesture();
        tool = candidate;
        if (candidate == Tool::Brush || candidate == Tool::Erase)
            showSelection = !paintPixels;
    }

    void Editor::switchScope(bool allFrames) {
        if (!allFrames && !frameId())
            return;
        shared = allFrames;
        resetGesture();
        overlaysDirty = true;
    }

    void Editor::resetGesture() {
        gesture = Gesture::None;
        originalLayer.reset();
        draftLayer.reset();
        selected.reset();
        selectedHandle.reset();
        selectedCorner.reset();
        knots.clear();
        pixelDraft = {};
        overlaysDirty = true;
        SDL_CaptureMouse(SDL_FALSE);
    }

    Mask& Editor::selection() {
        const auto key = std::make_pair(sprite, frameId());
        const auto found = selections.find(key);
        if (found != selections.end())
            return found->second;
        const auto size = frameSize();
        return selections.emplace(key, Mask { size.x, size.y }).first->second;
    }

    const Mask* Editor::findSelection() const {
        const auto found = selections.find({ sprite, frameId() });
        return found == selections.end() ? nullptr : &found->second;
    }

    void Editor::selectAlpha() {
        if (sprite.empty())
            return;
        auto& mask = selection();
        if (const auto* image = frame())
            mask = image->alpha;
        else
            std::fill(mask.pixels.begin(), mask.pixels.end(), 1);
        showSelection = true;
        overlaysDirty = true;
        status = "Selection filled";
    }

    void Editor::clearSelection() {
        selections.erase({ sprite, frameId() });
        overlaysDirty = true;
        status = "Selection cleared";
    }

    void Editor::generateLayers() {
        const auto* mask = findSelection();
        if (!mask)
            throw std::invalid_argument { "Paint a selection or use Select alpha first" };
        const auto* image = frame();
        auto layers = generate(*mask, image ? &image->alpha : nullptr, fitCircle);
        commit(std::move(layers), true);
        showSelection = false;
        resetGesture();
        tool = Tool::Select;
        status = shared ? "Generated four shared layers" : "Generated four frame layers";
    }

    void Editor::checkPixelSize(const Layer& data, CollisionFrameId id, const Frame& image) const {
        if (const auto* mask = pixelMask(data)) {
            if (mask->width != image.alpha.width || mask->height != image.alpha.height) {
                throw std::invalid_argument { "Pixel mask dimensions differ from frame " +
                    (id ? std::to_string(*id) : std::string("still")) };
            }
        }
    }

    void Editor::validateArtwork(const Document& candidate) const {
        for (const auto& entry : artwork) {
            const auto& profile = candidate.profile(entry.first);
            for (const auto& image : entry.second) {
                try {
                    checkPixelSize(profile.effective(image.id, 3), image.id, image);
                } catch (const std::invalid_argument& error) {
                    throw std::invalid_argument { entry.first + ": " + error.what() };
                }
            }
        }
    }

    void Editor::commit(Layers layers, bool changedPixelLayer) {
        if (sprite.empty())
            return;
        const auto target = scope();
        const auto& profile = document.profile(sprite);
        const auto found = artwork.find(sprite);
        if (changedPixelLayer && found != artwork.end() && layers[3]) {
            for (const auto& image : found->second) {
                if (target ? image.id != target : profile.own(image.id, 3) && image.id)
                    continue;
                try {
                    checkPixelSize(layers[3], image.id, image);
                } catch (const std::invalid_argument& error) {
                    if (!target)
                        throw std::invalid_argument { "Shared pixel size differs. Edit This frame" };
                    throw;
                }
            }
        }

        if (undo.size() == historyLimit)
            undo.pop_front();
        undo.push_back(document);
        redo.clear();
        document.profiles[sprite].edit(target) = std::move(layers);
        dirty = true;
        overlaysDirty = true;
    }

    void Editor::commitLayer(Layer data) {
        if (data && (layer == 1 || layer == 2)) {
            Document preview;
            preview.profiles[sprite].shared[layer] = data;
            CollisionMasks::fromJson(preview.toJson());
        }
        const auto target = scope();
        const auto& profile = document.profile(sprite);
        Layers layers;
        for (std::size_t i = 0; i < layers.size(); ++i)
            layers[i] = profile.own(target, i);
        layers[layer] = std::move(data);
        commit(std::move(layers), layer == 3);
    }

    void Editor::setLayerState(Layer data) {
        commitLayer(std::move(data));
        resetGesture();
        status = "Layer state updated";
    }

    void Editor::deleteShape() {
        if (!selected)
            return;
        const auto& data = activeLayer(layer);
        if (layer == 1 && data) {
            auto compound = std::get<CompoundCollisionShapes>(*data);
            compound.shapes.erase(compound.shapes.begin() + *selected);
            setLayerState(compound.shapes.empty() ? Layer { CollisionLayerData {} } : Layer { compound });
        } else if (layer == 2 && data) {
            auto vector = std::get<VectorCollisionPaths>(*data);
            vector.paths.erase(vector.paths.begin() + *selected);
            vector.mesh.reset();
            setLayerState(vector.paths.empty() ? Layer { CollisionLayerData {} } : Layer { vector });
        } else if (layer == 0) {
            setLayerState(CollisionLayerData {});
        }
    }

    void Editor::applyHistory(bool forward) {
        auto& source = forward ? redo : undo;
        auto& destination = forward ? undo : redo;
        if (source.empty())
            return;
        destination.push_back(std::move(document));
        document = std::move(source.back());
        source.pop_back();
        refreshSprites();
        dirty = true;
        status = forward ? "Redid mask edit" : "Undid mask edit";
    }

    void Editor::run() {
        draw();
        while (running) {
            SDL_Event event;
            if (!SDL_WaitEvent(&event))
                throw std::runtime_error { SDL_GetError() };
            try {
                handle(event);
            } catch (const std::exception& error) {
                resetGesture();
                status = error.what();
            }
            if (running && (event.type != SDL_MOUSEMOTION || !SDL_HasEvent(SDL_MOUSEMOTION)))
                draw();
        }
    }

    void Editor::handle(const SDL_Event& event) {
        switch (event.type) {
        case SDL_QUIT:
            requestQuit();
            break;
        case SDL_WINDOWEVENT:
            if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                if (fitOnResize)
                    fit();
                scrollFrames(0);
            }
            if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                resetGesture();
                overlaysDirty = true;
            }
            break;
        case SDL_KEYDOWN:
            if (!event.key.repeat)
                key(event.key.keysym.sym, static_cast<SDL_Keymod>(event.key.keysym.mod));
            break;
        case SDL_TEXTINPUT:
            if (dialog != Dialog::None && dialog != Dialog::Quit)
                typePath(event.text.text);
            break;
        case SDL_MOUSEBUTTONDOWN: mouseDown(event.button); break;
        case SDL_MOUSEBUTTONUP: mouseUp(event.button); break;
        case SDL_MOUSEMOTION: mouseMove(event.motion); break;
        case SDL_MOUSEWHEEL: wheel(event.wheel); break;
        case SDL_DROPBEGIN:
            acceptingDrops = true;
            droppedPaths.clear();
            break;
        case SDL_DROPFILE: {
            std::unique_ptr<char, decltype(&SDL_free)> path { event.drop.file, SDL_free };
            droppedPaths.push_back(fs::u8path(path.get()));
            if (!acceptingDrops)
                loadDroppedPaths();
            break;
        }
        case SDL_DROPCOMPLETE:
            acceptingDrops = false;
            loadDroppedPaths();
            break;
        default:
            break;
        }
    }

    void Editor::key(SDL_Keycode code, SDL_Keymod modifiers) {
        const bool shortcut = (modifiers & (KMOD_CTRL | KMOD_GUI)) != 0;
        if (dialog != Dialog::None) {
            if (code == SDLK_ESCAPE)
                closeDialog();
            else if (code == SDLK_RETURN || code == SDLK_KP_ENTER)
                submitDialog();
            else if (dialog != Dialog::Quit) {
                if (shortcut && code == SDLK_a)
                    selectPath = true;
                if (shortcut && code == SDLK_v && SDL_HasClipboardText()) {
                    std::unique_ptr<char, decltype(&SDL_free)> data { SDL_GetClipboardText(), SDL_free };
                    if (data)
                        typePath(data.get());
                }
                if (code == SDLK_BACKSPACE) {
                    if (selectPath)
                        pathText.clear();
                    else if (!pathText.empty()) {
                        std::size_t start = pathText.size() - 1;
                        while (start > 0 && (static_cast<unsigned char>(pathText[start]) & 0xc0) == 0x80)
                            --start;
                        pathText.erase(start);
                    }
                    selectPath = confirmed = false;
                }
            }
            return;
        }

        if (shortcut) {
            if (code == SDLK_s) {
                if (masksPath.empty() || (modifiers & KMOD_SHIFT))
                    openDialog(Dialog::SaveAs, masksPath);
                else
                    save(masksPath);
            }
            if (code == SDLK_o)
                openDialog((modifiers & KMOD_SHIFT) ? Dialog::Masks : Dialog::Artwork);
            if (code == SDLK_z)
                applyHistory((modifiers & KMOD_SHIFT) != 0);
            if (code == SDLK_y)
                applyHistory(true);
            return;
        }

        if (code >= SDLK_1 && code <= SDLK_4) {
            switchLayer(static_cast<std::size_t>(code - SDLK_1));
            return;
        }
        if (code == SDLK_ESCAPE) {
            resetGesture();
            overlaysDirty = true;
        } else if (code == SDLK_DELETE || code == SDLK_BACKSPACE) {
            deleteShape();
        } else if (code == SDLK_RETURN && tool == Tool::Pen) {
            finishPath();
        } else if (code == SDLK_LEFT && frameIndex > 0) {
            chooseFrame(frameIndex - 1);
        } else if (code == SDLK_RIGHT && frameIndex + 1 < frames.size()) {
            chooseFrame(frameIndex + 1);
        } else if (code == SDLK_b) {
            switchTool(Tool::Brush);
        } else if (code == SDLK_e) {
            switchTool(Tool::Erase);
        } else if (code == SDLK_v) {
            switchTool(Tool::Select);
        } else if (code == SDLK_f) {
            fit();
        } else if (code == SDLK_LEFTBRACKET || code == SDLK_RIGHTBRACKET) {
            setBrushSize(brushSize + (code == SDLK_LEFTBRACKET ? -1 : 1));
        }
    }

    void Editor::mouseDown(const SDL_MouseButtonEvent& event) {
        if (event.button == SDL_BUTTON_LEFT && ui.click(event.x, event.y))
            return;
        if (dialog != Dialog::None || sprite.empty() ||
            !contains(Layout { window }.canvas, event.x, event.y))
            return;
        pointer = { static_cast<float>(event.x), static_cast<float>(event.y) };
        const auto where = imagePoint(pointer);
        if (event.button == SDL_BUTTON_MIDDLE ||
            (event.button == SDL_BUTTON_LEFT && SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_SPACE])) {
            gesture = Gesture::Pan;
            previousPoint = pointer;
        } else if (event.button == SDL_BUTTON_RIGHT && tool == Tool::Pen) {
            finishPath();
            return;
        } else if (event.button == SDL_BUTTON_LEFT) {
            gestureStart = previousPoint = where;
            switch (tool) {
            case Tool::Brush: case Tool::Erase: startPaint(where); break;
            case Tool::Rectangle: case Tool::Circle: gesture = Gesture::CreateShape; break;
            case Tool::Select: pick(where); break;
            case Tool::Pen:
                if (knots.size() >= 3 && (where - knots.front().point).length() < 7.0f / zoom) {
                    finishPath();
                    return;
                }
                knots.push_back({ where, {} });
                gesture = Gesture::Pen;
                break;
            }
        }
        if (gesture != Gesture::None)
            SDL_CaptureMouse(SDL_TRUE);
    }

    void Editor::mouseMove(const SDL_MouseMotionEvent& event) {
        pointer = { static_cast<float>(event.x), static_cast<float>(event.y) };
        const auto where = imagePoint(pointer);
        if (gesture == Gesture::Pan) {
            imageOrigin += pointer - previousPoint;
            previousPoint = pointer;
            fitOnResize = false;
        } else if (gesture == Gesture::Paint) {
            stroke(where);
        } else if (gesture == Gesture::EditShape) {
            updateShape(where);
        } else if (gesture == Gesture::Pen) {
            knots.back().tangent = where - gestureStart;
        }
    }

    void Editor::mouseUp(const SDL_MouseButtonEvent& event) {
        if (gesture == Gesture::None)
            return;
        if (gesture != Gesture::Pan && event.button != SDL_BUTTON_LEFT)
            return;

        pointer = { static_cast<float>(event.x), static_cast<float>(event.y) };
        const auto where = imagePoint(pointer);
        const auto finished = gesture;
        if (finished == Gesture::Paint)
            stroke(where);
        gesture = Gesture::None;
        SDL_CaptureMouse(SDL_FALSE);
        if (finished == Gesture::Paint && paintPixels) {
            commitLayer(pixelDraft.runs());
            pixelDraft = {};
        } else if (finished == Gesture::CreateShape && (where - gestureStart).length() * zoom > 2) {
            const auto low = Vec2 { std::min(where.x, gestureStart.x), std::min(where.y, gestureStart.y) };
            const auto size = Vec2 { std::abs(where.x - gestureStart.x), std::abs(where.y - gestureStart.y) };
            auto created = tool == Tool::Circle
                ? CollisionShape { CollisionCircle { gestureStart, std::max(0.25f, size.length()) } }
                : CollisionShape { CollisionRect { low, std::max(0.25f, size.x), std::max(0.25f, size.y) } };
            if (layer == 0) {
                commitLayer(simpleShape(created));
                selected = 0;
            } else {
                auto list = shapes(activeLayer(layer));
                selected = list.size();
                list.push_back(std::move(created));
                commitLayer(CompoundCollisionShapes { std::move(list) });
            }
            tool = Tool::Select;
        } else if (finished == Gesture::EditShape && (where - gestureStart).length() * zoom > 0.5f) {
            updateShape(where);
            commitLayer(std::move(draftLayer));
        }
        originalLayer.reset();
        draftLayer.reset();
        selectedHandle.reset();
        selectedCorner.reset();
        overlaysDirty = true;
    }

    void Editor::wheel(const SDL_MouseWheelEvent& event) {
        int dx = event.x, dy = event.y;
        if (event.direction == SDL_MOUSEWHEEL_FLIPPED) {
            dx = -dx;
            dy = -dy;
        }
        int x, y;
        SDL_GetMouseState(&x, &y);
        const Layout layout { window };
        if (dialog != Dialog::None) {
            const int maximum = std::max(0, static_cast<int>(entries.size()) - 8);
            firstEntry = std::clamp(static_cast<int>(firstEntry) - dy, 0, maximum);
        } else if (contains(layout.frames, x, y)) {
            scrollFrames(dx ? dx : -dy);
        } else if (contains(layout.canvas, x, y) && !sprite.empty() && gesture == Gesture::None) {
            zoomAt({ static_cast<float>(x), static_cast<float>(y) }, std::pow(1.22f, dy));
        }
    }

    void Editor::startPaint(Vec2 where) {
        gesture = Gesture::Paint;
        if (paintPixels) {
            const auto size = frameSize();
            const auto* mask = pixelMask(activeLayer(3));
            if (mask && mask->width == size.x && mask->height == size.y)
                pixelDraft = Mask { *mask };
            else
                pixelDraft = Mask { size.x, size.y };
            showSelection = false;
        } else {
            showSelection = true;
        }
        stroke(where);
    }

    void Editor::stroke(Vec2 where) {
        auto& mask = paintPixels ? pixelDraft : selection();
        const auto snap = [&](Vec2 point) {
            return brushSize == 1 ? Vec2 { std::floor(point.x) + 0.5f, std::floor(point.y) + 0.5f }
                                  : point;
        };
        mask.stroke(snap(previousPoint), snap(where), brushSize * 0.5f, tool == Tool::Brush);
        previousPoint = where;
        overlaysDirty = true;
    }

    void Editor::pick(Vec2 where) {
        const auto& data = activeLayer(layer);
        const auto list = shapes(data);
        const auto* vector = data ? std::get_if<VectorCollisionPaths>(&*data) : nullptr;
        const auto count = vector ? vector->paths.size() : list.size();
        const auto tolerance = 7.0f / zoom;

        selectedHandle.reset();
        selectedCorner.reset();
        if (vector && selected && *selected < count) {
            const auto resizeHandles = corners(bounds(vector->paths[*selected]), 13.0f / zoom);
            for (std::size_t i = 0; i < resizeHandles.size(); ++i) {
                if ((where - resizeHandles[i]).length() <= tolerance) {
                    selectedCorner = i;
                    break;
                }
            }
        }
        if (!selectedCorner && selected && *selected < count) {
            const auto handlesToCheck = vector ? handles(vector->paths[*selected]) : handles(list[*selected]);
            for (std::size_t i = 0; i < handlesToCheck.size(); ++i) {
                if ((where - handlesToCheck[i]).length() <= tolerance) {
                    selectedHandle = i;
                    break;
                }
            }
        }

        if (!selectedHandle && !selectedCorner) {
            selected.reset();
            std::optional<std::size_t> inside;
            float best = tolerance;
            for (std::size_t j = count; j > 0; --j) {
                const auto i = j - 1;
                const auto points = vector ? outline(vector->paths[i]) : outline(list[i]);
                for (std::size_t edge = 1; edge < points.size(); ++edge) {
                    const auto distance = segmentDistance(where, points[edge - 1], points[edge]);
                    if (distance < best) {
                        best = distance;
                        selected = i;
                    }
                }
                if (!inside && insideOutline(where, points))
                    inside = i;
            }
            if (!selected)
                selected = inside;
        }

        if (selected) {
            originalLayer = data;
            draftLayer = data;
            gesture = Gesture::EditShape;
        }
    }

    void Editor::updateShape(Vec2 where) {
        draftLayer = originalLayer;
        const auto delta = where - gestureStart;
        if (auto* vector = std::get_if<VectorCollisionPaths>(&*draftLayer)) {
            auto& path = vector->paths[*selected];
            if (selectedCorner)
                resize(path, *selectedCorner, delta);
            else if (selectedHandle)
                drag(path, *selectedHandle, where);
            else
                move(path, delta);
            vector->mesh.reset();
        } else {
            auto list = shapes(draftLayer);
            if (selectedHandle)
                drag(list[*selected], *selectedHandle, where);
            else
                move(list[*selected], delta);
            draftLayer = layer == 0 ? simpleShape(list.front())
                                    : Layer { CompoundCollisionShapes { std::move(list) } };
        }
    }

    void Editor::finishPath() {
        if (knots.size() < 3) {
            status = "Add at least three anchors to close a path";
            return;
        }
        Path path { { Op::MoveTo, knots.front().point, {}, {} } };
        for (std::size_t i = 0; i < knots.size(); ++i) {
            const auto& from = knots[i];
            const auto& to = knots[(i + 1) % knots.size()];
            if (from.tangent.length() > 0 || to.tangent.length() > 0) {
                path.push_back({ Op::CubicTo, to.point, from.point + from.tangent,
                    to.point - to.tangent });
            } else if (i + 1 < knots.size()) {
                path.push_back({ Op::LineTo, to.point, {}, {} });
            }
        }
        path.push_back({ Op::Close, {}, {}, {} });
        const auto& data = activeLayer(2);
        const auto* existing = data ? std::get_if<VectorCollisionPaths>(&*data) : nullptr;
        VectorCollisionPaths vector;
        if (existing)
            vector.paths = existing->paths;
        selected = vector.paths.size();
        vector.paths.push_back(std::move(path));
        commitLayer(std::move(vector));
        knots.clear();
        tool = Tool::Select;
        gesture = Gesture::None;
        SDL_CaptureMouse(SDL_FALSE);
        status = "Path added";
    }

    void Editor::setBrushSize(int size) {
        brushSize = std::clamp(size, 1, 256);
    }

    void Editor::fit() {
        const auto canvas = Layout { window }.canvas;
        const auto size = frameSize();
        zoom = std::clamp(std::min((canvas.w - 76.0f) / size.x, (canvas.h - 88.0f) / size.y),
            0.002f, 72.0f);
        if (zoom > 1.0f)
            zoom = std::floor(zoom);
        imageOrigin = { canvas.x + (canvas.w - size.x * zoom) / 2,
            canvas.y + (canvas.h - size.y * zoom) / 2 + 9 };
        fitOnResize = true;
    }

    void Editor::zoomAt(Vec2 at, float factor) {
        const auto focus = imagePoint(at);
        zoom = std::clamp(zoom * factor, 0.002f, 128.0f);
        imageOrigin = at - focus * zoom;
        fitOnResize = false;
    }

    Vec2 Editor::canvasPoint(Vec2 point) const {
        return imageOrigin + point * zoom;
    }

    Vec2 Editor::imagePoint(Vec2 point) const {
        return (point - imageOrigin) * (1.0f / zoom);
    }

    void Editor::openDialog(Dialog mode, const fs::path& suggested) {
        resetGesture();
        dialog = mode;
        confirmed = false;
        if (mode == Dialog::Quit)
            return;
        browse(suggested.has_parent_path() ? suggested.parent_path() :
            !masksPath.empty() && masksPath.has_parent_path() ? masksPath.parent_path() :
            fs::current_path());
        pathText = suggested.empty() ? mode == Dialog::SaveAs ? "collisions.json" : ""
                                     : fs::absolute(suggested).u8string();
        selectPath = !pathText.empty();
        SDL_StartTextInput();
    }

    void Editor::browse(const fs::path& path) {
        const auto next = fs::absolute(path).lexically_normal();
        std::vector<BrowseEntry> found;
        for (const auto& entry : fs::directory_iterator(next, fs::directory_options::skip_permission_denied)) {
            const auto name = entry.path().filename().u8string();
            if (name.empty() || name.front() == '.')
                continue;
            if (entry.is_directory()) {
                found.push_back({ entry.path(), true });
            } else if (entry.is_regular_file() && (entry.path().extension() == ".json" ||
                (dialog == Dialog::Artwork && isImage(entry.path())))) {
                found.push_back({ entry.path(), false });
            }
        }
        std::sort(found.begin(), found.end(), [](const BrowseEntry& a, const BrowseEntry& b) {
            return a.directory == b.directory ? a.path < b.path : a.directory;
        });
        directory = next;
        entries = std::move(found);
        firstEntry = 0;
        confirmed = false;
    }

    void Editor::closeDialog() {
        dialog = Dialog::None;
        SDL_StopTextInput();
    }

    void Editor::submitDialog() {
        if (dialog == Dialog::Quit) {
            running = false;
            return;
        }
        const auto path = pathText.empty() ? directory : directory / fs::u8path(pathText);
        if (dialog == Dialog::Artwork) {
            openArtwork({ path });
        } else if (dialog == Dialog::Masks) {
            if (dirty && !confirmed) {
                confirmed = true;
                status = "Open again to discard unsaved edits";
                return;
            }
            openMasks(path);
        } else if (dialog == Dialog::SaveAs) {
            auto destination = path;
            if (pathText.empty() || fs::is_directory(destination))
                destination /= "collisions.json";
            if (destination.extension().empty())
                destination.replace_extension(".json");
            if (destination.extension() != ".json")
                throw std::invalid_argument { "Choose a .json filename for the collision masks" };
            if (fs::exists(destination) && !confirmed) {
                confirmed = true;
                status = "Save again to replace " + destination.filename().u8string();
                return;
            }
            save(destination);
        }
        closeDialog();
    }

    void Editor::typePath(std::string_view input) {
        if (selectPath)
            pathText.clear();
        pathText.append(input);
        selectPath = confirmed = false;
    }

    void Editor::save(const fs::path& destination) {
        validateArtwork(document);
        document.save(destination);
        masksPath = destination;
        dirty = false;
        status = "Saved " + destination.filename().u8string();
    }

    void Editor::loadDroppedPaths() {
        auto paths = std::move(droppedPaths);
        droppedPaths.clear();
        std::vector<fs::path> sources;
        std::optional<fs::path> masks;
        for (const auto& path : paths) {
            if (path.extension() == ".json" && !fs::is_directory(path) && !atlasManifest(path)) {
                if (masks)
                    throw std::invalid_argument { "Open one collision JSON file at a time" };
                masks = path;
            } else {
                sources.push_back(path);
            }
        }
        if (!sources.empty())
            openArtwork(sources);
        if (masks) {
            if (dirty)
                openDialog(Dialog::Masks, *masks);
            else
                openMasks(*masks);
        }
    }

    void Editor::requestQuit() {
        if (dirty)
            openDialog(Dialog::Quit);
        else
            running = false;
    }

}
