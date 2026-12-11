#include "subsystems/render/RenderQueue.h"

#include <algorithm>
#include <stdexcept>
namespace engine::subsystems
{
    void RenderQueue::add(RenderItem item)
    {
        if (item.texture == nullptr)
        {
            throw std::invalid_argument("RenderItem must reference a texture");
        }
        items.push_back(item);
    }

    void RenderQueue::sort()
    {
        std::stable_sort(items.begin(),
                         items.end(),
                         [](const RenderItem& left, const RenderItem& right)
                         {
                             if (left.sortingLayer != right.sortingLayer)
                             {
                                 return left.sortingLayer < right.sortingLayer;
                             }
                             if (left.orderInLayer != right.orderInLayer)
                             {
                                 return left.orderInLayer < right.orderInLayer;
                             }
                             return false;
                         });
    }

    const std::vector<RenderItem>& RenderQueue::getItems() const noexcept
    {
        return items;
    }

    void RenderQueue::clear() noexcept
    {
        items.clear();
    }
} // namespace engine::subsystems
