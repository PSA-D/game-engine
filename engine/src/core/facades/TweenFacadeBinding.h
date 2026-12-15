#pragma once

namespace engine::subsystems
{
    class AnimationSubsystem;
}

namespace engine
{
    void bindTweenFacade(subsystems::AnimationSubsystem& input) noexcept;
    void unbindTweenFacade() noexcept;
} // namespace engine
