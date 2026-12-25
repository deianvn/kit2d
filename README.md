# kit2d

Kit2D is a C++17 library for 2D games. It provides window and input handling, sprite batching, audio, collision masks, and a small Stage/Actor scene API.

## Run the Bricks example

From a Kit2D checkout, use CMake 3.24 or newer and a C++17 compiler. The first bundled build downloads the pinned SDL3 and SDL3_image releases.

```sh
cmake -S . -B build -DKIT2D_USE_BUNDLED_SDL3=ON
cmake --build build --parallel --config Release
ctest --test-dir build -C Release --output-on-failure
./build/bricks
```

With a multi-configuration generator the executable is under `build/Release/`. Bricks locates its assets relative to the executable. The portable game entry point is in [Bricks.cpp](example/Bricks.cpp), and its Stage is in [BricksStage.cpp](example/BricksStage.cpp).

## Use Kit2D in a project

Add the checkout with `add_subdirectory(path/to/kit2d)`, or install the desktop SDK with `cmake --install build --prefix /path/to/sdk` and configure your project with `-DCMAKE_PREFIX_PATH=/path/to/sdk`. For an installed SDK, a minimal game target looks like this.

```cmake
cmake_minimum_required(VERSION 3.24)
project(my_game LANGUAGES CXX)
find_package(Kit2D 0.8 CONFIG REQUIRED)
kit2d_add_game(my-game ASSETS assets SOURCES main.cpp)
```

Implement `int kit2d::gameMain(int, char**)` in `main.cpp`. If you provide your own entry point, link the narrowest target you need with `target_link_libraries(my-game PRIVATE Kit2D::scene)`. The SDK exposes `Kit2D::core`, `Kit2D::sprite`, and `Kit2D::scene`. SDL builds also include `Kit2D::game-runtime`, which supplies the native entry point. The external backend requires a platform implementation from the application. A complete consumer, including its assets, is in [tests/consumer](tests/consumer).

### Application-owned loops

The host-loop API and shared bitmap font require 0.7.1. Rebuild applications
and external backends against the matching headers, as the input and graphics
interfaces have changed.

Use `Window::pollEvents()` once per frame **instead of** `Window::loop()` if the
application controls timing. It also updates `getInput()`. The returned
`EventFrame` keeps press/release edges in `controls` and mouse/finger order in
`pointerEvents`. Poll with `MouseMode::EmulateTouch` for left-button gestures.
Real finger events and emulated gestures remain distinguishable. Positions
already account for the display scale and `Graphics::setLogicalSize()`.

```cpp
kit2d::Kit kit(kit2d::Flags::INIT_VIDEO | kit2d::Flags::INIT_GAMECONTROLLER);
kit2d::Window window(kit2d::WindowConfig{"Browser"});
kit2d::Graphics graphics;
graphics.setLogicalSize(1280, 720);
for (;;) {
    auto frame = window.pollEvents();
    if (frame.quitRequested) break;
    // Route frame.controls and frame.pointerEvents, then draw.
    graphics.clear();
    graphics.present();
}
```

Use `window.controllers()` for initial devices, then handle `ControllerInfo`
and `DeviceRemoved` for hotplug. Use `Texture::streaming()`, `updateRgba()`,
and `updateRgbaRegion()` for changing video frames or reusable overlay textures,
and `PcmStream` for signed stereo samples.
Set `WindowConfig::transparent` for a composited overlay above a native video
surface. Clear with alpha zero to reveal the surface below; the default window
remains opaque. The host platform owns placement of any native underlay.

### Offscreen GPU producers (0.8)

[`OffscreenGlContext`](include/kit2d/core/OffscreenGlContext.hpp) provides an
independent OpenGL Core context on macOS, or OpenGL ES 3 through EGL on
Android/Linux and EAGL on iOS/tvOS. Linux needs EGL development files; builds
without a provider report an explicit runtime error and define
`KIT2D_HAS_OFFSCREEN_GL=0`. Native APIs stay inside Kit2D.

Create a context with `GlContextConfig`, then hold a scoped
`OffscreenGlContext::Binding` whenever using it. While bound, allocate its target
with `setFramebufferSize(width, height)`, use `framebuffer()` / `getProcAddress()`
with the GPU producer, and obtain tightly packed pixels with
`readRgba(width, height, bottomLeftOrigin)`. Upload those with the ordinary Kit2D
texture API. Readback is synchronous, not zero-copy.

Bindings restore the previous native context and readback preserves pixel-pack
state. Serialize access: a context can move to another thread only after the
previous binding ends. Destroy all bindings and GPU producers before the context,
and destroy contexts before application graphics shutdown. Invalid sizes,
missing functions, failed allocations and graphics errors are reported as
exceptions. Apple OpenGL/OpenGL ES APIs are deprecated, not Metal replacements.
`KIT2D_EXTENDED_IMAGES=OFF` builds the native backend with only BMP file decoding;
RGBA uploads, text and render targets still work. The default supports all
formats provided by SDL3_image.

