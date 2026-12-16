#pragma once

#include "runtime/GameObject.h"

#include <functional>
#include <string>

namespace engine::subsystems
{
    struct Prefab
    {
        std::string name;
        std::function<void(GameObject&)> setup;
    };
} // namespace engine::subsystems
