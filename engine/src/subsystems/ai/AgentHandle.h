#pragma once

#include <cstdint>
#include <limits>

namespace engine::subsystems
{
    struct AgentHandle
    {
        static constexpr std::uint32_t invalidId{std::numeric_limits<std::uint32_t>::max()};

        std::uint32_t id{invalidId};
        std::uint32_t generation{0};

        [[nodiscard]] bool isValid() const noexcept
        {
            return id != invalidId;
        }

        friend bool operator==(const AgentHandle&, const AgentHandle&) = default;
    };
} // namespace engine::subsystems
