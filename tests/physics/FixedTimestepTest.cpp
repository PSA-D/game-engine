// Laag: UNIT. FixedTimestep zonder physicswereld.
// De waarden (0.25, 0.5, ...) passen exact in een float, zodat afronding de tests niet beïnvloedt.

#include "subsystems/physics/FixedTimestep.h"

#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

namespace engine::subsystems
{
    namespace
    {
        // Telt hoeveel stappen er nu genomen kunnen worden, zoals PhysicsSubsystem::update dat doet.
        int countSteps(FixedTimestep& timestep)
        {
            int steps{0};
            while (timestep.shouldStep())
            {
                timestep.consumeStep();
                ++steps;
            }
            return steps;
        }
    } // namespace

    TEST_CASE("FixedTimestep geeft de ingestelde step terug", "[unit][physics]")
    {
        const FixedTimestep timestep{0.25F, 1.0F};

        CHECK(timestep.getStep() == 0.25F);
    }

    TEST_CASE("FixedTimestep stapt niet zolang er minder dan één step is opgespaard", "[unit][physics]")
    {
        FixedTimestep timestep{0.25F, 1.0F};

        CHECK_FALSE(timestep.shouldStep());

        timestep.accumulate(0.125F);

        CHECK_FALSE(timestep.shouldStep());
    }

    TEST_CASE("FixedTimestep stapt één keer bij precies één step", "[unit][physics]")
    {
        FixedTimestep timestep{0.25F, 1.0F};

        timestep.accumulate(0.25F);

        CHECK(countSteps(timestep) == 1);
        CHECK_FALSE(timestep.shouldStep());
    }

    TEST_CASE("FixedTimestep stapt twee keer bij een frame van twee steps", "[unit][physics]")
    {
        FixedTimestep timestep{0.25F, 1.0F};

        timestep.accumulate(0.5F);

        CHECK(countSteps(timestep) == 2);
    }

    TEST_CASE("FixedTimestep bewaart de rest van een frame voor het volgende frame", "[unit][physics]")
    {
        FixedTimestep timestep{0.25F, 1.0F};

        timestep.accumulate(0.375F); // 1,5 step
        CHECK(countSteps(timestep) == 1);

        timestep.accumulate(0.125F); // rest 0,5 step + 0,5 step = 1 step
        CHECK(countSteps(timestep) == 1);
    }

    TEST_CASE("FixedTimestep kapt de opgespaarde tijd af op maxAccumulated", "[unit][physics]")
    {
        FixedTimestep timestep{0.25F, 1.0F};

        timestep.accumulate(10.0F);

        CHECK(countSteps(timestep) == 4);
    }

    TEST_CASE("FixedTimestep negeert een negatieve frametijd", "[unit][physics]")
    {
        FixedTimestep timestep{0.25F, 1.0F};

        timestep.accumulate(0.25F);
        timestep.accumulate(-1.0F);

        CHECK(countSteps(timestep) == 1);
    }

    TEST_CASE("FixedTimestep weigert een step van 0 of kleiner", "[unit][physics]")
    {
        CHECK_THROWS_AS(FixedTimestep(0.0F, 1.0F), std::invalid_argument);
        CHECK_THROWS_AS(FixedTimestep(-0.25F, 1.0F), std::invalid_argument);
    }

    TEST_CASE("FixedTimestep weigert een maxAccumulated kleiner dan de step", "[unit][physics]")
    {
        CHECK_THROWS_AS(FixedTimestep(0.5F, 0.25F), std::invalid_argument);
    }
} // namespace engine::subsystems
