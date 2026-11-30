// Laag: UNIT. De facade zonder draaiende engine: er is geen subsysteem gekoppeld, dus ook
// geen bestanden. Elke aanroep moet netjes mislukken.

#include "facades/Persistence.h"

#include <catch2/catch_test_macros.hpp>

namespace engine
{

    class PersistenceTestAccess
    {
    public:
        static void setSystem(subsystems::PersistenceSubsystem* subsystem)
        {
            Persistence::setSystem(subsystem);
        }
    };
    TEST_CASE("Zonder draaiende engine mislukt elke aanroep netjes", "[unit][persistence]")
    {
        PersistenceTestAccess::setSystem(nullptr);
        const Level level("Level");

        CHECK_FALSE(Persistence::saveGame("slot1", DataNode(1)));
        CHECK_FALSE(Persistence::loadGame("slot1").has_value());
        CHECK_FALSE(Persistence::hasSave("slot1"));
        CHECK_FALSE(Persistence::deleteSave("slot1"));
        CHECK(Persistence::listSaves().empty());
        CHECK_FALSE(Persistence::saveLevel("level1", level));
        CHECK(Persistence::loadLevel("level1") == nullptr);
    }
} // namespace engine
