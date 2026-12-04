#pragma once

namespace engine::subsystems
{
    class AudioSubsystem;
}

namespace engine
{
    void bindAudioFacade(subsystems::AudioSubsystem& audio) noexcept;
    void unbindAudioFacade() noexcept;
} // namespace engine