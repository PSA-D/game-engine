#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace engine
{
    class GameLoop;

    // Een tijdkanaal per systeem. Elk kanaal heeft een eigen tijdschaal, zodat systemen los van elkaar
    // te versnellen, vertragen of pauzeren zijn (bijvoorbeeld gameplay in slow motion, audio op normale snelheid).
    enum class TimeChannel : std::uint8_t
    {
        Gameplay, // scripts (BehaviourScripts); dit is ook wat getDeltaTime() zonder kanaal geeft
        Physics,
        Animation,
        Audio,
        AI,

        Count, // geen kanaal, maar het aantal kanalen; houd dit als laatste waarde
    };

    // Facade voor de tijd van het huidige frame, zoals Time in Unity.
    // De GameLoop zet de tijd aan het begin van elke frame vooruit; de game kan de waarden alleen lezen
    // en de tijdschalen aanpassen.
    //
    // Geschaalde deltaTime van een kanaal = ongeschaalde deltaTime x globale schaal x kanaalschaal.
    // Een tijdschaal aanpassen werkt meteen: getTimeScale() geeft direct de nieuwe waarde.
    // De deltaTimes worden alleen aan het begin van een frame berekend (advance()). Een nieuwe schaal
    // werkt dus pas vanaf het volgende frame door in getDeltaTime(). Zo krijgen alle systemen binnen
    // één frame dezelfde deltaTime, ook als een script halverwege het frame de schaal verandert.
    class Time
    {
    public:
        static constexpr std::size_t channelCount{static_cast<std::size_t>(TimeChannel::Count)};

        Time() = delete;

        // Globaal
        // Seconden sinds het vorige frame voor de gameplay (kanaal Gameplay).
        [[nodiscard]] static float getDeltaTime() noexcept;

        // Seconden sinds het vorige frame, zonder tijdschaal (voor UI, debug en FPS-meting).
        [[nodiscard]] static float getUnscaledDeltaTime() noexcept;

        [[nodiscard]] static float getTimeScale() noexcept;

        // Schaal voor alle kanalen die hem niet negeren. 0 = pauze, 0.5 = slow motion. Negatief wordt 0.
        static void setTimeScale(float scale) noexcept;

        // Per kanaal
        // TimeChannel::Count is geen kanaal: getters geven dan 0 of false, setters doen niets.
        [[nodiscard]] static float getDeltaTime(TimeChannel channel) noexcept;

        [[nodiscard]] static float getTimeScale(TimeChannel channel) noexcept;

        // Extra schaal voor één kanaal, bovenop de globale schaal. Standaard 1. Negatief wordt 0.
        static void setTimeScale(TimeChannel channel, float scale) noexcept;

        [[nodiscard]] static bool isIgnoringTimeScale(TimeChannel channel) noexcept;

        // true: dit kanaal trekt zich niets aan van de globale schaal (alleen de eigen kanaalschaal telt).
        static void setIgnoreTimeScale(TimeChannel channel, bool ignore) noexcept;

        // Totalen
        // Opgetelde geschaalde tijd van het kanaal Gameplay. Staat stil bij timeScale 0.
        [[nodiscard]] static float getTime() noexcept;

        // Opgetelde echte tijd sinds de start. Loopt ook door bij timeScale 0.
        [[nodiscard]] static float getUnscaledTime() noexcept;

        // Aantal frames dat de GameLoop gestart is.
        [[nodiscard]] static std::uint64_t getFrameCount() noexcept;

    private:
        friend class GameLoop;
        friend struct TimeTestAccess;

        // Zet de tijd één frame vooruit. Alleen de GameLoop mag dit.
        static void advance(float frameDeltaTime) noexcept;

        // Zet alles terug naar de beginwaarden.
        static void reset() noexcept;

        [[nodiscard]] static bool isChannel(TimeChannel channel) noexcept;
        [[nodiscard]] static std::size_t indexOf(TimeChannel channel) noexcept;
        [[nodiscard]] static float effectiveScale(TimeChannel channel) noexcept;

        static float unscaledDeltaTime;
        static float timeScale;
        static std::array<float, channelCount> channelScales;
        static std::array<bool, channelCount> channelIgnoresTimeScale;
        static std::array<float, channelCount> channelDeltaTimes;

        static float time;
        static float unscaledTime;
        static std::uint64_t frameCount;
    };
} // namespace engine
