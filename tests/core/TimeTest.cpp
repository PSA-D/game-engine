// Laag: UNIT. Time zonder GameLoop: de tijd wordt met de hand vooruitgezet via TimeTestAccess.
// De waarden (0.015625 = 1/64, 0.5, 0.25, ...) passen exact in een float.

#include "facades/Time.h"

#include "TimeTestAccess.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cstddef>

namespace engine
{
    namespace
    {
        constexpr float frame{0.015625F}; // 1/64 s
    } // namespace

    // ── Globale tijdschaal ──────────────────────────────────────────────────

    TEST_CASE("Time geeft bij tijdschaal 1 dezelfde geschaalde en ongeschaalde deltaTime", "[unit][core]")
    {
        TimeTestAccess::reset();

        TimeTestAccess::advance(0.016F);

        CHECK(Time::getDeltaTime() == Catch::Approx(0.016F));
        CHECK(Time::getUnscaledDeltaTime() == Catch::Approx(0.016F));
    }

    TEST_CASE("Time schaalt deltaTime met de tijdschaal, maar unscaledDeltaTime niet", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.5F);

        TimeTestAccess::advance(0.02F);

        CHECK(Time::getTimeScale() == Catch::Approx(0.5F));
        CHECK(Time::getDeltaTime() == Catch::Approx(0.01F));
        CHECK(Time::getUnscaledDeltaTime() == Catch::Approx(0.02F));
    }

    TEST_CASE("Time met tijdschaal 0 (pauze) geeft deltaTime 0", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.0F);

        TimeTestAccess::advance(0.016F);

        CHECK(Time::getDeltaTime() == 0.0F);
        CHECK(Time::getUnscaledDeltaTime() == Catch::Approx(0.016F));
    }

    TEST_CASE("Time maakt van een negatieve tijdschaal 0", "[unit][core]")
    {
        TimeTestAccess::reset();

        Time::setTimeScale(-2.0F);
        CHECK(Time::getTimeScale() == 0.0F);

        Time::setTimeScale(TimeChannel::Physics, -1.0F);
        CHECK(Time::getTimeScale(TimeChannel::Physics) == 0.0F);
    }

    TEST_CASE("Time: een nieuwe tijdschaal geldt pas vanaf het volgende frame", "[unit][core]")
    {
        TimeTestAccess::reset();
        TimeTestAccess::advance(frame);

        Time::setTimeScale(0.5F); // bijvoorbeeld vanuit een script, midden in het frame

        CHECK(Time::getDeltaTime() == frame);

        TimeTestAccess::advance(frame);
        CHECK(Time::getDeltaTime() == frame * 0.5F);
    }

    // ── Kanalen ─────────────────────────────────────────────────────────────

    TEST_CASE("Time: elk kanaal volgt standaard de globale tijdschaal", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.5F);

        TimeTestAccess::advance(frame);

        CHECK(Time::getDeltaTime(TimeChannel::Gameplay) == frame * 0.5F);
        CHECK(Time::getDeltaTime(TimeChannel::Physics) == frame * 0.5F);
        CHECK(Time::getDeltaTime(TimeChannel::Animation) == frame * 0.5F);
        CHECK(Time::getDeltaTime(TimeChannel::Audio) == frame * 0.5F);
        CHECK(Time::getDeltaTime(TimeChannel::AI) == frame * 0.5F);
    }

    TEST_CASE("Time: getDeltaTime() zonder kanaal is het kanaal Gameplay", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(TimeChannel::Gameplay, 0.25F);

        TimeTestAccess::advance(frame);

        CHECK(Time::getDeltaTime() == frame * 0.25F);
        CHECK(Time::getDeltaTime() == Time::getDeltaTime(TimeChannel::Gameplay));
    }

    TEST_CASE("Time: de schaal van één kanaal laat de andere kanalen ongemoeid", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(TimeChannel::Physics, 0.5F);

        TimeTestAccess::advance(frame);

        CHECK(Time::getDeltaTime(TimeChannel::Physics) == frame * 0.5F);
        CHECK(Time::getDeltaTime(TimeChannel::Gameplay) == frame);
        CHECK(Time::getDeltaTime(TimeChannel::Audio) == frame);
        CHECK(Time::getTimeScale() == 1.0F);
    }

    TEST_CASE("Time: kanaalschaal en globale schaal worden vermenigvuldigd", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.5F);
        Time::setTimeScale(TimeChannel::Animation, 0.5F);

        TimeTestAccess::advance(frame);

        CHECK(Time::getDeltaTime(TimeChannel::Animation) == frame * 0.25F);
    }

    TEST_CASE("Time: slow motion voor de gameplay terwijl audio normaal doorspeelt", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.25F);
        Time::setIgnoreTimeScale(TimeChannel::Audio, true);

        TimeTestAccess::advance(frame);

        CHECK(Time::isIgnoringTimeScale(TimeChannel::Audio));
        CHECK(Time::getDeltaTime(TimeChannel::Audio) == frame);
        CHECK(Time::getDeltaTime(TimeChannel::Gameplay) == frame * 0.25F);
        CHECK(Time::getDeltaTime(TimeChannel::Physics) == frame * 0.25F);
    }

    TEST_CASE("Time: een kanaal dat de globale schaal negeert, loopt door bij pauze", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.0F);
        Time::setIgnoreTimeScale(TimeChannel::Audio, true);

        TimeTestAccess::advance(frame);

        CHECK(Time::getDeltaTime(TimeChannel::Audio) == frame);
        CHECK(Time::getDeltaTime(TimeChannel::Gameplay) == 0.0F);
    }

    TEST_CASE("Time: een kanaal dat de globale schaal negeert, houdt zijn eigen kanaalschaal", "[unit][core]")
    {
        TimeTestAccess::reset();
        Time::setTimeScale(0.25F);
        Time::setIgnoreTimeScale(TimeChannel::Audio, true);
        Time::setTimeScale(TimeChannel::Audio, 0.5F);

        TimeTestAccess::advance(frame);

        CHECK(Time::getDeltaTime(TimeChannel::Audio) == frame * 0.5F);
    }

    TEST_CASE("Time: elk kanaal begint met schaal 1 en volgt de globale schaal", "[unit][core]")
    {
        TimeTestAccess::reset();

        for (std::size_t i = 0; i < Time::channelCount; ++i)
        {
            const auto channel = static_cast<TimeChannel>(i);
            CHECK(Time::getTimeScale(channel) == 1.0F);
            CHECK_FALSE(Time::isIgnoringTimeScale(channel));
        }
    }

    TEST_CASE("Time: TimeChannel::Count is geen kanaal en wordt genegeerd", "[unit][core]")
    {
        TimeTestAccess::reset();

        Time::setTimeScale(TimeChannel::Count, 0.5F);
        Time::setIgnoreTimeScale(TimeChannel::Count, true);
        TimeTestAccess::advance(frame);

        CHECK(Time::getTimeScale(TimeChannel::Count) == 0.0F);
        CHECK_FALSE(Time::isIgnoringTimeScale(TimeChannel::Count));
        CHECK(Time::getDeltaTime(TimeChannel::Count) == 0.0F);
        CHECK(Time::getDeltaTime() == frame); // de echte kanalen zijn niet geraakt
    }

    // ── Totalen ─────────────────────────────────────────────────────────────

    TEST_CASE("Time telt de tijd en het aantal frames op", "[unit][core]")
    {
        TimeTestAccess::reset();

        TimeTestAccess::advance(0.25F);
        TimeTestAccess::advance(0.25F);

        CHECK(Time::getTime() == 0.5F);
        CHECK(Time::getUnscaledTime() == 0.5F);
        CHECK(Time::getFrameCount() == 2);
    }

    TEST_CASE("Time: bij pauze staat getTime() stil, maar getUnscaledTime() loopt door", "[unit][core]")
    {
        TimeTestAccess::reset();
        TimeTestAccess::advance(0.25F);

        Time::setTimeScale(0.0F);
        TimeTestAccess::advance(0.25F);

        CHECK(Time::getTime() == 0.25F);
        CHECK(Time::getUnscaledTime() == 0.5F);
    }

    TEST_CASE("Time: reset zet alles terug naar de beginwaarden", "[unit][core]")
    {
        Time::setTimeScale(0.5F);
        Time::setTimeScale(TimeChannel::AI, 2.0F);
        Time::setIgnoreTimeScale(TimeChannel::Audio, true);
        TimeTestAccess::advance(0.25F);

        TimeTestAccess::reset();

        CHECK(Time::getTimeScale() == 1.0F);
        CHECK(Time::getTimeScale(TimeChannel::AI) == 1.0F);
        CHECK_FALSE(Time::isIgnoringTimeScale(TimeChannel::Audio));
        CHECK(Time::getDeltaTime() == 0.0F);
        CHECK(Time::getTime() == 0.0F);
        CHECK(Time::getFrameCount() == 0);
    }
} // namespace engine
