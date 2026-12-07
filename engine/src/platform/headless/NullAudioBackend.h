#pragma once

#include "platform/AudioData.h"
#include "platform/IAudioBackend.h"
#include "platform/IAudioClip.h"
#include "platform/VoiceHandle.h"

#include <filesystem>
#include <memory>

namespace engine::platform
{
    class NullAudioBackend final : public IAudioBackend
    {
    public:
        [[nodiscard]] std::unique_ptr<IAudioClip> loadClip(const std::filesystem::path&) override
        {
            return nullptr;
        }

        [[nodiscard]] std::unique_ptr<IAudioClip> createClip(const AudioData&) override
        {
            return nullptr;
        }

        VoiceHandle play(const IAudioClip&, float, float, bool) override
        {
            return VoiceHandle{};
        }

        void stop(VoiceHandle) override {}
        void setVoiceVolume(VoiceHandle, float) override {}
        void pause(VoiceHandle) override {}
        void resume(VoiceHandle) override {}
        void setMasterVolume(float) override {}
    };
} // namespace engine::platform::headless