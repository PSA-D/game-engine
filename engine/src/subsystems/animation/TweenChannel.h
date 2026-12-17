#pragma once

namespace engine::subsystems
{
    // Welke eigenschap van het target door een tween wordt gewijzigd.
    // Een nieuwe tween vervangt een lopende tween met hetzelfde target en channel.
    // None doet niks.
    enum class TweenChannel
    {
        None,
        Position,
        Rotation,
        Scale,
    };
} // namespace engine::subsystems
