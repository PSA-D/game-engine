#pragma once

#include "backends/sdl3/SDL3ImageLoader.h"
#include "platform/AudioData.h"
#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"
#include "platform/IPlatformPaths.h"
#include "platform/IRenderer.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace engine::test
{
    using TestImageLoader = backends::SDL3ImageLoader;

    class TemporaryAssetRoot final : public platform::IPlatformPaths
    {
    public:
        TemporaryAssetRoot()
        {
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            root = std::filesystem::temp_directory_path() / ("game-engine-assets-" + std::to_string(stamp));
            std::filesystem::create_directories(root);
        }

        ~TemporaryAssetRoot() override
        {
            std::error_code error;
            std::filesystem::remove_all(root, error);
        }

        [[nodiscard]] std::filesystem::path getAssetRoot() const override
        {
            return root;
        }

        [[nodiscard]] std::filesystem::path getUserDataPath() const override
        {
            return root / "user";
        }

    private:
        std::filesystem::path root;
    };

    class TestTexture final : public platform::ITexture
    {
    public:
        TestTexture(int textureWidth, int textureHeight)
            : width(textureWidth)
            , height(textureHeight)
        {
        }

        [[nodiscard]] int getWidth() const noexcept override
        {
            return width;
        }

        [[nodiscard]] int getHeight() const noexcept override
        {
            return height;
        }

    private:
        int width;
        int height;
    };

    class TestRenderer final : public platform::IRenderer
    {
    public:
        struct DrawCall
        {
            const platform::ITexture* texture;
            DrawParams params;
        };

        void clear(const Color&) override {}
        void drawTexture(const platform::ITexture& texture, const DrawParams& params) override
        {
            drawCalls.push_back({&texture, params});
        }
        void drawRect(const Rect&, const Color&, bool) override {}
        void present() override {}

        std::unique_ptr<platform::ITexture> createTexture(const ImageData& data) override
        {
            ++createdTextures;
            return std::make_unique<TestTexture>(data.width, data.height);
        }

        [[nodiscard]] Vector2 getOutputSize() const override
        {
            return {800.0F, 600.0F};
        }

        [[nodiscard]] platform::NativeHandles getNativeHandles() const noexcept override
        {
            return {};
        }

        std::size_t createdTextures{0};
        std::vector<DrawCall> drawCalls;
    };

    class TestAudioClip final : public platform::IAudioClip
    {
    public:
        [[nodiscard]] float getDuration() const noexcept override
        {
            return 1.25F;
        }
    };

    class TestAudioBackend final : public platform::IAudioBackend
    {
    public:
        [[nodiscard]] std::unique_ptr<platform::IAudioClip> loadClip(const std::filesystem::path&) override
        {
            ++loadedClips;
            return std::make_unique<TestAudioClip>();
        }

        [[nodiscard]] std::unique_ptr<platform::IAudioClip> createClip(const platform::AudioData&) override
        {
            ++loadedClips;
            return std::make_unique<TestAudioClip>();
        }
        platform::VoiceHandle play(const platform::IAudioClip&, float, float, bool) override
        {
            return platform::VoiceHandle{.id = ++nextVoiceId, .generation = 1};
        }

        void stop(platform::VoiceHandle) override {}
        void setVoiceVolume(platform::VoiceHandle, float) override {}
        void pause(platform::VoiceHandle) override {}
        void resume(platform::VoiceHandle) override {}
        void setMasterVolume(float) override {}

        std::size_t loadedClips{0};
        std::uint32_t nextVoiceId{0};
    };

    inline void writeTestBmp(const std::filesystem::path& path)
    {
        std::array<std::uint8_t, 58> bytes{};
        bytes[0] = 'B';
        bytes[1] = 'M';
        const auto writeUInt32 = [&bytes](std::size_t offset, std::uint32_t value)
        {
            bytes[offset] = static_cast<std::uint8_t>(value & 0xFFU);
            bytes[offset + 1] = static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
            bytes[offset + 2] = static_cast<std::uint8_t>((value >> 16U) & 0xFFU);
            bytes[offset + 3] = static_cast<std::uint8_t>((value >> 24U) & 0xFFU);
        };
        const auto writeUInt16 = [&bytes](std::size_t offset, std::uint16_t value)
        {
            bytes[offset] = static_cast<std::uint8_t>(value & 0xFFU);
            bytes[offset + 1] = static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
        };

        writeUInt32(2, static_cast<std::uint32_t>(bytes.size()));
        writeUInt32(10, 54);
        writeUInt32(14, 40);
        writeUInt32(18, 1);
        writeUInt32(22, 1);
        writeUInt16(26, 1);
        writeUInt16(28, 24);
        writeUInt32(34, 4);
        bytes[54] = 0x40;
        bytes[55] = 0x80;
        bytes[56] = 0xC0;

        std::filesystem::create_directories(path.parent_path());
        std::ofstream output(path, std::ios::binary);
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        if (!output)
        {
            throw std::runtime_error("Could not write test bitmap");
        }
    }

    inline void writeTestImage(const std::filesystem::path& path)
    {
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface{
            SDL_CreateSurface(2, 2, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface};
        if (surface == nullptr)
        {
            throw std::runtime_error("Could not create test image surface");
        }

        for (int y = 0; y < surface->h; ++y)
        {
            auto* row = static_cast<std::uint8_t*>(surface->pixels) + (y * surface->pitch);
            for (int x = 0; x < surface->w; ++x)
            {
                const std::size_t pixel = static_cast<std::size_t>(x) * 4U;
                row[pixel] = 220;
                row[pixel + 1] = 120;
                row[pixel + 2] = 40;
                row[pixel + 3] = 255;
            }
        }

        std::filesystem::create_directories(path.parent_path());
        const auto utf8Path = path.u8string();
        const char* filename = reinterpret_cast<const char*>(utf8Path.c_str());
        const std::string extension = path.extension().string();
        const bool saved =
            extension == ".png" ? IMG_SavePNG(surface.get(), filename) : IMG_SaveJPG(surface.get(), filename, 100);
        if (!saved)
        {
            throw std::runtime_error("Could not write test image: " + std::string{SDL_GetError()});
        }
    }
} // namespace engine::test
