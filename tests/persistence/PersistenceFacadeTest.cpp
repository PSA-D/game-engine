// Laag: UNIT.
// De facade zonder gekoppeld subsysteem.
// Aanroepen moeten een logic_error gooien.

#include "facades/PersistenceFacade.h"

#include "core/facades/PersistenceFacadeBinding.h"

#include <catch2/catch_test_macros.hpp>

namespace engine
{
    TEST_CASE("PersistenceFacade zonder binding gooit een exception", "[unit][persistence]")
    {
        unbindPersistenceFacade();

        const Level level("Level");

        CHECK_THROWS_AS(PersistenceFacade::saveGame("slot1", DataNode(1)), std::logic_error);

        CHECK_THROWS_AS(PersistenceFacade::loadGame("slot1"), std::logic_error);

        CHECK_THROWS_AS(PersistenceFacade::hasSave("slot1"), std::logic_error);

        CHECK_THROWS_AS(PersistenceFacade::deleteSave("slot1"), std::logic_error);

        CHECK_THROWS_AS(PersistenceFacade::listSaves(), std::logic_error);

        CHECK_THROWS_AS(PersistenceFacade::saveLevel("level1", level), std::logic_error);

        CHECK_THROWS_AS(PersistenceFacade::loadLevel("level1"), std::logic_error);
    }
} // namespace engine
