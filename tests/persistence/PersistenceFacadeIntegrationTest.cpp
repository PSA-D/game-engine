// Laag: INTEGRATIE. Game-code gebruikt alleen de Persistence-facade. Eronder draait een echt
// PersistenceSubsystem met JsonSaveStrategy en echte bestanden, zoals de engine dat koppelt.

#include "LevelTestData.h"
#include "PersistenceTestData.h"
#include "core/ComponentRegistry.h"
#include "core/facades/PersistenceFacadeBinding.h"
#include "facades/PersistenceFacade.h"
#include "subsystems/persistence/JsonSaveStrategy.h"
#include "subsystems/persistence/PersistenceSubsystem.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace engine
{

    namespace
    {
        namespace test = subsystems;

        struct RunningEngine
        {
            subsystems::TestPaths paths;
            ComponentRegistry registry;
            subsystems::PersistenceSubsystem subsystem;

            RunningEngine()
                : subsystem(std::make_unique<subsystems::JsonSaveStrategy>(), paths, registry)
            {
                subsystems::registerTestComponents(registry);
                bindPersistenceFacade(subsystem);
            }

            ~RunningEngine()
            {
                unbindPersistenceFacade();
            }

            RunningEngine(const RunningEngine&) = delete;
            auto operator=(const RunningEngine&) -> RunningEngine& = delete;
            RunningEngine(RunningEngine&&) = delete;
            auto operator=(RunningEngine&&) -> RunningEngine& = delete;
        };

        auto makeSaveData() -> DataNode
        {
            auto items = DataNode::makeArray();
            items.pushToArray(DataNode("sword"));

            auto save = DataNode::makeObject();
            save.set("score", DataNode(120));
            save.set("naam", DataNode("Hero"));
            save.set("items", std::move(items));

            return save;
        }
    } // namespace

    TEST_CASE("Game-code kan een savegame opslaan en laden via de facade", "[integration][persistence]")
    {
        const RunningEngine running;
        const auto save = makeSaveData();

        REQUIRE(PersistenceFacade::saveGame("slot1", save));
        CHECK(PersistenceFacade::hasSave("slot1"));
        const auto loaded = PersistenceFacade::loadGame("slot1");

        REQUIRE(loaded.has_value());
        CHECK(*loaded == save);
        CHECK(loaded->get("score")->tryInt() == 120);
    }

    TEST_CASE("Slots tonen en verwijderen via de facade", "[integration][persistence]")
    {
        const RunningEngine running;
        REQUIRE(PersistenceFacade::saveGame("b", makeSaveData()));
        REQUIRE(PersistenceFacade::saveGame("a", makeSaveData()));

        CHECK(PersistenceFacade::listSaves() == std::vector<std::string>{"a", "b"});

        CHECK(PersistenceFacade::deleteSave("a"));
        CHECK_FALSE(PersistenceFacade::hasSave("a"));
        CHECK(PersistenceFacade::listSaves() == std::vector<std::string>{"b"});
    }

    TEST_CASE("Een level opslaan en laden via de facade", "[integration][persistence]")
    {
        const RunningEngine running;
        const auto original = test::buildSampleLevel();

        REQUIRE(PersistenceFacade::saveLevel("level1", *original));
        const auto loaded = PersistenceFacade::loadLevel("level1");

        REQUIRE(loaded != nullptr);
        CHECK(test::snapshot(*loaded) == test::snapshot(*original));
    }

    TEST_CASE("Na het stoppen van de engine is de facade niet meer bruikbaar", "[integration][persistence]")
    {
        {
            const RunningEngine running;
            REQUIRE(PersistenceFacade::saveGame("slot1", makeSaveData()));
        }

        CHECK_THROWS_AS(PersistenceFacade::loadGame("slot1"), std::logic_error);
    }
} // namespace engine
