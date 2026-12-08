#pragma once

#include <cstdint>

namespace engine::platform
{
    // Verwijzing naar één klinkend geluid. Wordt teruggegeven door IAudioBackend::play().
    // id 0 betekent ongeldig.
    // De generation voorkomt dat een verouderde handle per ongeluk een ander geluid stopt dat dezelfde plek heeft
    // hergebruikt.
    struct VoiceHandle
    {
        std::uint32_t id{0};
        std::uint32_t generation{0};

        [[nodiscard]] bool isValid() const
        {
            return id != 0;
        }

        bool operator==(const VoiceHandle&) const = default;
    };
} // namespace engine::platform
