#pragma once

#include "core/IGameLoopPhases.h"
#include "facades/Time.h"

#include <string>
#include <vector>

namespace engine::test
{
    // Testdubbel voor IGameLoopPhases: houdt bij welke fasen in welke volgorde worden aangeroepen,
    // en welke tijd de gameplay-fase te zien krijgt. Kan vanaf een bepaald frame om stoppen vragen.
    class SpyLoopPhases final : public IGameLoopPhases
    {
    public:
        // Bij welke aanroep van input() (1 = eerste frame) isQuitRequested() true wordt. 0 = nooit.
        int quitAtFrame{0};

        std::vector<std::string> calls;
        std::vector<float> gameplayDeltaTimes;
        std::vector<float> gameplayUnscaledDeltaTimes;

        void input() override
        {
            ++inputCount;
            calls.emplace_back("input");
        }

        [[nodiscard]] bool isQuitRequested() const override
        {
            return quitAtFrame > 0 && inputCount >= quitAtFrame;
        }

        void gameplay() override
        {
            calls.emplace_back("gameplay");
            gameplayDeltaTimes.push_back(Time::getDeltaTime());
            gameplayUnscaledDeltaTimes.push_back(Time::getUnscaledDeltaTime());
        }

        void render() override
        {
            calls.emplace_back("render");
        }

        void present() override
        {
            calls.emplace_back("present");
        }

        // Hoe vaak een fase is aangeroepen.
        [[nodiscard]] int count(const std::string& phase) const
        {
            int result{0};
            for (const std::string& call : calls)
            {
                if (call == phase)
                    ++result;
            }
            return result;
        }

    private:
        int inputCount{0};
    };
} // namespace engine::test
