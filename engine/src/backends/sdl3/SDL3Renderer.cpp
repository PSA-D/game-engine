#include "backends/sdl3/SDL3Renderer.h"

#include "backends/sdl3/SDL3Window.h"

#include <SDL3/SDL.h>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

namespace engine::backends
{
    struct SDL3RendererState
    {
        explicit SDL3RendererState(SDL_Renderer* renderer) noexcept
            : renderer(renderer)
        {
        }

        ~SDL3RendererState()
        {
            SDL_DestroyRenderer(renderer);
        }

        SDL_Renderer* renderer;
    };

    namespace
    {
        struct SDLTextureDeleter
        {
            void operator()(SDL_Texture* texture) const noexcept
            {
                SDL_DestroyTexture(texture);
            }
        };

        class SDL3Texture final : public platform::ITexture
        {
        public:
            SDL3Texture(std::shared_ptr<SDL3RendererState> state,
                        std::unique_ptr<SDL_Texture, SDLTextureDeleter> texture,
                        int width,
                        int height) noexcept
                : state(std::move(state))
                , texture(std::move(texture))
                , width(width)
                , height(height)
            {
            }

            int getWidth() const noexcept override
            {
                return width;
            }

            int getHeight() const noexcept override
            {
                return height;
            }

            SDL_Texture* getNativeTexture() const noexcept
            {
                return texture.get();
            }

        private:
            std::shared_ptr<SDL3RendererState> state;
            std::unique_ptr<SDL_Texture, SDLTextureDeleter> texture;
            int width;
            int height;
        };
    } // namespace

    SDL3Renderer::SDL3Renderer(SDL3Window& windowRef)
        : window(windowRef.getNativeHandle())
    {
        SDL_Renderer* native = SDL_CreateRenderer(static_cast<SDL_Window*>(window), nullptr);
        if (native == nullptr)
        {
            throw std::runtime_error(std::string{"SDL_CreateRenderer mislukt: "} + SDL_GetError());
        }
        rendererState = std::make_shared<SDL3RendererState>(native);
        if (!SDL_SetRenderVSync(native, windowRef.getConfig().vsync ? 1 : 0))
        {
            throw std::runtime_error(std::string{"SDL_SetRenderVSync mislukt: "} + SDL_GetError());
        }
    }

    SDL3Renderer::~SDL3Renderer() = default;

    void SDL3Renderer::clear(const Color& color)
    {
        SDL_SetRenderDrawColor(rendererState->renderer, color.r, color.g, color.b, color.a);
        SDL_RenderClear(rendererState->renderer);
    }

    void SDL3Renderer::drawTexture(const platform::ITexture& texture, const DrawParams& params)
    {
        const auto* sdlTexture = dynamic_cast<const SDL3Texture*>(&texture);
        if (sdlTexture == nullptr)
        {
            throw std::invalid_argument("SDL3Renderer requires an SDL3Texture");
        }

        SDL_FRect destination{params.position.x, params.position.y, params.size.x, params.size.y};
        const SDL_FRect* source = nullptr;
        SDL_FRect sourceRect;
        if (params.sourceRect.size.x > 0.0F && params.sourceRect.size.y > 0.0F)
        {
            sourceRect = {params.sourceRect.position.x,
                          params.sourceRect.position.y,
                          params.sourceRect.size.x,
                          params.sourceRect.size.y};
            source = &sourceRect;
        }
        SDL_SetTextureColorMod(sdlTexture->getNativeTexture(), params.tint.r, params.tint.g, params.tint.b);
        SDL_SetTextureAlphaMod(sdlTexture->getNativeTexture(), params.tint.a);
        const double degrees = params.rotation * 180.0 / 3.14159265358979323846;
        SDL_RenderTextureRotated(rendererState->renderer,
                                 sdlTexture->getNativeTexture(),
                                 source,
                                 &destination,
                                 degrees,
                                 nullptr,
                                 SDL_FLIP_NONE);
    }

    void SDL3Renderer::drawRect(const Rect& rect, const Color& color, bool filled)
    {
        SDL_SetRenderDrawColor(rendererState->renderer, color.r, color.g, color.b, color.a);
        SDL_FRect destination{rect.position.x, rect.position.y, rect.size.x, rect.size.y};
        if (filled)
            SDL_RenderFillRect(rendererState->renderer, &destination);
        else
            SDL_RenderRect(rendererState->renderer, &destination);
    }

    void SDL3Renderer::present()
    {
        SDL_RenderPresent(rendererState->renderer);
    }

    std::unique_ptr<platform::ITexture> SDL3Renderer::createTexture(const ImageData& data)
    {
        if (data.width <= 0 || data.height <= 0)
        {
            throw std::invalid_argument("Texture dimensions must be positive");
        }
        const std::size_t bytes = static_cast<std::size_t>(data.width) * static_cast<std::size_t>(data.height) * 4U;
        if (data.pixels.size() != bytes)
        {
            throw std::invalid_argument("Texture pixel data size does not match dimensions");
        }

        SDL_Texture* native = SDL_CreateTexture(
            rendererState->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, data.width, data.height);
        if (native == nullptr)
        {
            throw std::runtime_error(SDL_GetError());
        }
        std::unique_ptr<SDL_Texture, SDLTextureDeleter> texture(native);
        SDL_UpdateTexture(texture.get(), nullptr, data.pixels.data(), data.width * 4);
        SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND);
        return std::make_unique<SDL3Texture>(rendererState, std::move(texture), data.width, data.height);
    }

    Vector2 SDL3Renderer::getOutputSize() const
    {
        int width = 0;
        int height = 0;
        SDL_GetCurrentRenderOutputSize(rendererState->renderer, &width, &height);
        return {static_cast<float>(width), static_cast<float>(height)};
    }

    platform::NativeHandles SDL3Renderer::getNativeHandles() const noexcept
    {
        return {window, rendererState->renderer};
    }
} // namespace engine::backends
