#include "subsystems/assets/AnimationClip.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

using Catch::Approx;
using engine::Rect;
using engine::TextureHandle;
using engine::subsystems::assets::AnimationClip;
using engine::subsystems::assets::SpriteSheet;

namespace
{
    // Adjust constructor arguments if SpriteSheet takes different parameters (e.g. texture, frameSize, columns)
    SpriteSheet makeTestSheet()
    {
        return SpriteSheet{TextureHandle{1, 1}, {32.0f, 32.0f}, 4};
    }
} // namespace

TEST_CASE("AnimationClip exposes metadata and total duration accurately", "[AnimationClip]")
{
    AnimationClip clip{"Walk", makeTestSheet(), 2, 4, 0.25f, true};

    REQUIRE(clip.getName() == "Walk");
    REQUIRE(clip.getFrameCount() == 4);
    REQUIRE(clip.getFrameDuration() == Approx(0.25f));
    REQUIRE(clip.getDuration() == Approx(1.0f));
    REQUIRE(clip.isLooping());
    REQUIRE(clip.getTexture() == TextureHandle{1, 1});
}

TEST_CASE("AnimationClip calculates frame indices for non-looping clips", "[AnimationClip]")
{
    // startFrame = 2, frameCount = 4 -> frames are 2, 3, 4, 5 (each 0.1s)
    AnimationClip clip{"Jump", makeTestSheet(), 2, 4, 0.1f, false};

    REQUIRE(clip.getFrame(0.0f) == 2);
    REQUIRE(clip.getFrame(0.09f) == 2);
    REQUIRE(clip.getFrame(0.10f) == 3);
    REQUIRE(clip.getFrame(0.25f) == 4);
    REQUIRE(clip.getFrame(0.35f) == 5);

    // Clamps to final frame (startFrame + frameCount - 1 = 5) once past duration
    REQUIRE(clip.getFrame(0.40f) == 5);
    REQUIRE(clip.getFrame(5.0f) == 5);
}

TEST_CASE("AnimationClip wraps frame indices for looping clips", "[AnimationClip]")
{
    // startFrame = 1, frameCount = 3 -> frames are 1, 2, 3 (each 0.2s, total 0.6s)
    AnimationClip clip{"Idle", makeTestSheet(), 1, 3, 0.2f, true};

    REQUIRE(clip.getFrame(0.0f) == 1);
    REQUIRE(clip.getFrame(0.2f) == 2);
    REQUIRE(clip.getFrame(0.4f) == 3);

    // Wraps back around at 0.6s
    REQUIRE(clip.getFrame(0.6f) == 1);
    REQUIRE(clip.getFrame(0.85f) == 2);
    REQUIRE(clip.getFrame(1.1f) == 3);
}

TEST_CASE("AnimationClip isFinished respects looping flag and duration", "[AnimationClip]")
{
    AnimationClip oneShot{"Attack", makeTestSheet(), 0, 3, 0.1f, false};
    REQUIRE_FALSE(oneShot.isFinished(0.0f));
    REQUIRE_FALSE(oneShot.isFinished(0.29f));
    REQUIRE(oneShot.isFinished(0.30f));
    REQUIRE(oneShot.isFinished(1.5f));

    AnimationClip looping{"Run", makeTestSheet(), 0, 3, 0.1f, true};
    REQUIRE_FALSE(looping.isFinished(0.0f));
    REQUIRE_FALSE(looping.isFinished(0.30f));
    REQUIRE_FALSE(looping.isFinished(10.0f));
}

TEST_CASE("AnimationClip getFrameRect returns expected source rect from SpriteSheet", "[AnimationClip]")
{
    // 4 columns of 32x32 frames:
    // index 0 -> (0, 0), index 1 -> (32, 0), index 4 -> (0, 32), index 5 -> (32, 32)
    AnimationClip clip{"Walk", makeTestSheet(), 0, 6, 0.1f, true};

    const Rect r0 = clip.getFrameRect(0);
    REQUIRE(r0.position.x == Approx(0.0f));
    REQUIRE(r0.position.y == Approx(0.0f));
    REQUIRE(r0.size.x == Approx(32.0f));
    REQUIRE(r0.size.y == Approx(32.0f));

    const Rect r5 = clip.getFrameRect(5);
    REQUIRE(r5.position.x == Approx(32.0f));
    REQUIRE(r5.position.y == Approx(32.0f));
    REQUIRE(r5.size.x == Approx(32.0f));
    REQUIRE(r5.size.y == Approx(32.0f));
}

TEST_CASE("SpriteSheet crops frames within cells without changing cell spacing", "[AnimationClip]")
{
    SpriteSheet sheet{TextureHandle{1, 1}, {100.0f, 100.0f}, 6, {137.0f, 137.0f}, {18.0f, 12.0f}};

    const Rect first = sheet.getFrameRect(0);
    REQUIRE(first == Rect{{18.0f, 12.0f}, {100.0f, 100.0f}});

    const Rect lastColumn = sheet.getFrameRect(5);
    REQUIRE(lastColumn == Rect{{703.0f, 12.0f}, {100.0f, 100.0f}});

    const Rect nextRow = sheet.getFrameRect(6);
    REQUIRE(nextRow == Rect{{18.0f, 149.0f}, {100.0f, 100.0f}});
}

TEST_CASE("SpriteSheet rejects crops that extend beyond their cells", "[AnimationClip]")
{
    CHECK_THROWS_AS((SpriteSheet{TextureHandle{1, 1}, {100.0f, 100.0f}, 6, {137.0f, 137.0f}, {38.0f, 12.0f}}),
                    std::invalid_argument);
}
