#pragma once

#include "utils/Vector2.h"

#include <algorithm>
#include <vector>

namespace demo
{
    struct PlatformBox
    {
        engine::Vector2 center;
        engine::Vector2 size;
    };

    class PlatformerMovement
    {
    public:
        PlatformerMovement(engine::Vector2 position, engine::Vector2 size)
            : position_(position)
            , size_(size)
        {
        }

        void update(float dt, float direction, bool jumpPressed, const std::vector<PlatformBox>& platforms)
        {
            dt = std::clamp(dt, 0.0F, 0.05F);
            direction = std::clamp(direction, -1.0F, 1.0F);
            if (jumpPressed && grounded_)
            {
                verticalSpeed_ = -7.0F;
                grounded_ = false;
            }

            const float previousBottom = position_.y + size_.y * 0.5F;
            position_.x = std::clamp(position_.x + direction * 3.5F * dt, -5.5F, 5.5F);
            verticalSpeed_ += 16.0F * dt;
            position_.y += verticalSpeed_ * dt;
            grounded_ = false;

            if (verticalSpeed_ >= 0.0F)
            {
                const float nextBottom = position_.y + size_.y * 0.5F;
                float landingY = nextBottom;
                for (const auto& platform : platforms)
                {
                    const float platformTop = platform.center.y - platform.size.y * 0.5F;
                    const bool overlapsX = position_.x + size_.x * 0.5F > platform.center.x - platform.size.x * 0.5F &&
                                           position_.x - size_.x * 0.5F < platform.center.x + platform.size.x * 0.5F;
                    constexpr float landingTolerance = 0.0001F;
                    if (overlapsX && previousBottom <= platformTop + landingTolerance &&
                        nextBottom >= platformTop - landingTolerance &&
                        (!grounded_ || platformTop < landingY))
                    {
                        landingY = platformTop;
                        grounded_ = true;
                    }
                }

                if (grounded_)
                {
                    position_.y = landingY - size_.y * 0.5F;
                    verticalSpeed_ = 0.0F;
                }
            }
        }

        [[nodiscard]] engine::Vector2 position() const noexcept { return position_; }
        [[nodiscard]] bool grounded() const noexcept { return grounded_; }

    private:
        engine::Vector2 position_;
        engine::Vector2 size_;
        float verticalSpeed_{0.0F};
        bool grounded_{true};
    };
} // namespace demo
