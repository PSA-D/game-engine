#pragma once

#include <cstdint>

namespace engine::subsystems
{
    struct TweenHandle
    {
        std::uint32_t id{0};
        std::uint32_t generation{0};

        [[nodiscard]]
        bool isValid() const
        {
            return id != 0;
        }

        bool operator==(const TweenHandle&) const = default;
    };
} // namespace engine::subsystems
