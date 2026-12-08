# Asset subsystem

`AssetManager` owns three generational caches: textures, audio clips, and animation clips. Asset paths are relative to
`IPlatformPaths::getAssetRoot()`; absolute paths and paths containing `..` are rejected. Repeated loads of the same
normalized path return the same handle.

The asset subsystem and platform contracts are internal engine code under `engine/src`; only the asset handle aliases
are exposed through the public runtime headers.

The public `Assets` facade provides static handle-based operations and does not expose subsystem types. An internal
binding point lets `EngineImpl` provide its manager once concrete renderer, audio-backend, and platform-path services
are available. This branch does not yet create or bind that manager; asset operations that require it throw
`std::logic_error` until bound, while `isAlive` returns `false`.

Texture and audio proxies load their underlying platform resource the first time a property or resource accessor is
used. `unload(handle)` releases that resource but keeps its handle and path in the cache, so it can be loaded again.
`unloadAll()` clears the caches and invalidates their handles. `preloadAll()` forces all cached texture and audio proxies
to load and optionally reports `(loaded, total)` after each resource.

Textures are decoded through SDL3_image with PNG and JPEG support enabled in the vcpkg manifest. The renderer receives
decoded RGBA pixel data through `IRenderer::createTexture`.

Animation clip metadata is JSON. For example, `assets/animations/walk.json` can contain:

```json
{
  "name": "Walk",
  "texture": "sprites/characters.png",
  "frameSize": [32, 32],
  "columns": 8,
  "startFrame": 0,
  "frameCount": 6,
  "frameDuration": 0.1,
  "loop": true
}
```

`texture` is also relative to the asset root. Frame indices are zero-based in the whole sprite sheet. `getFrame(time)`
returns the sheet frame index for the clip at the given elapsed time; non-looping clips remain on their last frame.
Audio clip loading is expressed through `IAudioBackend` and `IAudioClip`; playback and concrete backends remain the
audio subsystem's responsibility.
