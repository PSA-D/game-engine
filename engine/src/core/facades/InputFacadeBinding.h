#pragma once

namespace engine::subsystems
{
    class InputSubsystem;
}

namespace engine
{
    void bindInputFacade(subsystems::InputSubsystem& input) noexcept;
    void unbindInputFacade() noexcept;
} // namespace engine
