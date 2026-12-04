// Laag: UNIT. De facade zonder draaiende engine: er is geen subsysteem gekoppeld, dus ook
// geen bestanden. Elke aanroep moet netjes mislukken.

#include "facades/PersistenceFacade.h"

#include <catch2/catch_test_macros.hpp>

namespace engine
{

    class PersistenceTestAccess
    {
    public:
        static void setSystem(subsystems::PersistenceSubsystem* subsystem)
        {
            PersistenceFacade::setSystem(subsystem);
        }
    };
    TEST_CASE("Zonder draaiende engine mislukt elke aanroep netjes", "[unit][persistence]")
    {
        PersistenceTestAccess::setSystem(nullptr);
        const Level level("Level");

        CHECK_FALSE(PersistenceFacade::saveGame("slot1", DataNode(1)));
        CHECK_FALSE(PersistenceFacade::loadGame("slot1").has_value());
        CHECK_FALSE(PersistenceFacade::hasSave("slot1"));
        CHECK_FALSE(PersistenceFacade::deleteSave("slot1"));
        CHECK(PersistenceFacade::listSaves().empty());
        CHECK_FALSE(PersistenceFacade::saveLevel("level1", level));
        CHECK(PersistenceFacade::loadLevel("level1") == nullptr);
    }
} // namespace engine
