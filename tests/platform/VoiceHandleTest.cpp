#include "platform/VoiceHandle.h"

#include <catch2/catch_test_macros.hpp>

using engine::platform::VoiceHandle;

TEST_CASE("Default constructed VoiceHandle is invalid", "[platform][audio]")
{
    const VoiceHandle handle{};

    REQUIRE(handle.id == 0);
    REQUIRE(handle.generation == 0);
    REQUIRE_FALSE(handle.isValid());
}

TEST_CASE("VoiceHandle with non-zero id is valid", "[platform][audio]")
{
    const VoiceHandle handle{
        .id = 1,
        .generation = 0,
    };

    REQUIRE(handle.isValid());
}

TEST_CASE("VoiceHandle validity depends only on id", "[platform][audio]")
{
    SECTION("zero id is invalid")
    {
        const VoiceHandle handle{
            .id = 0,
            .generation = 42,
        };

        REQUIRE_FALSE(handle.isValid());
    }

    SECTION("non-zero id is valid")
    {
        const VoiceHandle handle{
            .id = 123,
            .generation = 42,
        };

        REQUIRE(handle.isValid());
    }
}

TEST_CASE("Equal handles compare equal", "[platform][audio]")
{
    const VoiceHandle first{
        .id = 5,
        .generation = 7,
    };

    const VoiceHandle second{
        .id = 5,
        .generation = 7,
    };

    REQUIRE(first == second);
}

TEST_CASE("Different ids compare unequal", "[platform][audio]")
{
    const VoiceHandle first{
        .id = 1,
        .generation = 7,
    };

    const VoiceHandle second{
        .id = 2,
        .generation = 7,
    };

    REQUIRE_FALSE(first == second);
}

TEST_CASE("Different generations compare unequal", "[platform][audio]")
{
    const VoiceHandle first{
        .id = 1,
        .generation = 1,
    };

    const VoiceHandle second{
        .id = 1,
        .generation = 2,
    };

    REQUIRE_FALSE(first == second);
}

TEST_CASE("Completely different handles compare unequal", "[platform][audio]")
{
    const VoiceHandle first{
        .id = 1,
        .generation = 1,
    };

    const VoiceHandle second{
        .id = 99,
        .generation = 42,
    };

    REQUIRE_FALSE(first == second);
}
