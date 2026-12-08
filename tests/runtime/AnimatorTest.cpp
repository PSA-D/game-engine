#include "runtime/Animator.h"

#include "runtime/GameObject.h"
#include "runtime/Region.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;
using engine::AnimationClipHandle;
using engine::Animator;
using engine::GameObject;
using engine::PlaybackState;

TEST_CASE("Animator starts in Stopped state with no active clip", "[Animator]")
{
    engine::Region r{};
    GameObject& owner = r.createGameObject("Player");
    Animator animator{owner};

    REQUIRE(animator.getPlaybackState() == PlaybackState::Stopped);
    REQUIRE(animator.getCurrentClipName().empty());
    REQUIRE(animator.getElapsedTime() == Approx(0.0f));
    REQUIRE_FALSE(animator.hasClip("Idle"));
}

TEST_CASE("Animator adds, checks, and removes clips", "[Animator]")
{
    engine::Region r{};
    GameObject& owner = r.createGameObject("Player");
    Animator animator{owner};

    const AnimationClipHandle idleHandle{1, 1};
    const AnimationClipHandle runHandle{2, 2};

    animator.addClip("Idle", idleHandle);
    animator.addClip("Run", runHandle);

    REQUIRE(animator.hasClip("Idle"));
    REQUIRE(animator.hasClip("Run"));
    REQUIRE_FALSE(animator.hasClip("Jump"));

    animator.removeClip("Idle");
    REQUIRE_FALSE(animator.hasClip("Idle"));
    REQUIRE(animator.hasClip("Run"));
}

TEST_CASE("Animator play switches clips, resets elapsed time, and ignores unknown clips", "[Animator]")
{
    engine::Region r{};
    GameObject& owner = r.createGameObject("Player");
    Animator animator{owner};

    const AnimationClipHandle idleHandle{1, 1};
    const AnimationClipHandle runHandle{2, 2};
    animator.addClip("Idle", idleHandle);
    animator.addClip("Run", runHandle);

    animator.play("Idle");
    REQUIRE(animator.getPlaybackState() == PlaybackState::Playing);
    REQUIRE(animator.getCurrentClipName() == "Idle");
    REQUIRE(animator.getCurrentClip() == idleHandle);

    animator.update(0.35f);
    REQUIRE(animator.getElapsedTime() == Approx(0.35f));

    // Switching to another valid clip resets elapsedTime
    animator.play("Run");
    REQUIRE(animator.getPlaybackState() == PlaybackState::Playing);
    REQUIRE(animator.getCurrentClipName() == "Run");
    REQUIRE(animator.getCurrentClip() == runHandle);
    REQUIRE(animator.getElapsedTime() == Approx(0.0f));

    // Playing an unknown clip throws and does not corrupt current clip state
    REQUIRE_THROWS(animator.play("DoesNotExist"));
    REQUIRE(animator.getCurrentClipName() == "Run");
    REQUIRE(animator.getCurrentClip() == runHandle);
}

TEST_CASE("Animator pause, resume, stop, and finish transition PlaybackState correctly", "[Animator]")
{
    engine::Region r{};
    GameObject& owner = r.createGameObject("Player");
    Animator animator{owner};
    animator.addClip("Walk", AnimationClipHandle{1, 1});

    animator.play("Walk");
    animator.update(0.2f);
    REQUIRE(animator.getElapsedTime() == Approx(0.2f));

    // Pause freezes elapsedTime
    animator.pause();
    REQUIRE(animator.getPlaybackState() == PlaybackState::Paused);
    animator.update(0.5f);
    REQUIRE(animator.getElapsedTime() == Approx(0.2f));

    // Resume continues advancing elapsedTime
    animator.resume();
    REQUIRE(animator.getPlaybackState() == PlaybackState::Playing);
    animator.update(0.3f);
    REQUIRE(animator.getElapsedTime() == Approx(0.5f));

    // Finish marks Finished and freezes elapsedTime
    animator.finish();
    REQUIRE(animator.getPlaybackState() == PlaybackState::Finished);
    animator.update(0.4f);
    REQUIRE(animator.getElapsedTime() == Approx(0.5f));

    // Stop resets state to Stopped and elapsedTime to 0
    animator.stop();
    REQUIRE(animator.getPlaybackState() == PlaybackState::Stopped);
    REQUIRE(animator.getElapsedTime() == Approx(0.0f));
}

TEST_CASE("Animator scales elapsed time by playbackSpeed", "[Animator]")
{
    engine::Region r{};
    GameObject& owner = r.createGameObject("Player");
    Animator animator{owner, 2.0f};
    animator.addClip("Sprint", AnimationClipHandle{1, 1});

    animator.play("Sprint");
    animator.update(0.25f);
    REQUIRE(animator.getElapsedTime() == Approx(0.50f));

    animator.setPlaybackSpeed(0.5f);
    animator.update(0.40f);
    REQUIRE(animator.getElapsedTime() == Approx(0.70f));
}

TEST_CASE("Animator stops playback if the currently playing clip is removed", "[Animator]")
{
    engine::Region r{};
    GameObject& owner = r.createGameObject("Player");
    Animator animator{owner};
    animator.addClip("Attack", AnimationClipHandle{1, 1});

    animator.play("Attack");
    animator.update(0.15f);

    animator.removeClip("Attack");
    REQUIRE_FALSE(animator.hasClip("Attack"));
    REQUIRE(animator.getPlaybackState() == PlaybackState::Stopped);
    REQUIRE(animator.getElapsedTime() == Approx(0.0f));
}
