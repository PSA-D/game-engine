#pragma once

#include "utils/AssetHandle.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace engine::subsystems::assets
{
    class AssetManager;

    template <typename T>
    class AssetCache
    {
    public:
        using Handle = AssetHandle<T>;

        [[nodiscard]] Handle add(std::string path, std::unique_ptr<T> asset)
        {
            if (path.empty())
            {
                throw std::invalid_argument("AssetCache path must not be empty");
            }
            if (asset == nullptr)
            {
                throw std::invalid_argument("AssetCache asset must not be null");
            }
            if (const auto existing = find(path))
            {
                return *existing;
            }

            if (!freeList.empty())
            {
                const std::uint32_t index = freeList.back();
                auto& slot = slots[index];
                pathLookup.emplace(path, index);
                slot.path = std::move(path);
                slot.asset = std::move(asset);
                slot.alive = true;
                freeList.pop_back();
                return {index, slot.generation};
            }

            if (slots.size() >= Handle::INVALID_INDEX)
            {
                throw std::length_error("AssetCache has no free handle indices");
            }

            const auto index = static_cast<std::uint32_t>(slots.size());
            Slot slot;
            slot.path = std::move(path);
            slot.asset = std::move(asset);
            slot.alive = true;
            slots.push_back(std::move(slot));
            try
            {
                pathLookup.emplace(slots.back().path, index);
            }
            catch (...)
            {
                slots.pop_back();
                throw;
            }
            return {index, slots.back().generation};
        }

        [[nodiscard]] std::optional<Handle> find(const std::string& path) const
        {
            const auto found = pathLookup.find(path);
            if (found == pathLookup.end())
            {
                return std::nullopt;
            }

            const auto& slot = slots[found->second];
            return Handle{found->second, slot.generation};
        }

        [[nodiscard]] T& get(Handle handle)
        {
            return *getSlot(handle).asset;
        }

        [[nodiscard]] const T& get(Handle handle) const
        {
            return *getSlot(handle).asset;
        }

        [[nodiscard]] bool isAlive(Handle handle) const noexcept
        {
            return handle.isValid() && handle.getIndex() < slots.size() && slots[handle.getIndex()].alive &&
                   slots[handle.getIndex()].generation == handle.getGeneration();
        }

        bool remove(Handle handle)
        {
            if (!isAlive(handle))
            {
                return false;
            }

            auto& slot = slots[handle.getIndex()];
            if (slot.generation != std::numeric_limits<std::uint32_t>::max())
            {
                freeList.reserve(freeList.size() + 1);
            }
            pathLookup.erase(slot.path);
            slot.asset.reset();
            slot.path.clear();
            slot.alive = false;
            if (slot.generation != std::numeric_limits<std::uint32_t>::max())
            {
                ++slot.generation;
                freeList.push_back(handle.getIndex());
            }
            return true;
        }

        void clear()
        {
            freeList.reserve(slots.size());
            for (std::size_t index = 0; index < slots.size(); ++index)
            {
                const auto& slot = slots[index];
                if (slot.alive)
                {
                    static_cast<void>(remove(Handle{static_cast<std::uint32_t>(index), slot.generation}));
                }
            }
        }

        [[nodiscard]] std::size_t size() const noexcept
        {
            return pathLookup.size();
        }

    private:
        friend class AssetManager;

        struct Slot
        {
            std::unique_ptr<T> asset;
            std::string path;
            std::uint32_t generation{1};
            bool alive{false};
        };

        [[nodiscard]] const std::string& getPath(Handle handle) const
        {
            return getSlot(handle).path;
        }

        template <typename Function>
        void forEach(Function&& function)
        {
            for (std::size_t index = 0; index < slots.size(); ++index)
            {
                auto& slot = slots[index];
                if (slot.alive)
                {
                    function(Handle{static_cast<std::uint32_t>(index), slot.generation}, *slot.asset);
                }
            }
        }

        [[nodiscard]] Slot& getSlot(Handle handle)
        {
            if (!isAlive(handle))
            {
                throw std::out_of_range("AssetCache handle is invalid or stale");
            }
            return slots[handle.getIndex()];
        }

        [[nodiscard]] const Slot& getSlot(Handle handle) const
        {
            if (!isAlive(handle))
            {
                throw std::out_of_range("AssetCache handle is invalid or stale");
            }
            return slots[handle.getIndex()];
        }

        std::vector<Slot> slots;
        std::vector<std::uint32_t> freeList;
        std::unordered_map<std::string, std::uint32_t> pathLookup;
    };
} // namespace engine::subsystems::assets
