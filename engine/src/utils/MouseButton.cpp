#include "utils/MouseButton.h"

namespace engine
{
    std::string_view toString(MouseButton button)
    {
        switch (button)
        {
        case MouseButton::Left:
            return "Left";
        case MouseButton::Right:
            return "Right";
        case MouseButton::Middle:
            return "Middle";
        case MouseButton::Button4:
            return "Button 4";
        case MouseButton::Button5:
            return "Button 5";
        case MouseButton::Unknown:
        default:
            return "Unknown";
        }
    }
} // namespace engine