On Apple platforms `Kit2D::system-text` provides `renderSystemCaption()` from
`<kit2d/text/SystemCaption.hpp>` for system-font captions without a separate
font file. Use `Kit2D::text` for a bundled font.

### Optional TrueType text

Enable `KIT2D_BUILD_TEXT=ON` and provide SDL3_ttf 3.2 or newer to build `Kit2D::text`.
It also works with the external backend. Include `kit2d/text/Font.hpp`, create a
`kit2d::Font(path, pixelSize)`, and call `renderUtf8()` for an anti-aliased,
word-wrapped RGBA bitmap. `TextAlignment` controls multi-line alignment and
`addFallback()` adds fonts for additional scripts. Create, use and destroy each
font on the same thread. Font objects retain their SDL_ttf initialization and
glyph caches; no SDL window is needed. Render at the display's pixel scale and
draw the result at its logical size for sharp text on high-density screens.

### Upgrading from 0.6

Kit2D is pre-1.0. CMake package versions match within the same minor version. Rebuild the game and its backend against matching headers and libraries when upgrading. Public layouts changed in 0.7, including `AssetManager`, `TextureView`, and touch input.

- Create one `Kit` and one live `Window` on the main thread. Pass the runtime by reference and use `Kit::current()` to look it up. `Kit::DEFAULT` is a deprecated read-only alias. Destroy each `Application` before its window. Create, draw and release graphics resources on that window's thread.
- An ordinary `setStage` prepares the new stage before replacing the old one. A call from `update` takes effect after that callback returns. A request from `render` takes effect at the next update. During a callback the last request wins. An exception discards that callback's pending request. Accessing an application from a detached stage throws `std::logic_error`.
- If rendering throws, `Application` discards pending batch geometry and restores the clip. Direct batch users can call `abort()` to discard an interrupted pass. Draws already submitted to the device remain submitted.
- Press and release edges persist until the next input frame. An OS touch cancellation sets `Touch::canceled` and ends gesture capture. Invalid button or key codes are ignored and queries return false. A nonpositive `Kit::delay` returns immediately.
- The first desktop game keeps its usual executable path. Additional games sharing that output directory get a separate `games/<target>/` directory for their executable and assets. Cross-builds default host tools and the example off. Set `KIT2D_BUILD_EXAMPLE`, `KIT2D_BUILD_ATLAS`, or `KIT2D_BUILD_COLLISION_EDITOR` to opt in.

## Load assets

Queue paths with `loadTexture`, `loadSound`, or `loadAtlas`. Producers may enqueue from other threads while the manager lives. Use `process()` on the creating thread to drain the queue, or call `processAsync()` and poll `ready()` on that thread each frame. With async support enabled, each poll advances at most one job. Sound decoding can run on a worker. Texture and atlas uploads run on the renderer thread and a large job can still occupy a frame. With async support disabled, `processAsync()` drains synchronously.

A load error includes the failed path. Earlier successes remain accessible, the failed job stays queued, and `ready()` remains false. Fix the asset and call `process()` or `processAsync()` again to retry. Unknown IDs throw `std::out_of_range`. Register and retrieve assets on the manager's creating thread.

```cpp
auto path = kit2d::assetPath("vehicles/atlas.json");
assets.loadAtlas(path.c_str());
assets.process();
kit2d::Sprite car { assets.getAtlas(path.c_str()).getRegion("car", 2) };
```

Atlas lookups use the packer's sprite name and exact numeric frame, including sparse IDs. Omit the frame for an unnumbered sprite. Missing regions throw. Runtime atlas pages are PNGs under the manifest directory.

Collision JSON and atlas loaders accept an optional `kit2d::ImportLimits`. Defaults allow 16 MiB of JSON, 524,288 JSON values, 65,536 entries, 16,777,216 units of geometry work and 33,554,432 pixels. Atlas pixel accounting includes pages and region areas. Larger projects can pass explicit budgets to `Atlas` or `CollisionMasks::loadFromFile`. Use `readFile(assetPath("level.txt").c_str(), byteLimit)` for game data. On Android the pinned SDL backend tries an app-internal file with the same relative name before the APK asset. For saves, use an explicit `preferencePath()`.

## SpriteBatch

`SpriteBatch` buffers configured `Sprite` objects and submits their textured
quads through the active graphics device. Consecutive sprites using the same
texture, including different atlas regions, share one submission. Texture
changes, a full buffer, blend-state changes, `flush()`, and `end()` submit
pending geometry. Draw order is preserved; textures are not sorted. A batch
copies each sprite's current frame and geometry when it is submitted.

