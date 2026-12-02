// Laag: UNIT. Alleen AnimationSubsystem, met een nep-tween. Geen bestanden of backends.

#include "subsystems/animation/AnimationSubsystem.h"

#include "assets/AssetManager.h"
#include "runtime/GameObject.h"
#include "runtime/Region.h"
#include "runtime/Scene.h"
#include "subsystems/animation/ITween.h"
#include "subsystems/animation/TweenHandle.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <functional>
#include <memory>
#include <vector>

namespace engine::subsystems
{
    namespace
    {
        using Catch::Approx;

        // Wat een nep-tween meldt aan de test.
        // De test bezit dit en de tween houdt alleen een verwijzing,
        // zodat de test ook na het vernietigen van de tween nog kan kijken wat er gebeurd is.
        struct Probe
        {
            int updates{0};
            float elapsed{0.0F};
            bool destroyed{false};
            std::function<void()> onUpdate; // wordt aangeroepen tijdens update()
        };

        class FakeTween final : public ITween
        {
        public:
            FakeTween(Probe& probeToFill, const engine::GameObject* targetObject, float tweenDuration)
                : probe(probeToFill)
                , target(targetObject)
                , duration(tweenDuration)
            {
            }

            ~FakeTween() override
            {
                probe.destroyed = true;
            }

            void update(float deltaTime) override
            {
                ++probe.updates;
                probe.elapsed += deltaTime;
                elapsed += deltaTime;
                if (probe.onUpdate)
                    probe.onUpdate();
            }

            [[nodiscard]] bool isFinished() const override
            {
                return elapsed >= duration;
            }

            [[nodiscard]] const engine::GameObject* getTarget() const override
            {
                return target;
            }

        private:
            Probe& probe;
            const engine::GameObject* target;
            float duration;
            float elapsed{0.0F};
        };

        // Een subsysteem met een scene en twee GameObjects om tweens aan te hangen.
        struct Fixture
        {
            assets::AssetManager assetManager;
            AnimationSubsystem subsystem{assetManager};
            Scene scene{1, "Test"};
            Region region{"Test"};
            engine::GameObject& player = region.createGameObject("Player");
            engine::GameObject& enemy = region.createGameObject("Enemy");

            TweenHandle add(Probe& probe, const engine::GameObject* target = nullptr, float duration = 1.0F)
            {
                return subsystem.addTween(std::make_unique<FakeTween>(probe, target, duration));
            }

            void update(float deltaTime)
            {
                subsystem.update(deltaTime, scene);
            }
        };
    } // namespace

    // ---- Toevoegen ----

    TEST_CASE("addTween geeft een geldige handle", "[unit][animation]")
    {
        Fixture f;
        Probe probe;

        const TweenHandle handle = f.add(probe);

        CHECK(handle.id != 0);
        CHECK(handle.generation != 0);
    }

    TEST_CASE("addTween met nullptr geeft een ongeldige handle", "[unit][animation]")
    {
        Fixture f;

        const TweenHandle handle = f.subsystem.addTween(nullptr);

        CHECK(handle.id == 0);
    }

    TEST_CASE("Elke tween krijgt een eigen handle", "[unit][animation]")
    {
        Fixture f;
        Probe first;
        Probe second;

        const TweenHandle firstHandle = f.add(first);
        const TweenHandle secondHandle = f.add(second);

        CHECK(firstHandle.id != secondHandle.id);
    }

    // ---- Bijwerken ----

    TEST_CASE("update zonder tweens crasht niet", "[unit][animation]")
    {
        Fixture f;

        CHECK_NOTHROW(f.update(0.016F));
    }

    TEST_CASE("update laat elke tween vooruitgaan", "[unit][animation]")
    {
        Fixture f;
        Probe first;
        Probe second;
        f.add(first);
        f.add(second);

        f.update(0.25F);

        CHECK(first.updates == 1);
        CHECK(second.updates == 1);
        CHECK(first.elapsed == Approx(0.25F));

        f.update(0.25F);

        CHECK(first.updates == 2);
        CHECK(first.elapsed == Approx(0.5F));
    }

    TEST_CASE("Een afgelopen tween wordt vernietigd en niet meer bijgewerkt", "[unit][animation]")
    {
        Fixture f;
        Probe probe;
        f.add(probe, nullptr, 0.5F);

        f.update(0.3F);
        CHECK_FALSE(probe.destroyed); // nog niet klaar

        f.update(0.3F); // samen 0,6: klaar
        CHECK(probe.destroyed);

        const int updatesWhenFinished = probe.updates;
        f.update(0.3F);
        CHECK(probe.updates == updatesWhenFinished);
    }

    TEST_CASE("Een tween die direct klaar is, wordt na één update vernietigd", "[unit][animation]")
    {
        Fixture f;
        Probe probe;
        f.add(probe, nullptr, 0.0F);

        f.update(0.016F);

        CHECK(probe.updates == 1);
        CHECK(probe.destroyed);
    }

    TEST_CASE("Veel tweens worden allemaal bijgewerkt en opgeruimd", "[unit][animation]")
    {
        Fixture f;
        std::vector<Probe> probes(1000);
        for (auto& probe : probes)
            f.add(probe, nullptr, 1.0F);

        f.update(0.5F);
        for (const auto& probe : probes)
        {
            CHECK(probe.updates == 1);
            CHECK_FALSE(probe.destroyed);
        }

        f.update(0.6F); // samen 1,1: allemaal klaar
        for (const auto& probe : probes)
            CHECK(probe.destroyed);
    }

