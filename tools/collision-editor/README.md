# Kit2D Collision Editor

Create collision masks over sprite artwork, refine them with the mouse, and save
them as Kit2D collision JSON. Each sprite can share layers across its animation
and override individual layers on specific frames.

## Build and launch

The editor uses a C++17 compiler, CMake 3.24 or newer, SDL3 3.2.12 or newer, and SDL3_image.
Run these commands from the Kit2D repository root.

```sh
cmake -S tools/collision-editor -B build-collision-editor
cmake --build build-collision-editor --target collision-editor
./build-collision-editor/collision-editor
```

If you already ran `cmake ..` inside a build directory, stay there and run
`cmake --build . --target collision-editor`, then `./collision-editor`.

To explore a ready-made profile, launch with the Bricks masks. Choose the
`ball` sprite and turn on **Show all layers** to see its collision shapes.
Use **Save as** to keep your edits in a separate file.

```sh
./build-collision-editor/collision-editor --masks example/assets/collisions.json
```

## Open artwork or an existing mask file

- **Open source** loads a PNG, JPEG, or BMP, a folder of images, or the
  `atlas.json` produced by Kit2D's atlas tool. Keep the atlas page images beside
  the manifest at the paths it references.
- **Open masks** loads an existing collision JSON file. With matching artwork
  loaded, the editor overlays the saved shapes on the frames. You can also
  edit the file with a checkerboard mask preview.
- You can drag files or an image folder onto the window. In the file picker,
  click a folder to browse it or paste a path into the path field. Use
  **Open folder** to import the folder currently displayed.

An atlas normally references PNG pages below its own directory. Page and region sizes share a decoded-pixel budget. To open a trusted legacy manifest that uses an external page path or another supported image format, launch the editor with `--trusted-atlas-pages`. The usual entry and pixel budgets still apply.

When you open a folder, subfolders become part of the sprite name. Opening
`art/` with `art/player/run_002.png` and `art/player/run_010.png` gives you a
`player/run` sprite with frame IDs `2` and `10`. Open the same source folder
used to pack the atlas so the sprite names match. An unnumbered image is a
still frame.

Use the arrows next to the sprite name to switch sprites. Click a thumbnail in
the bottom strip to choose a frame. The wheel over the frame strip scrolls
through its thumbnails.

You can open artwork and its masks together from the command line.

```sh
./build-collision-editor/collision-editor --masks path/to/collisions.json path/to/atlas.json
```

## Choose what to edit

| Scope or control | Effect |
|---|---|
| **All frames** | Edits the shared layers for the selected sprite. The selected thumbnail supplies the preview and the artwork for generation. Existing per-frame overrides keep priority. |
| **This frame** | Edits only the selected numbered frame. Each layer starts with its shared value until you override it. |
| **Inherit** | Removes the selected frame's override for the active layer, restoring its shared value. |
| **Disable** | Turns off the active layer in the chosen scope. |

Each layer row shows its state, such as **Shared**, **Override**, **Inherit**,
**Off**, or **Empty**. Use **Show all layers** to compare the overlays while
editing the selected layer.

## Generate layers from a painted region

1. Select the sprite, frame, and edit scope.
2. Choose **Region** as the brush target. Drag **Brush** over the part you want
   to trace. To begin with the whole silhouette, click **Select alpha**. Use
   **Erase** to trim the selection and **Clear** to reset it. Adjust the
   **Brush size** in source pixels with **-** and **+** or the bracket keys.
3. Choose **Fit rect** or **Fit circle** for the simple layer, then click
   **Generate 4 layers**. This replaces all four layers in the current scope.

Generation uses marked pixels whose source alpha is greater than zero. In a
mask-only preview, it uses the painted selection directly, and **Select all**
fills the preview.

| Key | Layer | Generated result |
|---|---|---|
| **1** | **Simple** | One enclosing rectangle or circle. |
| **2** | **Compound** | Rectangles merged from adjacent pixel runs. |
| **3** | **Bezier** | Closed outlines traced around the selected pixels. |
| **4** | **Pixels** | An exact mask of the selected pixels after alpha filtering. |

The compound and Bézier layers simplify complex selections. Use the pixel
layer when individual source pixels matter.

## Edit by hand

- **Simple and Compound.** Choose **Rect** and drag from a corner, or choose
  **Circle** and drag from the center. A new simple shape replaces the current
  one. A new compound shape joins the existing shapes. Use **Select** to drag
  a shape, drag a rectangle corner to resize it, or drag a circle's radius
  handle. **Delete shape** removes the selection.
- **Bezier.** Use **Pen** to place at least three anchors. Drag as you place
  an anchor to add a curve. Press **Enter**, right-click the canvas, or click
  the first anchor to close the path. With **Select**, drag a path to move it,
  drag its anchors and control handles to reshape it, or use the outer corner
  handles to resize the entire contour.
- **Pixels.** Select layer **4**, then choose **Pixels** as the brush target.
  **Brush** adds collision pixels and **Erase** clears them. Set the brush
  size to **1 px** for individual cells. These strokes edit the collision
  mask directly.

## Save and use the masks in Kit2D

**Save** writes to the open JSON file or asks for a location on the first save.
**Save as** lets you choose another `.json` file. You can reopen the result
with **Open masks**. The editor validates the geometry and checks pixel mask
sizes against the artwork you have loaded.

A shared pixel mask must match the source dimensions of every frame that uses
it. When an animation mixes frame sizes, use **This frame** to give each
differently sized frame a matching pixel mask.

Load the saved file and bind the profile by sprite name. Pass the source
frame IDs in the same order as the sprite's texture views.

```cpp
const auto masks = kit2d::CollisionMasks::loadFromFile("assets/collisions.json");
sprite.setCollisionProfile(masks.getProfile("player/run"), { 2, 10 });
```

For an unnumbered still, use `sprite.setCollisionProfile(masks.getProfile("name"))`.
For schema and loader details, see the
[collision JSON format](../../README.md#loading-collision-data).

## Shortcuts

| Shortcut | Action |
|---|---|
| **1–4** | Select a collision layer |
| **Left** / **Right** | Select the previous or next frame |
| **V** / **B** / **E** | Select / Brush / Erase |
| `[` / `]` | Decrease or increase brush size |
| **Delete** / **Backspace** | Remove the selected shape or path |
| **Enter** | Close a Pen path or confirm a file dialog |
| **Esc** | Cancel a gesture or close a dialog |
| **Wheel over canvas** | Zoom at the pointer |
| **Middle-drag** or **Space + drag** | Pan the canvas |
| **F** | Fit the frame in the canvas |
| **Ctrl/Cmd + O** | Open source |
| **Ctrl/Cmd + Shift + O** | Open masks |
| **Ctrl/Cmd + S** / **Ctrl/Cmd + Shift + S** | Save / Save as |
| **Ctrl/Cmd + Z** | Undo a mask edit |
| **Ctrl/Cmd + Shift + Z** or **Ctrl/Cmd + Y** | Redo a mask edit |
