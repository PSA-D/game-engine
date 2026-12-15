#pragma once

#include "facades/Time.h"

namespace engine
{
    // Time::advance() en Time::reset() zijn private: alleen de GameLoop mag de tijd vooruitzetten.
    // Deze struct is in Time.h als friend opgegeven, zodat tests het toch kunnen.
    struct TimeTestAccess
    {
        static void advance(float frameDeltaTime)
        {
            Time::advance(frameDeltaTime);
        }

        // Time heeft statische state: zet die aan het begin van elke test terug.
        static void reset()
        {
            Time::reset();
        }
    };
} // namespace engine
