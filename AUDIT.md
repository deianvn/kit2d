# Kit2D engineering audit

**Revision** `587a1635388851e15c15416da0b8ab3175a0d287` (tag `v0.6`). **Audit date** 13 December 2026. File references are relative to the Kit2D repository and refer to this revision.

## Remediation for 0.7

All 26 findings have implementation changes. The five fixes for mirrored sprites, projection cost, audio reclamation, frame pacing, and collision document parsing were already in commit `9633703`. The table records the resulting contracts. The original findings and their line references below describe v0.6.

| Findings | Implemented behavior | Regression coverage |
|---|---|---|
| 01–02 | Asset jobs publish on success. A failed job retains its path for retry. The renderer thread uploads textures and atlases. Concurrent producers can enqueue, and only the owner pumps or reads the manager. | External backend checks upload thread identity, concurrent producers, missing IDs, duplicate jobs, decode and upload failures, retry, and destruction with pending work. |
| 03–05, 09, 22 | Kit has a single noncopyable owner. A second live window is rejected. Application detaches the callbacks it owns. Stage replacement prepares before committing and defers requests made inside callbacks. Detached access throws. | Compile-time ownership checks, sequential windows, failure during preparation, self-removal, callback cleanup, and discarded transitions after a render exception. |
| 06–08 | Views and queued draws retain their texture. SpriteBatch preserves complete quads and can discard an interrupted pass. Mirrored sprites use the pinned renderer correctly. | Pixel checks for retained resources and flipped geometry, throwing projection, and a second play after a failed frame. Sprite test groups report independently. |
| 10–11, 25 | Input edges latch until the next frame. Touch cancellation releases capture without activating a gesture. Invalid input codes are ignored and nonpositive delays return immediately. | Fake-backend timing and SDL event tests. |
| 12–14, 24 | Runtime and editor share validated atlas metadata and collision profile readers. Collision masks can be read from packaged assets. Imports bound JSON bytes, values, entries, geometry work and atlas pixel area. Atlas frames retain their pages. | Sparse multi-page pack/load/draw, pixel comparison, limit rejection, checked lookups, editor round-trips and Android packaged PNG/mask smoke test. |
| 15–16, 20, 23, 26 | CMake exports installable C++17 targets and a portable game entry point. Desktop tools are opt-in for cross-builds. Game assets are synchronized and isolated. Dependency preparation locks, verifies, stages and atomically publishes a marked release. The README documents integration and migration. | Installed consumers, independent game assets, interrupted-cache recovery, asset rename/removal, and mobile cross-builds. |
| 17–19 | Viewport point projection avoids allocating snapshots. Finished audio voices release shared samples off the callback. Window pacing and background suspension have defined resume behavior. | Point-projection allocation probe, audio playback tests and deterministic external-backend timing checks. |
| 21 | A CI workflow builds the external backend across Linux, macOS and Windows. It also exercises pinned and system SDL, installed consumers, sanitizers and mobile cross-builds. | Local results below. Hosted CI results will be available after the changes are pushed. |

### Remediation verification

- All 14 macOS desktop tests passed with pinned SDL 3.2.12 and SDL_image 3.2.4, and all 14 passed with system SDL 3.4.20 loaded at runtime. The debug SDL suite passed 14/14 under AddressSanitizer and UndefinedBehaviorSanitizer.
- The external backend passed 4/4 in synchronous, instrumented threaded, and forced thread-library-free configurations. Separate threaded runs under AddressSanitizer/UndefinedBehaviorSanitizer and ThreadSanitizer passed. Installed SDK consumers compiled through CMake. Two SDL game targets in one consumer project each loaded their own set of staged assets.
- An arm64 Android API 33 emulator launched the Kit2D Java activity from a test APK and logged successful loading of its PNG and collision JSON. The iOS arm64 simulator build produced a Bricks app containing its level and collision masks. Its executable linked only system frameworks and libraries. This host had no iOS Simulator runtime for a launch test.
- A repeat of the original 10,000-point projection probe measured zero allocations in both the direct and cached paths on this Mac. The driving game and its city editor also built as downstream applications.
- Apple Clang Static Analyzer checked 60 first-party desktop C++ translation units without analyzer diagnostics. Two simultaneous offline Android dependency preparations completed successfully. Bricks launched from an unrelated working directory and exited cleanly.
- Physical-device frame time, battery consumption, hardware-GPU behavior, and hosted Linux/Windows jobs still need release-environment measurements. The Android emulator smoke test verifies packaging and I/O.

## Original release assessment

Fix asset processing and runtime ownership before promising a stable public API. The default SDL asset loader calls the render device on a worker thread. A recoverable texture load failure can subsequently report success with an empty resource. An ordinary C++ copy of the object that owns SDL can shut down the runtime used by the original. These are higher priorities than adding engine features.

There is also a release regression with visible output. On the project's pinned SDL software renderer, a horizontal flip sampled the wrong color. Changing only the loaded SDL runtime fixed the same binary. A test matrix that exercises both the pin and a supported system installation would have caught the discrepancy.

