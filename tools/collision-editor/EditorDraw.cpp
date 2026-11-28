#include "Editor.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace collision_editor {
    namespace {

        using namespace kit2d;
        constexpr std::array<const char*, 4> layerLabels { "Simple", "Compound", "Bezier", "Pixels" };
        constexpr std::array<SDL_Color, 4> layerColors { { { 255, 193, 117, 255 },
            { 103, 222, 176, 255 }, { 137, 180, 255, 255 }, { 212, 150, 250, 255 } } };
        constexpr SDL_Color selectionColor { 245, 203, 110, 104 };
        constexpr SDL_Color pixelColor { 207, 108, 243, 125 };

        SDL_FRect fitImage(const Mask& image, SDL_Rect area) {
            const float scale = std::min(static_cast<float>(area.w) / image.width,
                static_cast<float>(area.h) / image.height);
            const float width = image.width * scale, height = image.height * scale;
            return { area.x + (area.w - width) / 2, area.y + (area.h - height) / 2, width, height };
        }

        const char* layerState(const Profile& profile, CollisionFrameId frame, std::size_t index) {
            const auto& own = profile.own(frame, index);
            if (own) {
                if (std::holds_alternative<std::monostate>(*own))
                    return "Off";
                return frame ? "Override" : "Shared";
            }
            if (frame && profile.shared[index])
                return "Inherit";
            return "Empty";
        }

    }

    void Editor::draw() {
        const Layout layout { window };
        ui.begin();
        ui.fill(layout.header, Ui::panel);
        ui.fill({ 0, layout.header.h - 1, layout.header.w, 1 }, Ui::border);
        ui.text(19, 21, "Collision Editor", Ui::textColor, -1, 2);
        ui.button({ 213, 13, 119, 32 }, "Open source", [this] { openDialog(Dialog::Artwork); });
        ui.button({ 340, 13, 116, 32 }, "Open masks", [this] { openDialog(Dialog::Masks); });
        const bool canSave = !sprite.empty() || !masksPath.empty();
        ui.button({ 476, 13, 62, 32 }, "Save", [this] {
            if (masksPath.empty())
                openDialog(Dialog::SaveAs);
            else
                save(masksPath);
        }, false, canSave);
        ui.button({ 546, 13, 85, 32 }, "Save as", [this] {
            openDialog(Dialog::SaveAs, masksPath);
        }, false, canSave);

        const auto filename = masksPath.empty() ? "Untitled masks" : masksPath.filename().u8string();
        ui.text(651, 24, filename + (dirty ? " *" : ""), Ui::muted, layout.header.w - 667);
        drawCanvas(layout.canvas);
        drawTools(layout.tools);
        drawInspector(layout.inspector);
        drawFrameStrip(layout);
        ui.fill(layout.footer, Ui::background);
        ui.fill({ 0, layout.footer.y, layout.footer.w, 1 }, Ui::border);
        const std::string hint = sprite.empty() ? "Open an image, folder, atlas, or collision JSON"
                                              : "Wheel to zoom   Middle-drag to pan";
        ui.text(16, layout.footer.y + 9, status.empty() ? hint : status, Ui::muted,
            layout.footer.w - 32);

        if (dialog != Dialog::None)
            drawDialog(layout);
        SDL_RenderPresent(renderer);
    }

    void Editor::drawTools(const SDL_Rect& area) {
        ui.fill(area, Ui::panel);
        ui.fill({ area.x + area.w - 1, area.y, 1, area.h }, Ui::border);
        const int x = area.x + 14, y = area.y + 14;
        ui.text(x, y, "Tools", Ui::textColor, -1, 1.8f);
        constexpr std::array toolLabels { "Select", "Brush", "Erase", "Rect", "Circle", "Pen" };
        for (std::size_t i = 0; i < toolLabels.size(); ++i) {
            const auto candidate = static_cast<Tool>(i);
            ui.button({ x + static_cast<int>(i % 2) * 77, y + 25 + static_cast<int>(i / 2) * 35,
                72, 30 }, toolLabels[i], [this, candidate] { switchTool(candidate); },
                tool == candidate, canUseTool(candidate));
        }

        ui.text(x, y + 144, "Brush size", Ui::muted);
        ui.button({ x, y + 163, 32, 28 }, "-", [this] { setBrushSize(brushSize - 1); });
        ui.button({ x + 117, y + 163, 32, 28 }, "+", [this] { setBrushSize(brushSize + 1); });
        ui.text(x + 41, y + 172, std::to_string(brushSize) + " px");
        ui.text(x, y + 210, "Brush target", Ui::muted);
        ui.button({ x, y + 228, 72, 28 }, "Region", [this] {
            switchTool(Tool::Brush);
            paintPixels = false;
            showSelection = true;
        }, !paintPixels);
        ui.button({ x + 77, y + 228, 72, 28 }, "Pixels", [this] {
            switchTool(Tool::Brush);
            paintPixels = true;
            showSelection = false;
        }, paintPixels, layer == 3);

        const int note = y + 277;
        switch (tool) {
        case Tool::Select:
            ui.text(x, note, "Drag a shape or", Ui::muted);
            ui.text(x, note + 16, "its handles.", Ui::muted);
            break;
        case Tool::Brush: case Tool::Erase:
            ui.text(x, note, paintPixels ? "Paint collision" : "Paint a region", Ui::muted);
            ui.text(x, note + 16, paintPixels ? "pixels directly." : "to trace.", Ui::muted);
            break;
        case Tool::Rectangle: case Tool::Circle:
            ui.text(x, note, tool == Tool::Circle ? "Drag from center." : "Drag from corner.",
                Ui::muted);
            break;
        case Tool::Pen:
            ui.text(x, note, "Click for anchors.", Ui::muted);
            ui.text(x, note + 16, "Drag to curve.", Ui::muted);
            ui.text(x, note + 32, "Enter to close.", Ui::muted);
            break;
        }

        ui.button({ x, area.y + area.h - 79, 149, 28 }, "Delete shape",
            [this] { deleteShape(); }, false, selected.has_value());
        ui.button({ x, area.y + area.h - 43, 72, 28 }, "Undo", [this] { applyHistory(false); },
            false, !undo.empty());
        ui.button({ x + 77, area.y + area.h - 43, 72, 28 }, "Redo", [this] { applyHistory(true); },
            false, !redo.empty());
    }

    void Editor::drawInspector(const SDL_Rect& area) {
        ui.fill(area, Ui::panel);
        ui.fill({ area.x, area.y, 1, area.h }, Ui::border);
        const int x = area.x + 14, y = area.y + 14, width = area.w - 28;
        ui.text(x, y, "Edit scope", Ui::textColor, -1, 1.8f);
        ui.button({ x, y + 21, 106, 30 }, "All frames", [this] { switchScope(true); }, shared);
        ui.button({ x + 109, y + 21, width - 109, 30 }, "This frame",
            [this] { switchScope(false); }, !shared, frameId().has_value());

        ui.text(x, y + 64, "Collision layers", Ui::textColor, -1, 1.8f);
        const auto& profile = document.profile(sprite);
        for (std::size_t i = 0; i < layerLabels.size(); ++i) {
            const int row = y + 83 + static_cast<int>(i) * 35;
            const SDL_Rect box { x, row, width, 30 };
            ui.button(box, "", [this, i] { switchLayer(i); }, layer == i);
            ui.fill({ x + 8, row + 10, 8, 10 }, layerColors[i]);
            ui.text(x + 24, row + 10, std::to_string(i + 1) + " " + layerLabels[i]);
            ui.text(x + width - 84, row + 10, layerState(profile, scope(), i), Ui::muted);
        }

        const bool hasSprite = !sprite.empty();
        ui.button({ x, y + 230, 102, 27 }, "Inherit", [this] { setLayerState(std::nullopt); },
            false, !shared && profile.own(scope(), layer).has_value());
        ui.button({ x + 109, y + 230, width - 109, 27 }, "Disable", [this] {
            setLayerState(CollisionLayerData {});
        }, false, hasSprite);
        ui.button({ x, y + 264, width, 27 }, "Show all layers",
            [this] { showAll = !showAll; }, showAll);

        ui.fill({ x, y + 301, width, 1 }, Ui::border);
        ui.text(x, y + 313, "Generate from selection", Ui::muted, width);
        ui.button({ x, y + 332, 102, 27 }, "Fit rect", [this] { fitCircle = false; }, !fitCircle);
        ui.button({ x + 109, y + 332, width - 109, 27 }, "Fit circle",
            [this] { fitCircle = true; }, fitCircle);
        ui.button({ x, y + 366, 119, 27 }, frame() ? "Select alpha" : "Select all",
            [this] { selectAlpha(); }, false, hasSprite);
        ui.button({ x + 126, y + 366, width - 126, 27 }, "Clear",
            [this] { clearSelection(); }, false, findSelection() != nullptr);
        ui.button({ x, y + 401, width, 36 }, "Generate 4 layers",
            [this] { generateLayers(); }, true, hasSprite);
    }

    void Editor::drawFrameStrip(const Layout& layout) {
        const auto area = layout.frames;
        ui.fill(area, Ui::panel);
        ui.fill({ 0, area.y, area.w, 1 }, Ui::border);
        ui.text(16, area.y + 15, "Sprite", Ui::muted);
        ui.button({ 75, area.y + 7, 30, 27 }, "<", [this] { changeSprite(-1); },
            false, sprites.size() > 1);
        ui.text(117, area.y + 15, sprite.empty() ? "No sprite loaded" : sprite, Ui::textColor, 240);
        ui.button({ 372, area.y + 7, 30, 27 }, ">", [this] { changeSprite(1); },
            false, sprites.size() > 1);

        const auto size = frames.size();
        const auto visible = visibleFrameCount(layout);
        const auto end = std::min(size, firstFrame + visible);
        if (size > 0) {
            const auto count = std::to_string(firstFrame + 1) + "-" + std::to_string(end) +
                " of " + std::to_string(size) + " frames";
            ui.text(area.w - 285, area.y + 15, count, Ui::muted, 189);
        }
        ui.button({ area.w - 80, area.y + 7, 29, 27 }, "<", [this] { scrollFrames(-1); },
            false, firstFrame > 0);
        ui.button({ area.w - 45, area.y + 7, 29, 27 }, ">", [this] { scrollFrames(1); },
            false, end < size);

        const auto images = artwork.find(sprite);
        for (std::size_t i = firstFrame; i < end; ++i) {
            const int x = 16 + static_cast<int>(i - firstFrame) * 96;
            const int y = area.y + 43;
            const SDL_Rect card { x, y, 86, 81 };
            ui.fill(card, i == frameIndex ? SDL_Color { 44, 65, 92, 255 } : Ui::background);
            ui.borderBox(card, i == frameIndex ? Ui::accent : Ui::border);
            const SDL_Rect thumb { x + 5, y + 5, 76, 52 };
            ui.fill(thumb, { 49, 56, 66, 255 });
            if (images != artwork.end()) {
                const auto& list = images->second;
                const auto image = std::lower_bound(list.begin(), list.end(), frames[i],
                    [](const Frame& entry, auto id) { return entry.id < id; });
                if (image != list.end() && image->id == frames[i]) {
                    const auto box = fitImage(image->alpha, thumb);
                    SDL_RenderTexture(renderer, image->texture.get(), nullptr, &box);
                }
            }
            const auto id = frames[i];
            const auto label = id ? "Frame " + std::to_string(*id) : "Still";
            ui.text(x + 7, y + 63, label, i == frameIndex ? Ui::accent : Ui::muted, 73, 1.25f);
            if (id && document.profile(sprite).frames.count(*id))
                ui.fill({ x + 71, y + 10, 5, 5 }, Ui::accent);
            ui.hotZone(card, [this, i] { chooseFrame(i); });
        }
    }

    void Editor::drawCanvas(const SDL_Rect& area) {
        ui.fill(area, { 24, 28, 34, 255 });
        if (sprite.empty()) {
            const int x = area.x + 32, y = area.y + area.h / 2 - 26;
            ui.text(x, y, "Open sprite frames", Ui::textColor, area.w - 64, 2);
            ui.text(x, y + 28, "Drop images, a folder, or atlas.json here.", Ui::muted, area.w - 64);
            ui.text(x, y + 47, "Open masks to edit an existing JSON file.", Ui::muted, area.w - 64);
            return;
        }

        if (overlaysDirty) {
            try {
                updateOverlays();
            } catch (const std::exception& error) {
                pixelOverlay.reset();
                selectionOverlay.reset();
                overlaysDirty = false;
                status = error.what();
            }
        }

        SDL_SetRenderClipRect(renderer, &area);
        const auto size = frameSize();
        const SDL_FRect image { imageOrigin.x, imageOrigin.y, size.x * zoom, size.y * zoom };
        const int left = static_cast<int>(std::clamp(std::floor(image.x), static_cast<float>(area.x),
            static_cast<float>(area.x + area.w)));
        const int right = static_cast<int>(std::clamp(std::ceil(image.x + image.w),
            static_cast<float>(area.x), static_cast<float>(area.x + area.w)));
        const int top = static_cast<int>(std::clamp(std::floor(image.y), static_cast<float>(area.y),
            static_cast<float>(area.y + area.h)));
        const int bottom = static_cast<int>(std::clamp(std::ceil(image.y + image.h),
            static_cast<float>(area.y), static_cast<float>(area.y + area.h)));
        constexpr int checker = 14;
        ui.fill({ left, top, right - left, bottom - top }, { 53, 60, 70, 255 });
        for (int y = top; y < bottom; y += checker) {
            for (int x = left + ((y - top) / checker % 2) * checker; x < right; x += checker * 2)
                ui.fill({ x, y, std::min(checker, right - x), std::min(checker, bottom - y) },
                    { 69, 77, 88, 255 });
        }
        if (const auto* source = frame())
            SDL_RenderTexture(renderer, source->texture.get(), nullptr, &image);
        if (pixelOverlay && (showAll || layer == 3))
            SDL_RenderTexture(renderer, pixelOverlay.get(), nullptr, &image);
        if (selectionOverlay && showSelection)
            SDL_RenderTexture(renderer, selectionOverlay.get(), nullptr, &image);

        for (std::size_t i = 0; i < 3; ++i) {
            if (i != layer && showAll)
                drawLayer(displayLayer(i), i);
        }
        if (layer != 3)
            drawLayer(displayLayer(layer), layer);

        if (gesture == Gesture::CreateShape) {
            const auto end = imagePoint(pointer);
            const auto low = Vec2 { std::min(end.x, gestureStart.x), std::min(end.y, gestureStart.y) };
            const auto radius = (end - gestureStart).length();
            const auto preview = tool == Tool::Circle ? CollisionShape { CollisionCircle { gestureStart, radius } }
                : CollisionShape { CollisionRect { low, std::abs(end.x - gestureStart.x),
                    std::abs(end.y - gestureStart.y) } };
            drawLineStrip(outline(preview), layerColors[layer]);
        }
        if (!knots.empty()) {
            // Show the same cubic segments that the Pen tool will save.
            using Op = CollisionPathCommand::Op;
            Path path { { Op::MoveTo, knots.front().point, {}, {} } };
            for (std::size_t i = 1; i < knots.size(); ++i) {
                const auto& a = knots[i - 1];
                const auto& b = knots[i];
                path.push_back({ Op::CubicTo, b.point, a.point + a.tangent, b.point - b.tangent });
            }
            drawLineStrip(outline(path), layerColors[2]);
            for (const auto& knot : knots) {
                ui.line(canvasPoint(knot.point - knot.tangent), canvasPoint(knot.point + knot.tangent),
                    Ui::muted);
                drawHandles({ knot.point }, layerColors[2]);
            }
        }
        if ((tool == Tool::Brush || tool == Tool::Erase) && pointer.x >= area.x &&
            pointer.x < area.x + area.w && pointer.y >= area.y && pointer.y < area.y + area.h &&
            gesture != Gesture::Pan && dialog == Dialog::None) {
            const float radius = brushSize * zoom * 0.5f;
            drawLineStrip(outline(CollisionCircle { imagePoint(pointer), radius / zoom }),
                paintPixels ? layerColors[3] : layerColors[0]);
        }

        SDL_SetRenderClipRect(renderer, nullptr);
        ui.button({ area.x + 14, area.y + 12, 49, 28 }, "Fit", [this] { fit(); });
        const auto imageLabel = std::to_string(size.x) + " x " + std::to_string(size.y) +
            " px   " + std::to_string(static_cast<int>(zoom * 100)) + "%" +
            (frame() ? "" : "   Mask preview");
        ui.fill({ area.x + 73, area.y + 12, std::min(area.w - 87,
            static_cast<int>(imageLabel.size()) * 9 + 14), 28 }, Ui::background);
        ui.text(area.x + 80, area.y + 21, imageLabel, Ui::muted, area.w - 96);
    }

    void Editor::drawLineStrip(const std::vector<Vec2>& points, SDL_Color color) {
        for (std::size_t i = 1; i < points.size(); ++i)
            ui.line(canvasPoint(points[i - 1]), canvasPoint(points[i]), color);
    }

    void Editor::drawLayer(const Layer& data, std::size_t index) {
        if (!data)
            return;
        auto color = layerColors[index];
        if (index != layer)
            color.a = 158;
        if (const auto* vector = std::get_if<VectorCollisionPaths>(&*data)) {
            drawPaths(*vector, color);
            return;
        }
        const auto list = shapes(data);
        for (std::size_t i = 0; i < list.size(); ++i) {
            drawLineStrip(outline(list[i]), color);
            if (index == layer && selected == i)
                drawHandles(handles(list[i]), color);
        }
    }

    void Editor::drawHandles(const std::vector<Vec2>& points, SDL_Color color) {
        for (const auto point : points) {
            const auto center = canvasPoint(point);
            ui.fillFloat({ center.x - 4, center.y - 4, 8, 8 }, Ui::background);
            ui.fillFloat({ center.x - 2.5f, center.y - 2.5f, 5, 5 }, color);
        }
    }

    void Editor::drawPaths(const VectorCollisionPaths& paths, SDL_Color color) {
        using Op = CollisionPathCommand::Op;
        for (std::size_t i = 0; i < paths.paths.size(); ++i) {
            const auto& path = paths.paths[i];
            drawLineStrip(outline(path), color);
            if (layer != 2 || selected != i)
                continue;
            auto previous = path.front().to;
            for (const auto& command : path) {
                if (command.op == Op::QuadraticTo || command.op == Op::CubicTo) {
                    ui.line(canvasPoint(previous), canvasPoint(command.control), Ui::muted);
                    const auto target = command.op == Op::CubicTo ? command.control2 : command.control;
                    ui.line(canvasPoint(command.to), canvasPoint(target), Ui::muted);
                }
                previous = command.to;
            }
            drawHandles(handles(path), color);
            const auto resizeHandles = corners(bounds(path), 13.0f / zoom);
            for (std::size_t corner = 0; corner < resizeHandles.size(); ++corner) {
                const auto a = canvasPoint(resizeHandles[corner]);
                const auto b = canvasPoint(resizeHandles[(corner + 1) % resizeHandles.size()]);
                ui.line(a, b, { color.r, color.g, color.b, 96 });
                ui.fillFloat({ a.x - 4, a.y - 4, 8, 8 }, color);
                ui.fillFloat({ a.x - 2, a.y - 2, 4, 4 }, Ui::background);
            }
        }
    }

    void Editor::updateOverlays() {
        overlaysDirty = false;
        pixelOverlay.reset();
        selectionOverlay.reset();
        if (const auto* mask = findSelection(); mask && showSelection)
            uploadOverlay(selectionOverlay, *mask, selectionColor);

        if (gesture == Gesture::Paint && paintPixels) {
            uploadOverlay(pixelOverlay, pixelDraft, pixelColor);
        } else if (const auto& data = activeLayer(3); data) {
            if (const auto* pixels = std::get_if<PixelCollisionMask>(&*data)) {
                const auto size = frameSize();
                if (pixels->width == size.x && pixels->height == size.y)
                    uploadOverlay(pixelOverlay, Mask { *pixels }, pixelColor);
            }
        }
    }

    void Editor::uploadOverlay(Texture& texture, const Mask& mask, SDL_Color color) {
        texture.reset(SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
            mask.width, mask.height));
        if (!texture)
            throw std::runtime_error { SDL_GetError() };
        SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND);
        void* data;
        int pitch;
        if (!SDL_LockTexture(texture.get(), nullptr, &data, &pitch))
            throw std::runtime_error { SDL_GetError() };
        auto* bytes = static_cast<std::uint8_t*>(data);
        for (int y = 0; y < mask.height; ++y) {
            auto* row = bytes + y * pitch;
            for (int x = 0; x < mask.width; ++x) {
                *row++ = color.r;
                *row++ = color.g;
                *row++ = color.b;
                *row++ = mask.get(x, y) ? color.a : 0;
            }
        }
        SDL_UnlockTexture(texture.get());
    }

    void Editor::drawDialog(const Layout& layout) {
        ui.clearActions();
        const int width = std::min(layout.header.w - 44, 748);
        const int height = dialog == Dialog::Quit ? 160 : 440;
        const SDL_Rect box { (layout.header.w - width) / 2, (layout.footer.y - height) / 2, width,
            height };
        const int x = box.x + 19, y = box.y + 18;
        ui.fill({ 0, 0, layout.header.w, layout.footer.y + layout.footer.h }, { 8, 10, 13, 180 });
        ui.fill(box, Ui::panel);
        ui.borderBox(box, Ui::border);

        if (dialog == Dialog::Quit) {
            ui.text(x, y, "Discard unsaved mask edits?", Ui::textColor, width - 38, 2);
            ui.button({ x + width - 337, y + 70, 135, 31 }, "Keep editing",
                [this] { closeDialog(); });
            ui.button({ x + width - 193, y + 70, 155, 31 }, "Discard edits",
                [this] { submitDialog(); }, true);
            return;
        }

        const auto title = dialog == Dialog::Artwork ? "Open sprite source"
            : dialog == Dialog::Masks ? "Open collision masks" : "Save collision masks";
        ui.text(x, y, title, Ui::textColor, width - 38, 2);
        ui.button({ x, y + 30, 48, 26 }, "Up", [this] {
            browse(directory.parent_path());
            pathText.clear();
            selectPath = false;
        }, false, directory.has_parent_path() && directory != directory.parent_path());
        ui.text(x + 60, y + 39, directory.u8string(), Ui::muted, width - 103);

        const int listing = y + 67;
        ui.fill({ x, listing, width - 38, 224 }, Ui::background);
        for (std::size_t i = firstEntry; i < entries.size() && i < firstEntry + 8; ++i) {
            const auto& entry = entries[i];
            const int row = listing + static_cast<int>(i - firstEntry) * 28;
            const SDL_Rect item { x, row, width - 38, 28 };
            if (i % 2 == 0)
                ui.fill(item, { 28, 33, 40, 255 });
            if (entry.directory)
                ui.text(x + 9, row + 9, "DIR", Ui::accent);
            ui.text(x + 49, row + 9, entry.path.filename().u8string(), Ui::textColor, width - 107);
            ui.hotZone(item, [this, i] {
                const auto entry = entries[i];
                if (entry.directory) {
                    browse(entry.path);
                    if (dialog != Dialog::SaveAs)
                        pathText.clear();
                } else {
                    pathText = entry.path.u8string();
                    selectPath = true;
                    confirmed = false;
                }
            });
        }
        if (entries.size() > 8) {
            const int bar = (224 * 8) / static_cast<int>(entries.size());
            const int offset = (224 - bar) * static_cast<int>(firstEntry) /
                static_cast<int>(entries.size() - 8);
            ui.fill({ box.x + width - 23, listing + offset, 3, bar }, Ui::muted);
        }
        const SDL_Rect field { x, y + 303, width - 38, 31 };
        ui.fill(field, selectPath ? SDL_Color { 44, 67, 98, 255 } : Ui::background);
        ui.borderBox(field, Ui::accent);
        SDL_SetTextInputArea(window, &field, 0);
        ui.hotZone(field, [this] { selectPath = true; });
        const auto capacity = static_cast<std::size_t>((field.w - 20) / 9);
        const auto visible = pathText.size() > capacity
            ? "..." + pathText.substr(pathText.size() - capacity + 3) : pathText;
        ui.text(x + 9, field.y + 10, pathText.empty() ? "Type or paste a path" : visible,
            pathText.empty() ? Ui::muted : Ui::textColor, field.w - 17);
        ui.text(x, y + 343, status, Ui::muted, width - 38);

        if (dialog == Dialog::Artwork) {
            ui.button({ x, y + 367, 147, 33 }, "Open folder", [this] {
                openArtwork({ directory });
                closeDialog();
            });
        }
        ui.button({ x + width - 245, y + 367, 83, 33 }, "Cancel", [this] { closeDialog(); });
        const auto action = dialog == Dialog::SaveAs ? confirmed ? "Replace" : "Save"
                                                   : confirmed ? "Open anyway" : "Open";
        ui.button({ x + width - 154, y + 367, 116, 33 }, action,
            [this] { submitDialog(); }, true);
    }

}
