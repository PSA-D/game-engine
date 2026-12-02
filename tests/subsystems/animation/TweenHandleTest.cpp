#include "subsystems/animation/TweenHandle.h"

#include <catch2/catch_test_macros.hpp>

using engine::subsystems::TweenHandle;

TEST_CASE("Default TweenHandle is invalid", "[animation]")
{
    const TweenHandle handle{};

    REQUIRE(handle.id == 0);
    REQUIRE(handle.generation == 0);
    REQUIRE_FALSE(handle.isValid());
}

TEST_CASE("TweenHandle with non-zero id is valid", "[animation]")
{
    const TweenHandle handle{
        .id = 1,
        .generation = 0,
    };

    REQUIRE(handle.isValid());
}

TEST_CASE("TweenHandle equality compares all fields", "[animation]")
{
    const TweenHandle first{
        .id = 5,
        .generation = 2,
    };

    const TweenHandle second{
        .id = 5,
        .generation = 2,
    };

    const TweenHandle third{
        .id = 5,
        .generation = 3,
    };

    REQUIRE(first == second);
    REQUIRE_FALSE(first == third);
}

TEST_CASE("TweenHandle validity depends only on id", "[animation]")
{
    SECTION("zero id is invalid")
    {
        const TweenHandle handle{
            .id = 0,
            .generation = 42,
        };

        REQUIRE_FALSE(handle.isValid());
    }

    SECTION("non-zero id is valid")
    {
        const TweenHandle handle{
            .id = 123,
            .generation = 42,
        };

        REQUIRE(handle.isValid());
    }
}