```cpp
kit2d::SpriteBatch batch { 1000 };
kit2d::Graphics graphics;
kit2d::TextureView region { texture, kit2d::Rect { 20, 20, 50, 50 } };
kit2d::Sprite first { texture };
kit2d::Sprite second { region };
kit2d::Sprite tinted { region };

first.setPosition(10.0f, 10.0f);
second.setPosition(100.0f, 10.0f);
tinted.setPosition(160.0f, 10.0f);
tinted.setSize(100.0f, 100.0f);
tinted.setColor(0.0f, 1.0f, 0.0f);

graphics.setColor(0, 0, 0, 255);
graphics.clear();
batch.begin(graphics);
batch.draw(first);
batch.draw(second);
batch.draw(tinted);
batch.end();
graphics.present();
```

`begin()` without an argument uses the active graphics context. Every
`draw(Sprite&)` call must occur between `begin()` and `end()`. Incorrect
lifecycle calls throw `std::logic_error`. `flush()` submits geometry without
ending the pass. `end()` does **not** present the frame. Do not mix other
`Graphics` drawing calls or change the render target, viewport, or clip rectangle
during a pass. These remain under the caller's control.

### Sprite configuration

`TextureView` retains the texture resource for its pixel rectangle. Reloading, moving, or destroying the original `Texture` keeps existing views and queued draws valid for the original image. Call `setTexture` or create a new view to show the replacement image. Rendering still requires the original live device.

A sprite owns its position, size, origin, scale, rotation, and tint. Configure
those properties before passing it to the batch. Negative scale mirrors a sprite.
Coordinates use a **top-left origin with Y increasing downward**. Positive
rotation is clockwise. Sprite dimensions must be non-negative.

### Orthographic camera

`OrthographicCamera` is the world-space equivalent of libGDX's
`OrthographicCamera`; include it with `kit2d/scene.hpp`. Its `position` is the center of the view; `viewportWidth`
and `viewportHeight` are world units at `zoom == 1`. Update it after changing its
public state, then copy that projection into the batch before drawing:

```cpp
kit2d::OrthographicCamera camera { 30.0f, 30.0f * height / width };
camera.position = { camera.viewportWidth * 0.5f, camera.viewportHeight * 0.5f };

kit2d::Sprite map { mapTexture };
map.setSize(100.0f, 100.0f);

// Each frame, after input has changed position, zoom, or rotation:
camera.update();
batch.setProjection(camera.getProjection());
batch.begin(graphics);
batch.draw(map);
batch.end();
```

`update()` gets the active graphics context's output size. `update(screenWidth, screenHeight)`
is available for an off-screen target or a known viewport. `translate(x, y)` and
`rotate(degrees)` are convenience methods; `zoom`, `position`, and `rotation` can
also be assigned directly. Zoom must remain positive. `getVisibleWidth()` and
`getVisibleHeight()` return the effective viewport (`viewport * zoom`) for the
same world-bounds clamping used in the libGDX example. A positive camera rotation
rotates the view clockwise in Kit2D's Y-down coordinate system.

`SpriteBatch` does not depend on a camera. `OrthographicCamera::getProjection()`
returns a snapshot of its most recently updated transform; pass it to
`setProjection()`. A `Projection` is any callable that maps world `Vec2` coordinates
to screen coordinates, so custom projections use the same batch API. Sprites already
queued in a batch retain their original projection. Call `clearProjection()` to return
the batch to screen-space coordinates.

### Stage viewports

Each Stage owns its viewport and camera. Configure it in the stage constructor:

```cpp
BricksStage::BricksStage(kit2d::Application& application)
    : Stage(application, kit2d::Viewport { 480.0f, 800.0f, kit2d::Viewport::Fit }) {
}
```

Alternatively, call `stage.setViewport(viewport)`. Application updates and applies
the active stage's projection automatically before rendering. Different stages can
use different world sizes, sizing policies, and camera state.

`Fit` shows the complete world with black bars, `Fill` fills the window and crops,
and `Stretch` scales each axis independently. Resizing preserves camera position,
rotation, and zoom. Application scales for high-DPI output and clips drawing to the
visible area. `Stage(application)` defaults to a Stretch viewport with the current
window size as its world size. For a stage constructed without an Application,
supply a viewport explicitly; the no-argument constructor uses a 1 × 1 world.

Access the camera inside a stage with `getViewport().getCamera()`. Convert window
mouse/touch coordinates to world coordinates using `getViewport().unproject({ x, y })`;
`project()` performs the inverse. Coordinates in the black bars map outside the
visible world. Application attaches a stage and updates its viewport before
calling `prepare()`.

### Tinting and blending

`Sprite::setColor(r, g, b, a)` takes finite components in `[0, 1]` and defaults
to opaque white. Tint is captured when the sprite is submitted, so later changes
do not recolor queued geometry. Texture color/alpha modulation does not affect
geometry draws.

Blending is enabled by default. `disableBlending()` makes draws replace
destination pixels; `enableBlending()` restores alpha compositing. Changing this
state flushes queued geometry first. Texture blend modes are restored after
submission so immediate drawing outside the batch is unaffected.

### Sprites and capacity

