#include "subsystems/assets/AssetCache.h"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <stdexcept>
#include <string>

namespace engine::subsystems::assets
{
    namespace
    {
        struct TestAsset
        {
            explicit TestAsset(int assetValue)
                : value(assetValue)
            {
            }

            int value;
        };
    } // namespace

    TEST_CASE("AssetCache deduplicates paths and validates handles by generation", "[unit][assets]")
    {
        AssetCache<TestAsset> cache;

        const auto first = cache.add("textures/player.png", std::make_unique<TestAsset>(42));
        const auto duplicate = cache.add("textures/player.png", std::make_unique<TestAsset>(99));

        CHECK(first == duplicate);
        CHECK(cache.size() == 1);
        CHECK(cache.get(first).value == 42);
        CHECK(cache.getPath(first) == "textures/player.png");

        REQUIRE(cache.remove(first));
        CHECK_FALSE(cache.isAlive(first));
        CHECK_FALSE(cache.remove(first));
        CHECK_THROWS_AS(cache.get(first), std::out_of_range);

        const auto replacement = cache.add("textures/enemy.png", std::make_unique<TestAsset>(7));
        CHECK(replacement.getIndex() == first.getIndex());
        CHECK(replacement.getGeneration() != first.getGeneration());
        CHECK(cache.get(replacement).value == 7);
    }

    TEST_CASE("AssetCache rejects invalid assets and clear invalidates live handles", "[unit][assets]")
    {
        AssetCache<TestAsset> cache;

        CHECK_THROWS_AS(cache.add("", std::make_unique<TestAsset>(1)), std::invalid_argument);
        CHECK_THROWS_AS(cache.add("textures/null.png", nullptr), std::invalid_argument);

        const auto first = cache.add("one.png", std::make_unique<TestAsset>(1));
        const auto second = cache.add("two.png", std::make_unique<TestAsset>(2));
        cache.clear();

        CHECK(cache.size() == 0);
        CHECK_FALSE(cache.isAlive(first));
        CHECK_FALSE(cache.isAlive(second));
    }
} // namespace engine::subsystems::assets
