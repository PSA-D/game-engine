# Asset subsystem

`AssetManager` owns three generational caches: textures, audio clips, and animation clips. File asset paths are relative
to the platform asset root; absolute paths and paths containing `..` are rejected. Repeated loads of the same normalized
path return the same handle.

The engine is built as one package. Game-facing APIs live under `engine/include`; platform contracts, backends,
subsystems, the asset manager, and proxy implementations stay private under `engine/src`. Game code receives
`TextureHandle` values from `AssetsFacade` and passes those handles to `SpriteRenderer`, without depending on renderer
or platform types.

Game code loads file textures or creates an in-memory RGBA texture through `AssetsFacade`. The public asset data type
`assets/TextureData.h` defines the row-major RGBA8 payload accepted by that facade. `SpriteRenderer` stores a
`TextureHandle`, so game code does not need renderer interfaces.
`EngineImpl` constructs the asset manager with its selected renderer and platform paths, so the same asset API works
with SDL3 and the headless renderer.

Texture and audio proxies load their underlying platform resource the first time a property or resource accessor is
used. `unload(handle)` releases that resource but keeps its handle and path in the cache, so it can be loaded again.
`unloadAll()` clears the caches and invalidates their handles. `preloadAll()` forces all cached texture and audio proxies
to load and optionally reports `(loaded, total)` after each resource.

Textures are decoded to RGBA8 by the platform image loader (SDL3_image in the SDL3 backend) with PNG and JPEG support
enabled in the vcpkg manifest. `SpriteRenderer` is a runtime component; `RenderSubsystem` collects enabled sprites and
cameras, culls them per camera, sorts visible items by sorting layer and order, and translates world-space positions,
zoom, viewport, pivot, rotation, pixel density, transform scale, flip, and tint into platform draw parameters.

Animation clip metadata is JSON. For example, `assets/animations/walk.json` can contain:

```json
{
  "name": "Walk",
  "texture": "sprites/characters.png",
  "frameSize": [32, 32],
  "cellSize": [32, 32],
  "cropOffset": [0, 0],
  "columns": 8,
  "startFrame": 0,
  "frameCount": 6,
  "frameDuration": 0.1,
  "loop": true
}
```

`texture` is also relative to the asset root. `frameSize` is the source rectangle size, while `cellSize` is the spacing
between frame origins and defaults to `frameSize`. `cropOffset` moves the source rectangle within each cell and defaults
to `[0, 0]`; the crop must fit inside the cell. Frame indices are zero-based in the whole sprite sheet. `getFrame(time)`
returns the sheet frame index for the clip at the given elapsed time; non-looping clips remain on their last frame.
Audio clip loading is expressed through `IAudioBackend` and `IAudioClip`; playback and concrete backends remain the
audio subsystem's responsibility. The current platform factories do not provide an audio backend, so requesting an
audio clip through the facade reports that the backend is unavailable.