Sprites support `setPosition()`, `setSize()`, `setOrigin()`, `setScale()`,
`setRotation()`, and `setColor()`. `batch.draw(sprite)` captures the current frame
and geometry. Transformed vertices are cached until properties or animation
frames change, including direct edits to the existing public `position`.
An explicit size is retained when replacing the texture sequence; otherwise the
current frame's region determines the size.

Capacity defaults to **1000** quads and must be between **1 and 8191**.
`renderCalls` counts geometry submissions since the last `begin()`.
`maxSpritesInBatch` records the largest submission over the batch's lifetime and
can be reset to zero to start measuring again. Sharing an atlas and drawing
regions consecutively reduces texture changes and submission counts.

## Sprite animation

Sprites can draw a single `TextureView` or animate a sequence of views, including
regions of a texture atlas:

```cpp
kit2d::Sprite sprite { std::vector<kit2d::TextureView> { idle1, idle2, idle3 }, 8.0f };
sprite.position = kit2d::Vec2 { 100.0f, 50.0f };
sprite.loop = false; // Hold the last frame instead of looping (the default).
```

The frame rate defaults to 12 frames per second and can be changed with
`setFrameRate()`. It must be finite and greater than zero. Changing it preserves
progress through the current frame. `getFrameIndex()` returns the zero-based
current frame.

`Application` forwards the window's delta time **in seconds** to `Stage::update()`.
Update sprites or actors there, independently of rendering. `SpriteBatch` only
draws; it never advances animation, including when a sprite is drawn more than
once. Actors can therefore continue animating even when they are not drawn.

`Application` owns the begin/end pass and presents the frame. Call
`spriteBatch.draw(sprite)` in `Stage::render()` without another begin/end pair.
Without `Application`, call `sprite.update(deltaTime)` from your own update loop and
submit it between `begin()`/`end()`.
Delta time must be finite and non-negative. Invalid rates or delta times throw
`std::invalid_argument`. Updates catch up across multiple frames after a slow tick
and preserve fractional-frame progress.

`restart()` returns to the first frame and clears fractional-frame progress,
without changing the sprite's configuration or position.
`setTextureViews()` replaces the sequence and restarts it from the first frame;
`setTextureView()` switches back to a static sprite. Empty sequences draw nothing,
and single-view sprites remain static. Each view retains its frame resource.

## Sprite collision contract

Call `sprite.collidesWith(other)` to test two sprites. The query uses each
sprite's current frame and transform. Two sprites collide when their
finest enabled collision areas share positive area in world space. Shapes that
only touch at an edge or point do not collide. Swapping the sprites produces the
same result.

| Layer | Occupied area |
|---|---|
| 1. Simple | One circle or rectangle |
| 2. Compound | The union of multiple simple shapes, such as circles, rectangles, capsules, or convex polygons |
| 3. Vector | Closed paths of lines and Bézier curves, with an even–odd fill rule for holes |
| 4. Pixel | The union of opaque pixel cells in the current frame's collision mask |

### Frame settings

Each layer can be enabled or disabled on the sprite. Each animation has shared
collision data for its frames. A frame can inherit the shared data, replace it,
or disable that layer for the frame. A sprite-level disable applies to every
frame. Overrides use the source frame ID within an animation. For example,
`run_002.png` uses frame ID `2` even if it occupies index `0` in the playback
sequence.

A missing or disabled layer supplies no geometry. An enabled empty pixel mask
supplies an empty area, so a frame with that mask cannot collide. A sprite with
no resolved collision layer cannot collide.

### Progressive checks

1. Walk the layers in order. For each sprite, use its most precise resolved
   layer up to the current step. Carry that area forward when the next layer is
   missing or disabled. Skip a step if either sprite has no area defined yet or
   neither sprite's selection has changed.
2. Before the final step, a selected area can rule out a hit only if it encloses
   that sprite's finest enabled area for the current frame. If enclosure is
   unknown, use conservative bounds of the finest area in its place. This lets
   a coarse check reject quickly without missing a hit in a later layer.
3. Test the actual areas at the final step. For example, a rectangle-only brick
   can be tested against the other sprite's opaque pixel cells. The brick
   supplies its rectangle at each step.

### Coordinates

Author shapes and masks in original frame pixels, measured from the top-left
corner. Atlas placement does not move collision data. Map frame pixels to the
sprite's displayed size, then apply its origin, scale, rotation, and position
just as drawing does. This includes mirroring and nonuniform scale. Camera and
viewport transforms do not affect collision queries.

A pixel mask represents whole source pixel cells. For example, the pixel at
`(3, 5)` occupies the unit square starting at `(3, 5)`. Test the transformed
cell area, since a thin overlap can miss the center of the pixel. Mask data can
come from the asset pipeline or the editor and does not require reading back a
texture at runtime.

### Loading collision data

Keep `collisions.json` beside the atlas metadata. Load it independently and bind
a profile to a sprite using its texture views' source frame IDs in playback order.

