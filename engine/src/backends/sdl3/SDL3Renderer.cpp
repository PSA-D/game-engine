#include "backends/sdl3/SDL3Renderer.h"

#include "backends/sdl3/SDL3Window.h"

namespace engine::backends
{
    SDL3Renderer::SDL3Renderer(SDL3Window& window)
        : window_(window)
    {
    }

    void SDL3Renderer::clear(const Color&) {}

    void SDL3Renderer::drawTexture(const ITexture&, const DrawParams&) {}

    void SDL3Renderer::drawRect(const Rect&, const Color&, bool) {}

    void SDL3Renderer::present() {}

    std::unique_ptr<ITexture> SDL3Renderer::createTexture(const ImageData&)
    {
        return nullptr;
    }

    Vector2 SDL3Renderer::getOutputSize() const
    {
        return Vector2{};
    }

    NativeHandles SDL3Renderer::getNativeHandles() const noexcept
    {
        return NativeHandles{};
    }
} // namespace engine::backends
