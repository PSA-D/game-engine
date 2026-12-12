#include "subsystems/animation/Tween.h"

#include "runtime/GameObject.h"
#include "utils/Easing.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using engine::Easing;
using engine::subsystems::Tween;

TEST_CASE("Tween starts unfinished", "[animation]")
{
    Tween<float> tween(0.0F, 10.0F, nullptr, 1.0F, Easing::Linear, [](const float&) {});

    REQUIRE_FALSE(tween.isFinished());
}

TEST_CASE("Tween interpolates value during update", "[animation]")
{
    float value = 0.0F;

    Tween<float> tween(0.0F, 10.0F, nullptr, 1.0F, Easing::Linear, [&value](const float& current) { value = current; });

    tween.update(0.5F);

    REQUIRE(value == Catch::Approx(5.0F));
}

TEST_CASE("Tween finishes after reaching duration", "[animation]")
{
    Tween<float> tween(0.0F, 10.0F, nullptr, 1.0F, Easing::Linear, [](const float&) {});

    tween.update(1.0F);

    REQUIRE(tween.isFinished());
}

TEST_CASE("Tween completion callback is invoked", "[animation]")
{
    bool completed = false;

    Tween<float> tween(
        0.0F, 10.0F, nullptr, 1.0F, Easing::Linear, [](const float&) {}, [&completed]() { completed = true; });

    tween.update(1.0F);

    REQUIRE(completed);
}

TEST_CASE("Tween completion callback is invoked only once", "[animation]")
{
    int callCount = 0;

    Tween<float> tween(
        0.0F, 10.0F, nullptr, 1.0F, Easing::Linear, [](const float&) {}, [&callCount]() { ++callCount; });

    tween.update(1.0F);
    tween.update(1.0F);
    tween.update(1.0F);

    REQUIRE(callCount == 1);
}

TEST_CASE("Tween reaches final value after completion", "[animation]")
{
    float value = 0.0F;

    Tween<float> tween(
        0.0F, 100.0F, nullptr, 1.0F, Easing::Linear, [&value](const float& current) { value = current; });

    tween.update(2.0F);

    REQUIRE(value == Catch::Approx(100.0F));
}

TEST_CASE("Zero duration tween completes immediately", "[animation]")
{
    float value = 0.0F;

    Tween<float> tween(0.0F, 10.0F, nullptr, 0.0F, Easing::Linear, [&value](const float& current) { value = current; });

    tween.update(0.016F);

    REQUIRE(tween.isFinished());
    REQUIRE(value == Catch::Approx(10.0F));
}

TEST_CASE("Tween stores target", "[animation]")
{
    engine::GameObject* target = reinterpret_cast<engine::GameObject*>(0x1234);

    Tween<float> tween(0.0F, 1.0F, target, 1.0F, Easing::Linear, [](const float&) {});

    REQUIRE(tween.getTarget() == target);
}

TEST_CASE("Tween supports multiple updates", "[animation]")
{
    float value = 0.0F;

    Tween<float> tween(0.0F, 20.0F, nullptr, 2.0F, Easing::Linear, [&value](const float& current) { value = current; });

    tween.update(0.5F);
    tween.update(0.5F);

    REQUIRE(value == Catch::Approx(10.0F));
    REQUIRE_FALSE(tween.isFinished());

    tween.update(1.0F);

    REQUIRE(value == Catch::Approx(20.0F));
    REQUIRE(tween.isFinished());
}