```cpp
const auto masks = kit2d::CollisionMasks::loadFromFile("assets/collisions.json");
sprite.setCollisionProfile(masks.getProfile("player/slash"), { 2, 10 });
sprite.setCollisionLayerEnabled(kit2d::CollisionLayer::Pixel, false);
const auto* simple = sprite.getCollisionLayer(kit2d::CollisionLayer::Simple);
```

A static sprite with an unnumbered frame can omit the ID list. Replacing the
texture views clears the binding. Rebind with the new sequence's IDs. Sprite
copies share the immutable profile and keep their own frame and layer settings.

Version 1 has a `version` field set to `1` and a `sprites` object keyed by the
atlas sprite name. Each entry can contain `shared` layers and a `frames`
object keyed by canonical decimal IDs such as `"2"`. An omitted frame layer
inherits. A layer object replaces the shared data and `false` disables it.

| Layer key | JSON data |
|---|---|
| `simple` | A `rect` with `x`, `y`, `width`, and `height`, or a `circle` with center `x`, `y`, and `radius`. Shapes use a `type` field. |
| `compound` | An object with a `shapes` array. It accepts rects, circles, `capsule` shapes with `start`, `end`, and `radius`, and `polygon` shapes with 3–256 strictly convex `points` in winding order. |
| `vector` | An object with a `paths` array. Each contour is an array of commands with an `op` field. Start with `moveTo`, add `lineTo`, `quadraticTo`, or `cubicTo`, and finish with `close`. Segment destinations use `to`. Curves add `control` and cubic curves also add `control2`. |
| `pixel` | An object with `width`, `height`, and a `rows` array with one entry per row. Each row lists non-overlapping `[x, length]` runs in ascending order. Use `[]` for a transparent row. |

Points in paths, capsules, and polygons use `[x, y]`. See the
[collision fixture](tests/assets/collisions.json) for all four layers in one file.
The loader validates structure and geometry fields. Binding checks that frame IDs
exist in the supplied sequence and that masks match source frame dimensions.
Kit2D flattens Bézier curves at load time with a tolerance of 1/8 source pixel.
It caches the filled outline as convex pieces. For pixel masks, the query scans
only rows and runs that could overlap the other sprite.

## Collision editor

For a walkthrough of the app and its controls, see the
[Collision Editor guide](tools/collision-editor/README.md).

Build and open the SDL3 desktop tool with a folder of source frames, individual
images, or an atlas manifest.

```sh
cmake -S . -B build
cmake --build build --target collision-editor
./build/collision-editor assets/sprites/
./build/collision-editor --masks assets/collisions.json assets/atlas.json
```

To configure and build the editor on its own from the repository root:

```sh
cmake -S tools/collision-editor -B build-collision-editor
cmake --build build-collision-editor
./build-collision-editor/collision-editor --masks example/assets/collisions.json
```

You can also drag artwork or a collision JSON file onto the window. Image names
such as `run_002.png` and `run_010.png` appear in the frame strip with source IDs
2 and 10. Use the arrows beside the sprite name to switch between sprites.
Open an existing JSON with **Open masks**. Keep the matching artwork open to
edit over the original frames, or work directly in the mask preview.

1. Pick a frame and choose **All frames** to edit the shared layers or
   **This frame** to override them for the selected frame. **Inherit** restores
   the shared value for the selected layer. **Disable** turns that layer off
   for the selected scope.
2. Choose **Brush** or **Erase** with the **Region** target to mark the part of
   the artwork to use. **Select alpha** selects every opaque or translucent
   pixel in the frame.
3. Choose **Fit rect** or **Fit circle**, then **Generate 4 layers**. This writes
   a simple shape, compound rectangles, Bézier contours, and an exact pixel
   mask for the marked pixels with nonzero alpha. Generation replaces the
   layers in the current scope. Detailed layers can be previewed together with
   **Show all layers**. Very complex selections are simplified in the compound
   and Bézier layers.
4. Select a layer (keys **1–4**). Use **Rect** and **Circle** to draw shapes, or
   drag a shape and its handles with **Select**. In the Bézier layer, use **Pen**
   to add anchors, drag while adding an anchor to curve it, and press **Enter**
   to close the contour. Select an existing path to move its nodes and controls
   or resize it with the outer corner handles. In the pixel layer, set the
   brush target to **Pixels** to paint directly into the collision mask.
5. Use **Save** or **Save as** to write Kit2D version 1 collision JSON. Shared
   pixel masks require the same source dimensions on every frame that inherits
   them. Use frame-specific masks when dimensions vary.

Use the wheel to zoom, middle-drag to pan, and **F** to fit. The frame strip
scrolls horizontally. **Ctrl/Cmd+Z** undoes mask changes and **Ctrl/Cmd+Shift+Z**
redoes them. The editor is enabled by default for desktop builds and can be
disabled with `-DKIT2D_BUILD_COLLISION_EDITOR=OFF`.