    // ---- Verwijderen met een handle ----

    TEST_CASE("removeTween stopt en vernietigt de tween", "[unit][animation]")
    {
        Fixture f;
        Probe probe;
        const TweenHandle handle = f.add(probe);

        f.subsystem.removeTween(handle);

        CHECK(probe.destroyed);
        f.update(0.1F);
        CHECK(probe.updates == 0);
    }

    TEST_CASE("removeTween met een ongeldige handle doet niets", "[unit][animation]")
    {
        Fixture f;
        Probe probe;
        const TweenHandle handle = f.add(probe);

        f.subsystem.removeTween(TweenHandle{});                           // id 0
        f.subsystem.removeTween(TweenHandle{.id = 999, .generation = 1}); // bestaat niet
        f.subsystem.removeTween(
            TweenHandle{.id = handle.id, .generation = handle.generation + 1}); // verkeerde generation

        CHECK_FALSE(probe.destroyed);
        f.update(0.1F);
        CHECK(probe.updates == 1);
    }

    TEST_CASE("Een vrijgekomen plek wordt hergebruikt met een nieuwe generation", "[unit][animation]")
    {
        Fixture f;
        Probe first;
        Probe second;
        const TweenHandle firstHandle = f.add(first);
        f.subsystem.removeTween(firstHandle);

        const TweenHandle secondHandle = f.add(second);

        CHECK(secondHandle.id == firstHandle.id);
        CHECK(secondHandle.generation != firstHandle.generation);
    }

    TEST_CASE("Een verouderde handle verwijdert een andere tween niet", "[unit][animation]")
    {
        Fixture f;
        Probe first;
        Probe second;
        const TweenHandle oldHandle = f.add(first);
        f.subsystem.removeTween(oldHandle);
        const TweenHandle newHandle = f.add(second);

        f.subsystem.removeTween(oldHandle);

        CHECK_FALSE(second.destroyed);
        f.update(0.1F);
        CHECK(second.updates == 1);

        f.subsystem.removeTween(newHandle);
        CHECK(second.destroyed);
    }

    TEST_CASE("De handle van een afgelopen tween doet niets", "[unit][animation]")
    {
        Fixture f;
        Probe finished;
        Probe next;
        const TweenHandle finishedHandle = f.add(finished, nullptr, 0.1F);
        f.update(0.2F);
        REQUIRE(finished.destroyed);

        f.subsystem.removeTween(finishedHandle);
        f.add(next);
        f.subsystem.removeTween(finishedHandle);

        CHECK_FALSE(next.destroyed);
    }

    // ---- Verwijderen per GameObject ----

    TEST_CASE("removeTweensOf verwijdert alleen de tweens van dat object", "[unit][animation]")
    {
        Fixture f;
        Probe playerOne;
        Probe playerTwo;
        Probe enemyOne;
        Probe noTarget;
        f.add(playerOne, &f.player);
        f.add(playerTwo, &f.player);
        f.add(enemyOne, &f.enemy);
        f.add(noTarget, nullptr);

        f.subsystem.removeTweensOf(f.player);

        CHECK(playerOne.destroyed);
        CHECK(playerTwo.destroyed);
        CHECK_FALSE(enemyOne.destroyed);
        CHECK_FALSE(noTarget.destroyed);

        f.update(0.1F);
        CHECK(enemyOne.updates == 1);
        CHECK(noTarget.updates == 1);
        CHECK(playerOne.updates == 0);
    }

    TEST_CASE("removeTweensOf zonder passende tweens doet niets", "[unit][animation]")
    {
        Fixture f;
        Probe probe;
        f.add(probe, &f.enemy);

        CHECK_NOTHROW(f.subsystem.removeTweensOf(f.player));

        CHECK_FALSE(probe.destroyed);
    }

    // ---- Aanroepen tijdens een update ----

    TEST_CASE("Een tween kan zichzelf verwijderen tijdens zijn update", "[unit][animation][reentrancy]")
    {
        Fixture f;
        Probe probe;
        TweenHandle handle{};
        probe.onUpdate = [&] { f.subsystem.removeTween(handle); };
        handle = f.add(probe, nullptr, 10.0F);

        f.update(0.1F);

        CHECK(probe.destroyed);
        f.update(0.1F);
        CHECK(probe.updates == 1);
    }

    TEST_CASE("Een tween kan een andere tween toevoegen tijdens zijn update", "[unit][animation][reentrancy]")
    {
        Fixture f;
        Probe adder;
        Probe added;
        bool addedOnce = false;
        adder.onUpdate = [&]
        {
            if (!addedOnce)
            {
                addedOnce = true;
                f.add(added, nullptr, 10.0F);
            }
        };
        f.add(adder, nullptr, 10.0F);

        f.update(0.1F);
        f.update(0.1F);

        CHECK(adder.updates == 2);
        CHECK_FALSE(added.destroyed);
        CHECK(added.updates >= 1);
    }

    TEST_CASE("Een tween kan de tweens van een object verwijderen tijdens zijn update", "[unit][animation][reentrancy]")
    {
        Fixture f;
        Probe remover;
        Probe victim;
        remover.onUpdate = [&] { f.subsystem.removeTweensOf(f.player); };
        f.add(remover, nullptr, 10.0F);
        f.add(victim, &f.player, 10.0F);

        f.update(0.1F);

        CHECK(victim.destroyed);
        CHECK_FALSE(remover.destroyed);
    }
} // namespace engine::subsystems
