#pragma once

#include "subsystems/render/RenderItem.h"

#include <vector>

namespace engine::subsystems
{
    class RenderQueue
    {
    public:
        void add(RenderItem item);
        void sort();
        [[nodiscard]] const std::vector<RenderItem>& getItems() const noexcept;
        void clear() noexcept;

    private:
        std::vector<RenderItem> items;
    };
} // namespace engine::subsystems