The audit identified **26 findings: 6 High, 15 Medium, and 5 Low**. None met the Critical threshold. High denotes a credible memory-lifetime, concurrency, or major correctness failure in an exposed path. Medium denotes a functional, portability, data-handling, or measurable performance problem with a narrower impact. Low denotes a contained contract or maintenance issue. “Observed” and “Measured” denote checks executed during this audit. “Inspection” identifies a consequence derived from source. Scope includes first-party libraries, public headers, SDL and external backend contracts, platform glue, build helpers, tools, example, tests, and documentation.

## Architecture worth keeping

- The target dependency direction is clear: `kit2d-scene` uses `kit2d-sprite`, which uses `kit2d`. The external backend can exercise the scene lifecycle without a native window. Preserve these boundaries and keep SDL-specific behavior in its adapter. [Build targets](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/CMakeLists.txt#L79) · [Backend interface](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/platform/Backend.hpp#L100) · [External contract test](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/tests/BackendTests.cpp#L125)
- Sprites, views, and batches serve distinct purposes. Ordered batching, reusable vertex/index storage, immutable shared collision profiles, and a precomputed vector mesh are appropriate for a small 2D engine. The SDL texture adapter already checks renderer identity. Fix invalidation and ownership at those boundaries. [Batch storage](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/SpriteBatch.cpp#L10) · [Collision mesh](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionMesh.cpp#L126) · [Renderer resource checks](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlRenderDevice.cpp#L56)
- Keep the small Stage/Actor model, C++ exceptions for synchronous operations, and optional platform services. The editor already validates its serialized document and stages it beside the destination before replacing it. The collision parser already checks nesting, duplicate object properties, finite numeric ranges, geometry, and ordered pixel runs. The remaining risks call for targeted fixes. [Stage](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/scene/Stage.hpp#L13) · [Editor save](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/tools/collision-editor/Document.cpp#L251) · [JSON structure](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionJson.hpp#L72) · [Pixel rows](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionMasks.cpp#L202)

## Original verification

Fresh out-of-tree builds used CMake 4.5.0 and Apple Clang 21 on arm64 macOS 26.7.1. The default system-package configure correctly reported that the SDL3_image CMake package was missing. The bundled builds used cached SDL 3.2.12 and SDL_image 3.2.4 sources selected by Kit2D's own build script. Build products, probes, logs, and coverage data were kept outside the checkout.

| Configuration or check | Outcome | Scope |
|---|---|---|
| SDL desktop Release, bundled dependencies | **12/13 CTest tests passed** | `sprite-batching` failed at “Negative X scale must mirror a sprite.” Both host tools and Bricks built. Bricks entered its loop and handled termination in a headless smoke check. |
| SDL desktop Debug, AddressSanitizer and UndefinedBehaviorSanitizer | **12/13 passed** | Same pixel failure. No sanitizer diagnostic was reported in these test runs. Instrumentation used C++ flags. This does not measure data races. |
| Same Release test binaries, system SDL 3.4.20 loaded at runtime | **13/13 passed** | SDL_image and Kit2D binaries were kept fixed. A separate probe printed the runtime SDL version and checked actual pixels. |
| External backend Debug, async option OFF and ON | **3/3 passed in each build** | Collision masks, sprite collision, and fake-backend contract. An independent threaded probe recorded the thread used for texture loading. |
| ThreadSanitizer, external backend, async option ON | **3/3 passed** | The independent thread-identity probe also completed with no TSan diagnostic and confirmed the upload ran off the window owner thread. These runs did not stress concurrent queue producers or exercise the native SDL renderer. |
| Android arm64-v8a, API 24, NDK 28.2.13676358 | **Native build passed** | Cross-compiled the library including JNI. This check did not run an APK or exercise Java callbacks, graphics, or audio on a device. |
| iOS arm64 simulator SDK 27.1, deployment target 15 | **Cross-build passed** | Objective-C++ and library targets built. The default build also built desktop-oriented host tools. App bundle contents were inspected. No simulator runtime or device test. |
| Apple Clang Static Analyzer | **57 unique first-party desktop C++ translation units**, all analyzed, no analyzer diagnostics | Used the actual Release compile commands with `--analyze`. Includes example, tools and tests, excludes SDL dependency sources. Platform-specific mobile units were cross-compiled separately. Compiler warnings included unused atlas stub parameters and default Stage callback parameters. |
| Header and consumer checks | **37/37 public C++ headers** compiled individually as C++17 | A separate CMake client declaring C++14 failed to build when linked to `kit2d-scene`. An external-backend install into an empty prefix produced no SDK files. |
| LLVM source coverage, bundled Debug CTest | **1,977/2,694 lines (73.4%)**, **272/358 functions (76.0%)**, **717/1,104 branches (64.9%)** | 29 first-party `.cpp` files in the three desktop runtime libraries. Includes the part of the failing test that executed. Excludes headers, tools, tests, external harness, mobile code, and separate audit probes. |
| Additional public-API checks | Asset retries, input edges, touch cancellation, renderer selection, failed stage preparation/render recovery, and projection allocations | Outcomes are recorded with the corresponding findings. Independent probes used ordinary API calls, a controlled backend error, a software framebuffer, or allocation counting. |

Windows and Linux runtime behavior, hardware GPU rendering, interactive editor workflows, real-time audio load, and mobile lifecycle events remain unverified. Dependency review covered the actual build, caching and pinning logic. It was not a third-party CVE scan.

### Repeating the principal checks

Run from the Kit2D checkout. Configure each build in a fresh directory. The bundled mode downloads the pinned releases if a populated `KIT2D_DEPENDENCY_DIR` is unavailable.

```sh
cmake -S . -B /tmp/kit2d-release -DCMAKE_BUILD_TYPE=Release \
  -DKIT2D_USE_BUNDLED_SDL3=ON -DKIT2D_DEPENDENCY_DIR=/tmp/kit2d-deps -DBUILD_TESTING=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build /tmp/kit2d-release --parallel
env SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software \
  ctest --test-dir /tmp/kit2d-release --output-on-failure

cmake -S . -B /tmp/kit2d-external -DCMAKE_BUILD_TYPE=Debug -DKIT2D_BACKEND=external -DBUILD_TESTING=ON
cmake --build /tmp/kit2d-external --parallel
ctest --test-dir /tmp/kit2d-external --output-on-failure
```

For the sanitizer pass, repeat the bundled build with `-DCMAKE_BUILD_TYPE=Debug` and `-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"`. For the external ThreadSanitizer pass use `-DKIT2D_ASYNC_ASSETS=ON` and `-DCMAKE_CXX_FLAGS="-fsanitize=thread -fno-omit-frame-pointer"`. For coverage use `-fprofile-instr-generate -fcoverage-mapping`, set `LLVM_PROFILE_FILE` to a writable `%p-%m.profraw` pattern for CTest, merge profiles with `llvm-profdata`, and export the three runtime libraries together with `llvm-cov`. Filter to first-party `src/**/*.cpp` for the denominator above.

## Findings

### 01 · High · Async texture loading crosses the renderer thread boundary

**Observed and inspected.** A fake render device recorded a different thread ID inside `loadTexture()` from the thread that created its window. The probe synchronized the observation through a promise. `processAsync()` launches `process()` on a worker. A queued texture job calls `Texture::loadFromFile()`, which reaches `IMG_LoadTexture` and SDL texture configuration on that worker. The pinned SDL renderer header specifies main-thread operation. The atomic busy flag provides no mutual exclusion for producers, map readers, or overlapping processing calls. Replacing a running future can also start a second worker before the old one has joined. [Loader](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/AssetManager.cpp#L12) · [Queue and future](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/core/AssetManager.hpp#L48) · [Worker launch](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/AssetManager.cpp#L58) · [SDL upload](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlRenderDevice.cpp#L63)

**Fix and benefit.** Establish single ownership of the queue and published maps. Immediately keep GPU uploads on the render thread and prevent overlapping processing. If background decoding is needed, pass owned CPU results to an explicit main-thread completion step. Add an instrumented backend that asserts upload-thread identity and tests concurrent enqueue, double start, and teardown. This gives desktop and mobile the same completion contract.

**Compatibility.** Keep synchronous `process()`. A main-thread pump or a change to when `ready()` becomes true needs a migration note for async callers. The threaded option is enabled by default for SDL builds, including mobile.

### 02 · High · Missing assets and failed loads have unsafe or contradictory outcomes

**Observed and inspected.** A failing texture load inserts the empty map entry before loading. The exception bypasses both the queue pop and the busy-flag reset. A second `process()` skips loading the existing entry and returns `ready()==true` with `hasTexture()==false`. A genuinely absent texture dereferences `find()==end()`. Sound lookup instead uses `at()`. Async exceptions stay in a private future that is never observed via `get()`. [Texture publication and lookup](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/AssetManager.cpp#L12) · [Sound lookup](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/AssetManager.cpp#L31) · [Processing and readiness](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/AssetManager.cpp#L49)

**Fix and benefit.** Construct and validate the resource before publishing it, guard the processing state on every exit, and define whether a failed job is retried or consumed. Provide a checked lookup and observable error with the asset ID for both processing modes. Test missing ID, fail-then-succeed, and later queued jobs. This prevents empty “successful” assets and loading screens that wait indefinitely.

**Compatibility.** Missing IDs would consistently return a documented failure or throw. Existing successful loads retain their behavior. Add a separate nullable lookup if optional assets are common.

### 03 · High · The process-wide runtime owner is copyable

**Observed and inspected.** `Kit` rejects a second ordinary construction, yet type traits confirm it is copy-constructible and copy-assignable. A copied instance bypasses initialization and its destructor unconditionally clears `DEFAULT` and calls platform shutdown. The SDL backend calls `SDL_Quit()`. Application code can also overwrite the public singleton pointer. [Public owner](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/core/Kit.hpp#L11) · [Lifecycle](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Kit.cpp#L8) · [SDL shutdown](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlPlatform.cpp#L385)

**Fix and benefit.** Delete copy and move operations, expose a read-only accessor for the active instance, and document thread affinity and destruction order. Add compile-time ownership tests and a two-lifetime backend test. This prevents premature process-wide shutdown.

**Compatibility.** Code copying `Kit` must hold a reference. Deprecate public writable `DEFAULT` before removing it.

### 04 · High · Window callbacks can outlive their Application

**Inspection.** The constructor stores two lambdas capturing `this` in a separately owned `Window`. Application destruction leaves them installed. The window can subsequently enter its loop and call a destroyed object. The current Application is already non-movable, as confirmed by a compile-time consumer check. The dangling registration requires only normal stack lifetimes. [Callback installation](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Application.cpp#L10) · [Application ownership](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/scene/Application.hpp#L11) · [Window callback storage](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Window.cpp#L27)

**Fix and benefit.** Detach both callbacks when the Application is destroyed. Track registration ownership so an older instance cannot clear a newer registration or callbacks supplied by the user. Test window reuse, callback replacement, and sequential applications. This makes the reference-based construction safe without changing the engine loop.

**Compatibility.** Stack-based construction can keep its existing signature. Callback removal must preserve any replacement installed by another owner. Adding state to a public class requires binary clients to rebuild.

### 05 · High · Stage replacement destroys the active screen too early

**Observed and inspected.** With a working stage installed, a candidate that throws from `prepare()` leaves the old stage destroyed and the failed stage installed. Calling `setStage` from the current stage's own callback can destroy its receiver while the callback is still executing. [Replacement](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Application.cpp#L61) · [Update dispatch](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Application.cpp#L11) · [Render dispatch](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Application.cpp#L49)

**Fix and benefit.** Prepare the candidate before committing ownership and defer replacements requested during dispatch until the callback returns. Define the outcome of two requests in a frame. Test failed preparation, self-replacement, and transitions to an empty stage. This preserves a usable screen after an asset or setup error.

**Compatibility.** In-callback transitions become visible at a defined boundary. Document when preparation and destruction callbacks run.

### 06 · High · Reloading a live Texture can invalidate every view into it

**Inspection.** A `TextureView` borrows the current resource pointer. Successful reload or move-assignment destroys the old resource even when the owning `Texture` variable remains alive. A sprite or pending batch can still report a texture and later dereference the stale pointer. The README advises retaining the texture, which alone is insufficient during reload. [Borrow](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/TextureView.cpp#L19) · [Resource replacement](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Texture.cpp#L12) · [Queued use](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/SpriteBatch.cpp#L61) · [Lifetime guidance](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L45)

**Fix and benefit.** Specify the lifetime through the last batch flush, including reload and move-assignment. For enforceable safety, retain a stable resource handle until outstanding views finish, or use checked generations with explicit invalidation. Benchmark the cost per draw before choosing; preserve cheap sprite copies.

**Compatibility.** Documentation can ship immediately. Changing view storage affects ABI and whether existing views see the old image, new image, or an expired handle. Specify that choice before release.

### 07 · Medium · Mirrored sprites produce incorrect pixels on the pinned SDL backend

**Observed.** A two-column red/green texture drawn normally and with negative X scale produced `RG..RR..` on SDL 3.2.12 software rendering. The expected scanline was `RG..GR..`. The same binary returned the expected scanline with SDL 3.4.20. The repository test failed independently in Release and sanitized Debug. Hardware behavior was not measured. [Transform and UVs](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/Geometry.hpp#L77) · [SDL submission](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlRenderDevice.cpp#L151) · [Failing check](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/tests/SpriteBatchTests.cpp#L195) · [Bundled pin](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/cmake-modules/Kit2DSdlSources.cmake#L19)

**Fix and benefit.** Determine the first supported SDL release that passes with this renderer, then either update the supported minimum and pin together or provide a tested software path for reversed UVs. Keep independent X/Y and asymmetric atlas-region pixel tests and verify accelerated rendering before release. This restores the documented mirroring contract.

**Compatibility.** A minimum-version increase affects downstream system SDL users. A fallback can preserve the current minimum. Keep the existing transform semantics.

### 08 · Medium · A render exception leaves SpriteBatch unusable on the next play

**Observed.** A stage threw a controlled render exception. After installing a healthy stage, the next `play()` failed with “Sprite batch has already begun”. The catch clears the clip but leaves the batch active. A throwing custom projection can also append only part of a quad. [Application error path](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Application.cpp#L48) · [Batch state](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/SpriteBatch.cpp#L54) · [Projection append](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/SpriteBatch.cpp#L110)

**Fix and benefit.** Add a non-submitting abort/reset path and use a scope guard for the frame. Project vertices into a local quad before appending. Verify that restarting after a failed draw neither flushes stale geometry nor masks the original error.

**Compatibility.** An additive abort operation preserves normal begin/end behavior. Explicitly document that a failed pass discards its pending geometry.

### 09 · Medium · Two live windows disagree about the active renderer and event owner

**Observed and inspected.** Creating and closing a second window made a subsequent texture creation fail with “An active graphics context is required” while the first window was still alive. Each display also drains the process SDL event queue. Key, mouse, and finger events are generally consumed by the polling display regardless of their window ID. [Renderer binding](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Window.cpp#L17) · [Loop binding](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Window.cpp#L51) · [Event dispatch](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlPlatform.cpp#L289)

**Fix and benefit.** For the current engine, define and enforce a single active window if that is the supported model. If multiple windows are required, route events once by ID and scope renderer selection. Add a two-window lifecycle test. Either policy eliminates silent misrouting.

**Compatibility.** A one-window guard would reject previously accepted constructions. Full multi-window support can be additive.

### 10 · Medium · Per-frame input edges can disappear, and cancellation can activate a tap

**Observed.** A real key down followed by a repeat in one frame left the key held but cleared `isJustPressed()`. Mouse and controller updates use similar overwriting assignments. In the SDL adapter a stationary finger down followed by a cancellation generated a `PointerGesture` tap. This can activate a button during an OS interruption. [Edge writes](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Input.cpp#L33) · [Mouse and controller](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Input.cpp#L72) · [Finger event translation](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlPlatform.cpp#L322) · [Tap completion](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/scene/PointerGesture.hpp#L72)

**Fix and benefit.** Latch transitions until `beginFrame()`. Carry cancellation distinctly through `InputWriter` and reset the captured gesture without committing an action. Test repeated down, duplicate up, down/up in one poll, and cancellation before and after a drag. These fixes improve input reliability without requiring frame-rate-dependent workarounds.

**Compatibility.** Callers may now observe a genuine short press that used to disappear. Adding cancellation state to a public struct requires rebuilding binary clients.

### 11 · Medium · Public enum sentinels can index beyond input arrays

**Inspection.** `Key`, `MouseButton`, and `ControllerButton` expose `Count`. Public queries and parts of the external input writer index fixed arrays directly. Only selected keyboard paths special-case `Unknown`. By comparison the collision layer API checks its enum before indexing. [Public values](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/core/Input.hpp#L75) · [Key/mouse indexing](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Input.cpp#L16) · [Controller indexing](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Input.cpp#L87) · [Checked precedent](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionMasks.cpp#L290)

**Fix and benefit.** Centralize enum-to-index validation for queries and writers. Return false or ignore unknown input consistently, or document and use a checked exception policy. Test each sentinel and representable out-of-domain values. This protects backend integrations using translated device codes.

**Compatibility.** Valid codes retain their behavior. The error policy for invalid codes becomes defined.

### 12 · Medium · Collision assets bypass packaged-file access on Android

**Inspection.** `assetPath()` returns an APK asset name on Android. Images and sounds use SDL-backed reads, while `CollisionMasks::loadFromFile()` uses a host `std::ifstream`. A mask existing only inside the APK lacks a normal filesystem path. Native compilation succeeds without testing this distinction. [Asset naming](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlGameServices.cpp#L16) · [Collision file reader](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionMasks.cpp#L336) · [Portable asset contract](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L582)

**Fix and benefit.** Let the SDL runtime load packaged bytes through SDL I/O and pass them to the existing `fromJson()`. Preserve the lower-level external build's filesystem or caller-provided byte path. Run an Android packaging test loading a mask and image from the same asset directory.

**Compatibility.** Preserve ordinary filesystem and in-memory inputs. Define lookup precedence where both a packaged and writable file exist.

### 13 · Medium · Collision and atlas imports lack aggregate resource budgets

**Inspection.** Collision files are read completely, parsed into a full JSON tree, and then materialized into profiles and geometry. Existing per-polygon, nesting and tessellation limits help, but do not cap total bytes, sprites, frames, or total work across profiles. Editor atlas import also keeps decoded pages while materializing regions and accepts page paths supplied by the manifest. These costs matter for downloaded or user-authored assets. [File read](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionMasks.cpp#L336) · [JSON containers](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionJson.hpp#L72) · [Mesh limits](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionMesh.cpp#L10) · [Atlas pages and regions](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/tools/collision-editor/Artwork.cpp#L91)

**Fix and benefit.** Set configurable byte, item, and decoded-pixel budgets before expensive allocation. Accumulate a per-document work budget and return useful limit errors. Specify the editor's trust model and constrain page paths to an approved asset root for untrusted imports. Test normal large projects and bounded rejection. This limits memory and work with predictable failure.

**Compatibility.** Tight defaults or path confinement can reject existing large projects or manifests that intentionally reference external artwork. Provide explicit trusted-import options and document limits.

### 14 · Medium · The runtime Atlas API silently succeeds without loading anything

**Inspection.** The public Atlas constructor and the manager's atlas registration and loading methods have empty bodies. There is no region lookup on Atlas. The atlas CLI produces a versioned manifest and the editor imports it, so users can reasonably expect to consume it in the runtime. [Public Atlas](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/core/Atlas.hpp#L6) · [Empty constructor](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Atlas.cpp#L5) · [Manager methods](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/AssetManager.cpp#L42) · [Documented manifest](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L495)

**Fix and benefit.** Immediately mark the API unsupported and return a clear failure. If runtime atlas support is in scope, share a small validated manifest reader with the editor, own the page textures, and test a pack/import/runtime round trip including sparse frame IDs. Keep this separate from building a general asset system.

**Compatibility.** Calls that appeared successful would either fail explicitly or load real assets. Removing the existing public methods requires deprecation.

### 15 · Medium · The exported CMake usage requirements do not describe the SDK

**Observed.** A downstream target linked `kit2d-scene` with its standard set to C++14. It failed in public headers using `std::variant` because the library's directory-wide C++17 setting does not propagate. An external-backend `cmake --install` into an empty prefix produced no headers, libraries, or package config. The project version is 0.3.0 at tag v0.6. The async option also changes public class layout, so a client built with mismatched headers/definitions can be ABI-incompatible. [Project version and options](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/CMakeLists.txt#L2) · [Public target interface](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/CMakeLists.txt#L76) · [Conditional layout](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/core/AssetManager.hpp#L53)

**Fix and benefit.** Publish `cxx_std_17` as a public compile feature. Align version metadata with the release policy. If distributing an installed SDK, export versioned CMake targets with build/install include paths, dependency discovery, and the correct feature definitions. Test a clean installed consumer outside the source tree. Cover Windows shared-library symbol export if shipping DLLs.

**Compatibility.** Propagating the required standard and adding install targets are additive. Treat public layout changes as ABI changes. State whether compatibility promises cover source, binaries, or just tagged source builds.

### 16 · Medium · Cross-compilation builds host programs for the target

**Observed.** The arm64 iOS simulator build with tests disabled still built the atlas CLI, collision editor, and Bricks as target programs. Bricks' data was copied to the build directory, while the app bundle contained its executable and plist without those assets. The SDL build condition identifies desktop mainly by excluding Android. [Host-tool defaults](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/CMakeLists.txt#L23) · [Example and asset copy](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/CMakeLists.txt#L101) · [Game asset helper](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/cmake-modules/Kit2DGame.cmake#L15) · [Example lookup](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/example/BricksStage.cpp#L34)

**Fix and benefit.** Distinguish SDL availability from desktop/host execution. Make example and tools independently selectable, default tools off when cross-compiling, and place resources inside bundles for any mobile example advertised as runnable. Build host tools separately for packaging.

**Compatibility.** Mobile default target lists change. Developers intentionally building tools for the target can explicitly opt in.

### 17 · Medium · Viewport point projection performs heap allocation in a hot path

**Measured.** Using the same viewport and 10,000 points, calling `Viewport::project()` incurred **40,000 allocations** on this libc++ build. Reusing one captured projection incurred **zero** inside the loop. The convenience method creates nested type-erased snapshot callables per point. Application also updates the viewport during both update and render, so cache decisions need to account for camera edits during update. [Point conversion](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Viewport.cpp#L50) · [Camera snapshot](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/OrthographicCamera.cpp#L63) · [Frame updates](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Application.cpp#L11)

**Fix and benefit.** Have point projection call the camera directly and add the viewport offset. Retain the snapshot-producing API for deferred batches. Benchmark before changing frame update timing. This removes allocation from common HUD, picking, and culling operations.

**Compatibility.** Preserve projection snapshot semantics and coordinate results. The exact allocation count is implementation-dependent.

### 18 · Medium · Completed audio voices retain samples until a later control call

**Inspection.** The audio callback visits all voices. Completed one-shots remain in the vector and keep shared sample buffers alive. Pruning occurs on a later `play()`, or the user explicitly stops playback or destroys the mixer. A burst followed by a long quiet period leaves repeated scanning and retained PCM. Mixing also scales with the number of concurrent voices. [Mix loop](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlAudio.cpp#L73) · [Pruning and playback](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlAudio.cpp#L92) · [PCM conversion](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlSound.cpp#L25)

**Fix and benefit.** Separate completed voices from active mixing promptly and release their storage on a suitable control thread. Measure a burst followed by silence and verify that releasing the last reference does not free a large allocation on the audio callback. Introduce a voice cap only if profiling justifies it.

**Compatibility.** Completed playback IDs should continue to report inactive and safely accept stop/pause calls. A voice-stealing policy would be an audible behavior change.

### 19 · Medium · The default loop has no idle or frame-pacing policy

**Observed and inspected.** A 320 × 180 empty stage with a dummy video driver ran over 100,000 frames in half a second on this host. The window loop polls, updates and renders continuously. The SDL renderer is created without an explicit pacing request. Focus loss clears input, but the loop itself provides no background/restore time policy. This measurement illustrates the unconstrained path, not physical-device battery consumption. [Loop](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Window.cpp#L51) · [Renderer creation](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlPlatform.cpp#L221) · [Focus handling](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlPlatform.cpp#L358)

**Fix and benefit.** Offer an opt-in frame cap or vsync preference, an idle/minimized policy, and a defined first delta after resume. Keep a throughput mode for benchmarks. Measure CPU use and responsiveness on a real device.

**Compatibility.** Preserve existing default timing in a patch release. Changing default pacing affects physics and games that tie behavior to frame count.

### 20 · Medium · The dependency cache can mistake an incomplete checkout for a verified release

**Inspection.** Fresh downloads use TLS and pinned SHA-256 values, and preparation takes a lock. Existing sources are accepted solely on the presence of `CMakeLists.txt`. Extraction occurs directly in the final cache. An interrupted extraction or changed local tree can therefore bypass the archive check on the next configure. [Cache hit and extraction](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/cmake-modules/Kit2DSdlSources.cmake#L1) · [Lock and pins](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/cmake-modules/Kit2DSdlSources.cmake#L16)

**Fix and benefit.** Extract a verified archive into staging and publish it atomically after completion, with a marker recording the expected version/hash. Keep a separate explicit override for developer checkouts. A marker detects incomplete preparation; a writable untrusted shared cache also needs appropriate ownership or re-verification. Test interrupted and parallel preparation offline.

**Compatibility.** Existing caches may need one revalidation or rebuild. Preserve intentional local source overrides.

### 21 · Medium · Release tests omit the highest-risk lifecycle paths

**Measured and inspected.** Desktop coverage for `Application.cpp` was 0% of reported lines, `Stage.cpp` 27.5%, and `AssetManager.cpp` 52.5%. The external test supplies a useful stage lifecycle case, but uses synchronous loading. Bundled CTest exits the sprite-batch executable at its first failing check, hiding subsequent checks in that executable. There is no tracked CI workflow in this revision. [Desktop/external test split](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/CMakeLists.txt#L116) · [Current backend case](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/tests/BackendTests.cpp#L125) · [Asset test](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/tests/AudioTests.cpp#L80) · [Sprite test entry](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/tests/SpriteBatchTests.cpp#L321)

**Fix and benefit.** Add deterministic failure injection and owner-thread checks to the existing fake backend. Run both asset configurations, pinned and system SDL, sanitizer jobs, and a small cross-platform consumer. Run independent sprite test groups even after one fails. Track coverage for the risky paths and assert behavior across lifecycle transitions.

**Compatibility.** Test infrastructure only. Set numerical coverage thresholds once the matrix is stable.

### 22 · Low · Detached stages allow access to an absent application

**Inspection.** A default or viewport-only Stage begins detached. Its public `getApplication()` and `getInput()` dereference the pointer without checking it. In contrast, the internal viewport updater explicitly handles the detached state. A stage author can hit this during construction before `setStage()` attaches it. [Detached construction](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Stage.cpp#L11) · [Accessors](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Stage.cpp#L32) · [Attachment during replacement](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/scene/Application.cpp#L61)

**Fix and benefit.** Document the attachment boundary and report a descriptive logic error on premature access. Test a newly constructed stage and the same stage after attachment. This makes a common lifecycle mistake diagnosable.

**Compatibility.** Valid attached calls retain their behavior. Detached reference access would produce a defined error.

### 23 · Low · The example and build helpers handle assets inconsistently

**Inspection.** Bricks opens level and collision paths relative to the process working directory. Its assets are copied at configure time. The portable game helper instead copies a directory every build to a shared `assets` destination, which can retain removed files or mix content from multiple games sharing an output directory. The README already tells Bricks users to change working directory. [Example setup](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/CMakeLists.txt#L101) · [Portable helper](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/cmake-modules/Kit2DGame.cmake#L19) · [Example paths](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/example/Board.cpp#L70) · [Launch instructions](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L557)

**Fix and benefit.** Use the public asset locator in the example, update staged files when sources change, and isolate per-game outputs. Constrain cleanup to generated files owned by that target. Test launching from a different directory and removing/renaming an asset. The example can then serve as an accurate integration reference.

**Compatibility.** Changing the on-disk bundle layout can affect custom launch scripts. Preserve the documented logical names.

### 24 · Low · Editor collision documents are parsed twice to recover inheritance

**Inspection.** `Document::open()` runs the full runtime parser and validation, then builds a second generic JSON tree to recover whether frame-layer overrides were explicitly present. The editor depends on the private parser representation. The same document's structure is processed twice and future schema edits require coordinated changes. [Editor loader](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/tools/collision-editor/Document.cpp#L197) · [Runtime schema reader](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionMasks.cpp#L305) · [Frame inheritance](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/sprite/CollisionMasks.cpp#L290)

**Fix and benefit.** On the next schema change, expose a small internal parse-once result or visitor that retains override presence for the editor and yields the current resolved runtime profiles. Preserve the current save validation and add round-trip tests for inherited, explicitly disabled, and overridden layers. This avoids schema drift without introducing a general serialization framework.

**Compatibility.** Keep v1 file syntax and the existing public runtime API. This can be an internal change.

### 25 · Low · Negative delays become long unsigned waits on SDL

**Inspection.** The public delay API accepts signed milliseconds and forwards them unchanged to SDL's unsigned delay parameter. An expired deadline converted to `-1` milliseconds requests roughly 49.7 days. The result follows from the type conversion. The audit did not execute that wait. [Public delay](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/include/kit2d/core/Kit.hpp#L19) · [Forwarder](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/core/Kit.cpp#L31) · [SDL adapter](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/src/platform/sdl/SdlPlatform.cpp#L389)

**Fix and benefit.** Define non-positive delays as a no-op, or reject negative values before crossing the backend interface. Exercise negative, zero, and positive delays with a recording backend. This prevents a caller's elapsed-time calculation from hanging the game.

**Compatibility.** Existing positive durations retain their meaning. Document the selected behavior for negative values across backends.

### 26 · Low · The README lacks a short integration path for first-time library users

**Documentation review.** The README opens inside the SpriteBatch API. The build, example, external-backend, and portable entry-point instructions are spread across later sections. The reader has to assemble target selection, runtime/window lifetime, asset location, and the first runnable example from those sections. Detailed subsystem examples are already present. [README entry](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L1) · [Example](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L446) · [Backends](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L520) · [Build and launch](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L547) · [Portable game](https://github.com/deianvn/kit2d/blob/587a1635388851e15c15416da0b8ab3175a0d287/README.md#L571)

**Fix and benefit.** Put a short, build-verified first run at the top, then link to the existing detail. Identify target dependencies, supported build modes, the required lifetime order, and where the example expects its assets. Verify instructions from a clean checkout and keep any sample code tied to a compiled example.

**Compatibility.** Documentation only. Publish the release and migration policy from finding 15 alongside these instructions.

## Original prioritized implementation plan

| Priority and milestone | Work in dependency order | Evidence required to finish |
|---|---|---|
| **P0 · Establish a release baseline** | Start with findings 07 and 21. Preserve the asymmetric pixel case, run every sprite test group independently, and exercise both the pinned SDL and a supported system SDL. Add the controlled lifecycle and worker-thread probes to the existing external tests as their corresponding fixes land. | A failing test identifies both the behavior and the backend/version. All test groups execute. Both SDL configurations must render the expected flipped pixels before the next release advertising that support. |
| **P0 · Repair ownership and failures** | Fix 01–02 together so the asset queue has one owner, upload happens on the renderer thread, and a failure can be surfaced and retried. Address 03–05 and 08 next. For 06, document the current invalidation rule immediately and settle view lifetime before a stable API is promised. | Checked missing IDs, successful retry after failure, one worker at a time, and destruction with work pending. Compile-time checks reject copying the runtime. Destroying an application detaches its callbacks. Failed or in-callback stage changes preserve a usable frame. Reloading a texture with a pending draw has a documented, safe outcome. |
| **P1 · Make public behavior predictable** | Resolve the supported window model (09). Fix input edges, cancellation and bounds (10–11), detached stage access (22), and signed delays (25). Expose the atlas stub clearly (14); implement manifest loading only if it is part of the promised runtime API. | Backend and SDL tests cover real transitions, cancellation, invalid input and sequential windows. An atlas request loads usable regions or reports a clear failure. The README documents the selected contracts. |
| **P1 · Verify distribution and mobile behavior** | Publish CMake requirements and version/compatibility policy (15), harden dependency staging (20), then separate host tools from target builds (16). Fix packaged collision reads (12), example assets (23), and the first-run guide (26). Extend finding 21's matrix to target the platforms claimed for the release. | A fresh out-of-tree consumer builds with the advertised integration method. The bundled build recovers after interrupted extraction. Bricks launches from another directory. A packaged Android app loads its image and matching mask. An iOS app can open its bundled assets. Record which checks ran on devices or simulators. |
| **P1 for untrusted imports · Bound input cost** | Before supporting downloaded or user-supplied assets, implement cumulative budgets and the editor's path policy (13). Keep the file format and existing geometry validation. | Conforming projects below the limits round-trip. Oversized files, too many regions, and paths outside the chosen root fail with actionable errors before expensive work. |
| **P2 · Reduce measured runtime cost** | Remove the per-point snapshot allocation (17), reclaim completed audio voices off the callback (18), and add frame-pacing and resume options (19). Measure each independently on desktop and a representative low-end phone. | Point conversion matches snapshot projection with zero per-point allocations. Completed bursts release samples and return mixer workload to baseline. Frame pacing reduces idle CPU use while touch and key edges remain reliable after resume. |
| **P3 · Reduce maintenance during the next schema change** | Consolidate editor/runtime document parsing (24) when work on that format next requires it. | Existing v1 fixtures and saved editor projects round-trip with the same explicit and inherited frame-layer settings. |

Keep implementation changes small enough to validate separately. Release notes should call out ownership restrictions, stage transition timing, view invalidation, the supported SDL minimum, and any change to public class layout. Publish an example migration for each public behavior change before declaring source or binary compatibility.