## Actors

`Actor` owns its current sprite and provides `act(deltaTime)` and
`draw(spriteBatch)`, suitable for characters that select different costumes
for movement directions:

```cpp
kit2d::Sprite walkLeft { leftFrames, 8.0f };
kit2d::Sprite walkRight { rightFrames, 8.0f };
kit2d::Actor character;
character.setPosition(100.0f, 50.0f);
character.dress(walkRight);

if (facingLeft != wasFacingLeft) {
    character.dress(facingLeft ? walkLeft : walkRight);
    wasFacingLeft = facingLeft;
}
```

`dress()` copies the selected costume, restarts its animation, and preserves the
actor's position. Use `setScale(x, y)` and `setRotation(degrees)` for transforms
that should persist across costumes. Each of these overrides the corresponding
authored transform on the costume. Subclasses can read the active sprite through
`getCostume()`, for example to draw its current frame in a separate close-up.
Keep named costume sprites in the actor subclass or controller,
then dress the actor only when its state changes. Actors do not share animation
state with their source costumes or other actors. `getPosition()` returns the
actor's position.

Call `character.act(deltaTime)` from `Stage::update()` and
`character.draw(spriteBatch)` from `Stage::render()`. `act()` advances the current
sprite; draw only submits its current frame to the batch. Override `Actor::act()`
for movement or direction selection and call `Actor::act(deltaTime)` to advance
animation. `prepare(AssetManager&)` remains the resource-loading hook.
The bricks example uses this update/draw separation.

## Audio

`Audio` mixes reusable WAV `Sound` resources, including overlapping instances.
Create Audio inside the Kit lifetime; its destructor closes the device. Audio
initializes the audio subsystem automatically. No additional library is required.

```cpp
kit2d::Audio audio;
kit2d::Sound hit { "assets/hit.wav" };
const auto playback = audio.play(hit, 0.7f);
const auto background = audio.play(hit, 0.3f, true);
audio.pause(background);
audio.resume(background);
audio.stop(background);
audio.setVolume(0.5f); // Master volume.
```

Volumes range from zero to one. `isPlaying(playback)` returns false for paused,
finished, or stopped instances. Playback IDs belong to the Audio instance that
created them; stale IDs safely do nothing. `stopAll()` stops every instance.
Completed one-shots leave the mixer immediately. A sleeping cleanup thread releases
their sample references outside the audio callback, even when playback stays idle.
Playing instances retain their sample data if the source Sound is destroyed or
reloaded. Sounds are decoded fully into memory as 48 kHz stereo floating-point
samples; this API is intended for effects and short loops, not streamed music.

AssetManager supports queued `loadSound(path)`, followed by `process()` and
`getSound(path)`. Device access is synchronized with the audio callback. Use
resource loading on the application thread and finish playback before destroying Kit.

## Frame pacing

A new Window targets 60 frames per second. Call `window.setFrameRateLimit(30)`
to use a different cap, or pass `0` for uncapped rendering. SDL windows pause
updates and rendering while minimized or while the mobile app is in the background.
The first update after resuming receives a zero delta so paused time does not advance
the simulation. External display backends can report these transitions through
`Display::takeActivity()`.

## Input

`Window` translates device events into an `Input` snapshot. A `Stage` obtains it with
`getInput()`, so gameplay code does not depend on SDL:

```cpp
const auto& input = getInput();

if (input.keys.isPressed(kit2d::Key::A)) {
    // Move left while A is held.
}
if (input.keys.isJustPressed(kit2d::Key::Space)) {
    // Launch once.
}
if (input.controller(0).isPressed(kit2d::ControllerButton::DPadLeft)) {
    // The first controller is moving left.
}
if (input.mouse.isJustPressed(kit2d::MouseButton::Primary)) {
    // React to a click.
}
if (input.isTouched()) {
    const kit2d::Touch& touch = input.touch();
    // Use touch.position and touch.delta.
}
```

`isPressed()` reports a held button or key. `isJustPressed()` and
`isJustReleased()` apply only to the current frame. Mouse and touch positions are
window coordinates; their deltas and mouse scroll values are accumulated per frame.
Up to four controllers and ten simultaneous touches are supported. A disconnected
controller is safe to query and reports no pressed buttons. Initialize Kit with
`Flags::INIT_GAMECONTROLLER` to receive controller input.

## Code style

Use four spaces for indentation and a 100-column line limit. Function declarations
and definitions with more than two parameters, or signatures that do not fit on
one line, use one parameter per line with the closing parenthesis on its own line:

```cpp
void f(
    int a,
    int b,
    int c
) {
}
```

The parameter-count rule does not apply to function calls. Formatting settings
are included for clang-format 23 or newer, cmake-format, and EditorConfig.

## Playable example

The `bricks` example is **Neon Break**, an original single-level brick breaker.
Clear the six-row field by bouncing the ball off the paddle. The point of impact
on the paddle controls the rebound angle, and breaking bricks gradually speeds
up the ball. A miss costs one of three lives.

