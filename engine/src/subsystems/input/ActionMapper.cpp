#include "ActionMapper.h"

namespace engine::subsystems
{
    bool ActionMapper::bind(const std::string& action, InputBinding input)
    {
        // Check of de binding al bestaat
        auto& bindings = actions_[action];
        if (std::find(bindings.begin(), bindings.end(), input) != bindings.end())
            return false;

        actions_[action].emplace_back(input);
        return true;
    }
    bool ActionMapper::unbind(const std::string& action, InputBinding input)
    {
        const auto it = actions_.find(action);
        if (it == actions_.end())
            return false;

        const std::size_t removed = std::erase(it->second, InputBinding{input});

        // Verwijder als de lijst leeg is
        if (it->second.empty())
            actions_.erase(it);

        return removed > 0;
    }

    bool ActionMapper::clearBindings(const std::string& action)
    {
        const std::size_t removed = actions_.erase(action);
        return removed > 0;
    }

    std::vector<KeyCode> ActionMapper::getKeys(const std::string& action) const
    {
        std::vector<KeyCode> keys;

        if (const auto it = actions_.find(action); it != actions_.end())
        {
            for (const InputBinding& input : it->second)
            {
                if (const KeyCode* key = std::get_if<KeyCode>(&input))
                    keys.push_back(*key);
            }
        }

        return keys;
    }

    std::vector<MouseButton> ActionMapper::getButtons(const std::string& action) const
    {
        std::vector<MouseButton> buttons;

        if (const auto it = actions_.find(action); it != actions_.end())
        {
            for (const InputBinding& input : it->second)
            {
                if (const MouseButton* button = std::get_if<MouseButton>(&input))
                    buttons.push_back(*button);
            }
        }

        return buttons;
    }
} // namespace engine::subsystems
