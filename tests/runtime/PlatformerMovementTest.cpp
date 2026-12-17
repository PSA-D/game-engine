#include "PlatformerMovement.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;

TEST_CASE("Platformer can jump onto a platform and fall back to the floor", "[demo][platformer]")
{
    const std::vector<demo::PlatformBox> platforms{
        {{0.0F, 2.8F}, {12.0F, 0.3F}},
        {{0.0F, 1.55F}, {1.8F, 0.3F}},
    };
    demo::PlatformerMovement player{{0.0F, 2.2F}, {0.9F, 0.9F}};
    player.update(0.01F, 0.0F, true, platforms);
    CHECK(player.position().y < 2.2F);
    CHECK_FALSE(player.grounded());

    for (int i = 0; i < 200; ++i)
        player.update(0.01F, 0.0F, false, platforms);
    CHECK(player.grounded());
    CHECK(player.position().y == Approx(0.95F));

    for (int i = 0; i < 200; ++i)
        player.update(0.01F, 1.0F, false, platforms);
    CHECK(player.grounded());
    CHECK(player.position().y == Approx(2.2F));
}

TEST_CASE("Platformer cannot jump again in midair", "[demo][platformer]")
{
    const std::vector<demo::PlatformBox> platforms{{{0.0F, 2.8F}, {12.0F, 0.3F}}};
    demo::PlatformerMovement player{{0.0F, 2.2F}, {0.9F, 0.9F}};
    demo::PlatformerMovement reference{{0.0F, 2.2F}, {0.9F, 0.9F}};
    player.update(0.05F, 0.0F, true, platforms);
    reference.update(0.05F, 0.0F, true, platforms);
    player.update(0.05F, 0.0F, true, platforms);
    reference.update(0.05F, 0.0F, false, platforms);
    CHECK(player.position().y == Approx(reference.position().y));
}

TEST_CASE("Platformer lands on the highest crossed platform", "[demo][platformer]")
{
    const std::vector<demo::PlatformBox> platforms{
        {{0.0F, 1.2F}, {2.0F, 0.2F}},
        {{0.0F, 0.9F}, {2.0F, 0.2F}},
    };
    demo::PlatformerMovement player{{0.0F, 0.0F}, {0.5F, 0.5F}};
    for (int i = 0; i < 100; ++i)
        player.update(0.05F, 0.0F, false, platforms);
    CHECK(player.grounded());
    CHECK(player.position().y == Approx(0.55F));
}

TEST_CASE("The demo platforms can be reached in sequence", "[demo][platformer]")
{
    const std::vector<demo::PlatformBox> platforms{
        {{0.0F, 2.8F}, {12.0F, 0.3F}},
        {{-2.7F, 1.65F}, {1.8F, 0.25F}},
        {{0.0F, 0.65F}, {1.8F, 0.25F}},
        {{2.7F, -0.35F}, {1.8F, 0.25F}},
    };
    demo::PlatformerMovement player{{-4.8F, 2.2F}, {0.9F, 0.9F}};
    for (int frame = 0; frame < 60; ++frame)
        player.update(1.0F / 60.0F, 0.0F, false, platforms);
    REQUIRE(player.grounded());
    CHECK(player.position().y == Approx(2.2F));
    for (std::size_t platform = 1; platform < platforms.size(); ++platform)
    {
        player.update(1.0F / 60.0F, 1.0F, true, platforms);
        for (int frame = 0; frame < 120 && !player.grounded(); ++frame)
            player.update(1.0F / 60.0F, 1.0F, false, platforms);
        REQUIRE(player.grounded());
        CHECK(player.position().y == Approx(platforms[platform].center.y - platforms[platform].size.y * 0.5F - 0.45F));
    }
}