| Control | Action |
|---|---|
| Mouse, Left/Right, or A/D | Move the paddle |
| Space or left click | Launch the ball; replay after winning or losing |
| P | Pause or resume |
| Space while paused | Resume |
| R | Restart the level, score, and lives |
| F1 / F2 / F3 / F4 | Switch the ball to simple / compound / Bézier / pixel collision |
| Escape | Quit |

The ball starts in F4 mode with all four layers enabled. The game shows the
current mode above the playfield. F1–F3 let you try each earlier layer as the
finest check against the rectangular bricks and paddle. The ball's collision
shapes are in `example/assets/collisions.json`. Its pixel mask also supplies
the visible silhouette.

Bricks use looping two-texture `Sprite` animations at 4 FPS, advanced by
`Actor::act(deltaTime)`. Silver armor takes two hits. Its first hit replaces the
sprite's texture sequence with a pink damaged animation blinking at 8 FPS.
The palette, beveled textures, ball, paddle, and pixel lettering are generated
locally; no external artwork or font packages are needed.

The level layout is `example/assets/level.txt`: `S` is armor; `O`, `R`, `G`, `C`,
and `V` are single-hit colored bricks; spaces and `0` are empty cells.

## Atlas CLI

`atlas` packs sprite images into fixed-size PNG texture pages. It uses SDL3 and
SDL3_image and can build separately from the Kit2D libraries.

```sh
cmake -S . -B build
cmake --build build --target atlas
./build/atlas size=1024:512 output=build/hero-atlas assets/sprites/
./build/atlas size=256:256 output=build/ui-atlas assets/cursor.png assets/button.png
```

To build only the tool in a separate build directory, use
`cmake -S tools/atlas -B build-atlas` and `cmake --build build-atlas`.

You can mix folders and individual files. Folders are scanned recursively for PNG,
JPEG, and BMP images. Choose a new output directory outside the source folders.
The default is `atlas-output`. Each page has the requested size, with transparency
in unused areas. Packing preserves image dimensions and orientation. An image
larger than a page is reported as an error.

Output consists of `atlas-0.png`, further numbered PNGs as needed, and `atlas.json`.
The manifest stores page file names and dimensions plus a rectangle for each
sprite. `page` is a zero-based index into `pages`, and `x` and `y` are pixels
from the top-left corner. For example:

```json
{
  "version": 1,
  "pages": [{"image": "atlas-0.png", "width": 256, "height": 256}],
  "regions": [
    {"name": "player/run", "frame": 2, "page": 0, "x": 0, "y": 0, "width": 32, "height": 32}
  ]
}
```

This entry could come from `player/run_002.png` inside an input folder. The last
numeric suffix supplies the frame number. Frames of a sprite are sorted numerically
and may have gaps. Unnumbered sprites use `"frame": null`. Folder inputs retain
subdirectory names in sprite IDs, and explicit files use their base names.
Conflicting names or frame numbers are reported as errors.

## Platform backends

Game code uses Kit2D's `Window`, `Input`, `Graphics`, and `Texture` APIs.
The default `sdl` backend translates those operations to SDL3. A backend
implements `kit2d/platform/Backend.hpp` to provide timing, display setup,
input events, texture resources, and rendering. On a console the display can
represent the framebuffer. Backend implementations use Kit2D's colors,
vertices, texture coordinates, and input button names.

To run the alternate backend test on the host:

```sh
cmake -S . -B build/external -DKIT2D_BACKEND=external -DKIT2D_BUILD_ATLAS=OFF
cmake --build build/external
ctest --test-dir build/external --output-on-failure
```

For a game port, configure `KIT2D_BACKEND=external` with the target's toolchain
and `BUILD_TESTING=OFF`. Link the game and its backend implementation with
`kit2d-scene`. The SDL backend supplies desktop audio playback. Ports that play
audio need their own `Audio` implementation. Build `atlas` separately on the host
for asset preparation.

`KIT2D_ASYNC_ASSETS=OFF` disables background sound decoding.
It is the default for external backends. A single-threaded toolchain can build this configuration without a threads library and must enqueue and access assets on its only thread. In that configuration,
`AssetManager::processAsync()` processes the queue synchronously.

## Building

Install SDL3 **3.2.12 or newer** and SDL3_image with their CMake packages, then
configure and build from the repository root.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

