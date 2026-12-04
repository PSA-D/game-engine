#include "subsystems/input/ActionMapper.h"

#include <catch2/catch_test_macros.hpp>

using engine::KeyCode;
using engine::MouseButton;
using engine::subsystems::ActionMapper;
using engine::subsystems::InputBinding;

TEST_CASE("ActionMapper returns empty bindings for unknown actions", "[ActionMapper]")
{
    ActionMapper mapper;

    const auto& bindings = mapper.getBindings("NonExistent");
    REQUIRE(bindings.empty());
}

TEST_CASE("ActionMapper binds multiple keys and mouse buttons to one action", "[ActionMapper]")
{
    ActionMapper mapper;

    REQUIRE(mapper.bind("Jump", KeyCode::Space));
    REQUIRE(mapper.bind("Jump", KeyCode::W));
    REQUIRE(mapper.bind("Jump", MouseButton::Left));

    const auto& bindings = mapper.getBindings("Jump");
    REQUIRE(bindings.size() == 3);
    REQUIRE(bindings[0] == InputBinding{KeyCode::Space});
    REQUIRE(bindings[1] == InputBinding{KeyCode::W});
    REQUIRE(bindings[2] == InputBinding{MouseButton::Left});
}

TEST_CASE("ActionMapper rejects duplicate bindings for the same action", "[ActionMapper]")
{
    ActionMapper mapper;

    REQUIRE(mapper.bind("Jump", KeyCode::Space));
    REQUIRE_FALSE(mapper.bind("Jump", KeyCode::Space));
    REQUIRE(mapper.getBindings("Jump").size() == 1);

    // Same input on a different action is still allowed
    REQUIRE(mapper.bind("Confirm", KeyCode::Space));
    REQUIRE(mapper.getBindings("Confirm").size() == 1);
}

TEST_CASE("ActionMapper unbinds specific inputs without affecting others", "[ActionMapper]")
{
    ActionMapper mapper;
    mapper.bind("Jump", KeyCode::Space);
    mapper.bind("Jump", MouseButton::Left);

    REQUIRE(mapper.unbind("Jump", KeyCode::Space));
    REQUIRE_FALSE(mapper.unbind("Jump", KeyCode::Space)); // Already removed
    REQUIRE_FALSE(mapper.unbind("Unknown", KeyCode::Space));

    const auto& remaining = mapper.getBindings("Jump");
    REQUIRE(remaining.size() == 1);
    REQUIRE(remaining[0] == InputBinding{MouseButton::Left});

    // Unbinding the final input empties the action cleanly
    REQUIRE(mapper.unbind("Jump", MouseButton::Left));
    REQUIRE(mapper.getBindings("Jump").empty());
}

TEST_CASE("ActionMapper clearBindings only clears the specified action", "[ActionMapper]")
{
    ActionMapper mapper;
    mapper.bind("Jump", KeyCode::Space);
    mapper.bind("Jump", MouseButton::Left);
    mapper.bind("Fire", MouseButton::Right);

    REQUIRE_FALSE(mapper.clearBindings("Unknown"));
    REQUIRE(mapper.clearBindings("Jump"));

    REQUIRE(mapper.getBindings("Jump").empty());
    REQUIRE(mapper.getBindings("Fire").size() == 1);
    REQUIRE(mapper.getBindings("Fire")[0] == InputBinding{MouseButton::Right});
}

TEST_CASE("ActionMapper supports runtime remapping of single and multi-bound actions", "[ActionMapper][Remap]")
{
    ActionMapper mapper;
    mapper.bind("Jump", KeyCode::Space);
    mapper.bind("Jump", MouseButton::Left);

    // Remap only the keyboard binding (Space -> W) while keeping MouseButton::Left
    REQUIRE(mapper.unbind("Jump", KeyCode::Space));
    REQUIRE(mapper.bind("Jump", KeyCode::W));

    const auto& partialRemap = mapper.getBindings("Jump");
    REQUIRE(partialRemap.size() == 2);
    REQUIRE(partialRemap[0] == InputBinding{MouseButton::Left});
    REQUIRE(partialRemap[1] == InputBinding{KeyCode::W});

    // Full remap: clear all bindings and assign a single new key
    REQUIRE(mapper.clearBindings("Jump"));
    REQUIRE(mapper.bind("Jump", KeyCode::Up));

    const auto& fullRemap = mapper.getBindings("Jump");
    REQUIRE(fullRemap.size() == 1);
    REQUIRE(fullRemap[0] == InputBinding{KeyCode::Up});
}
