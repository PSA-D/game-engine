#pragma once

#include "utils/KeyCode.h"
#include "utils/MouseButton.h"

#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace engine::subsystems
{
    // Gebruikt std::variant voor uitbreidbaarheid
    using InputBinding = std::variant<KeyCode, MouseButton>;

    // Houdt alle action bindings vast.
    // Bind actions aan keys en mouse buttons.
    // Voorbeeld van een binding: "Jump" => {KeyCode::Space, MouseButton::Left}
    class ActionMapper
    {
    public:
        // Returnt of het succesvol was
        bool bind(const std::string& action, InputBinding input);
        bool unbind(const std::string& action, InputBinding input);
        // Leegt alle bindings van een action, niet alle bindings van alle actions
        bool clearBindings(const std::string& action);
        const std::vector<InputBinding>& getBindings(const std::string& action) const;

    private:
        // Lege lijst. Nodig voor getBindings(). Een normale lege vector geeft errors.
        inline static const std::vector<InputBinding> empty{};

        std::unordered_map<std::string, std::vector<InputBinding>> actions_;
    };
} // namespace engine::subsystems