For the pinned dependency build and example launch command, see [Run the Bricks example](#run-the-bricks-example). A bundled build verifies archive hashes and publishes completed sources under `KIT2D_DEPENDENCY_DIR/verified`. To supply local sources explicitly, set both `KIT2D_SDL_SOURCE_DIR` and `KIT2D_SDL_IMAGE_SOURCE_DIR`. For an offline verified build, place the pinned release archives in `KIT2D_DEPENDENCY_DIR`.

### Portable game entry

Use CMake 3.24 or newer and call `kit2d_add_game` after adding Kit2D.

```cmake
kit2d_add_game(my-game ASSETS assets SOURCES src/Main.cpp)
```

Implement `int kit2d::gameMain(int argc, char** argv)` from
`<kit2d/GameMain.hpp>`. Kit2D supplies the native entry point and logs
uncaught standard exceptions. `gameWindowFlags()` selects a resizable
desktop window or a fullscreen mobile display. `assetPath("sprite.png")`
resolves the asset directory copied next to desktop games and the packaged
asset root on Android. On Android, include the same assets in the app's
Gradle source set.

`<kit2d/core.hpp>` exposes `Image::load()` for CPU-side RGBA pixels,
`preferencePath()` for writable app data, `isRegularFile()`, `writeFile()`,
and the logging helpers. The SDL backend implements these APIs.

### Android games

Prepare Kit2D's pinned SDL3 dependencies and Java launcher before running
Gradle. Run this from the Android game's project directory.

```sh
cmake -P /path/to/kit2d/cmake-modules/PrepareAndroid.cmake
```

The default dependency directory is `.deps`. Add
`.deps/kit2d-android/java` to the Android Java sources and register
`org.kit2d.Kit2DActivity` as the launcher activity. The app supplies its
package name, orientation, assets, and other manifest settings.
`kit2d_add_game` builds the Android shared library with the launcher name
and supplies the SDL3 entry point. Set `KIT2D_DEPENDENCY_DIR` to use a
different dependency directory in both CMake and the Java source path.
Desktop builds can use the same pinned dependencies with
`-DKIT2D_USE_BUNDLED_SDL3=ON`.

### Mobile game events

Send named events from C++ using `<kit2d/core/GameEvents.hpp>` or
`<kit2d/core.hpp>`.

```cpp
kit2d::sendGameEvent("GAME_PAUSED", {{"placement", "pause_menu"}});
kit2d::sendGameEvent("GAME_RESUMED");
```

Event names and parameter keys and values are UTF-8 strings. Kit2D copies
the data so the caller can release it when `sendGameEvent` returns.
Android and iOS deliver events asynchronously on the UI thread. The return
value tells you whether the event was queued. Desktop and external
backends return `false`.

On Android, subclass `org.kit2d.Kit2DActivity`, register your subclass as the
launcher in the manifest, and set its listener on the UI thread. Setting a
new listener replaces the previous one. Pass `null` to remove it.

```java
@Override
protected void onCreate(android.os.Bundle savedInstanceState) {
    super.onCreate(savedInstanceState);
    setGameEventListener((name, params) -> {
        if ("GAME_PAUSED".equals(name)) {
            android.util.Log.d("GameEvents", "Paused at " + params.get("placement"));
        }
    });
}
```

If your Android build enables code shrinking, add
`.deps/kit2d-android/kit2d-events.pro` to that build type's `proguardFiles`.
The Android preparation script stages this rule alongside the Java sources.

On iOS, observe `org.kit2d.game-event` in the default notification center.
The notification includes the event name and the string map under
`userInfo`.

```swift
let gameEvents = NotificationCenter.default.addObserver(
    forName: Notification.Name("org.kit2d.game-event"),
    object: nil,
    queue: nil
) { notification in
    guard notification.userInfo?["name"] as? String == "GAME_PAUSED",
          let params = notification.userInfo?["params"] as? [String: String] else {
        return
    }
    print("Paused at", params["placement"] ?? "")
}
```

Keep the returned token and pass it to
`NotificationCenter.default.removeObserver(gameEvents)` when the listener
is no longer needed. Objective-C apps can import
`<kit2d/platform/ios/Kit2DGameEvents.h>` for the notification and key constants.

### Mobile haptics

Use `<kit2d/core/Haptics.hpp>` or `<kit2d/core.hpp>` to request native
feedback from C++.

```cpp
kit2d::playHapticFeedback(kit2d::HapticEffect::Tap);     // Button or selection
kit2d::playHapticFeedback(kit2d::HapticEffect::Impact);  // Stronger gameplay feedback
kit2d::playHapticFeedback(kit2d::HapticEffect::Success); // Successful action
```

Android and iOS queue haptics on the UI thread. The function returns
`true` when the request was queued. Actual playback depends on the
device, foreground state, and system settings. Desktop and external
backends return `false`. Games can keep their haptics preference and
call the function when their setting is enabled.

Android uses the standard `Kit2DActivity` launcher. Re-run
`PrepareAndroid.cmake` when upgrading so the staged Java launcher and
`kit2d-events.pro` can handle the request. Android view feedback follows
the system touch-feedback setting and requires no vibration permission.

## License

Kit2D's original code is dual-licensed under **MIT OR Apache-2.0**, at your
option. See [LICENSE](LICENSE), [LICENSE-MIT](LICENSE-MIT), and
[LICENSE-APACHE](LICENSE-APACHE). Third-party files retain their own licenses.
