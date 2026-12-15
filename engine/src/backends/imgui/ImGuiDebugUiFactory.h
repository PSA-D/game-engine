#pragma once

#include "platform/NativeHandles.h"
#include "subsystems/debug/IDebugUi.h"

#include <memory>

namespace engine::platform
{
    class IInputSource;
}

namespace engine::backends
{
    // Maakt de ImGui-debug-UI voor een SDL-venster en -renderer.
    //
    // Geeft nullptr als de engine zonder ImGui is gebouwd (bijvoorbeeld in CI, waar de vcpkg-feature
    // "platform-backends" uit staat). CMake kiest welke implementatie meegebouwd wordt:
    // ImGuiDebugUi.cpp als ImGui gevonden is, anders ImGuiDebugUiUnavailable.cpp.
    [[nodiscard]] std::unique_ptr<subsystems::IDebugUi> createImGuiDebugUi(const platform::NativeHandles& handles,
                                                                           platform::IInputSource& inputSource);
} // namespace engine::backends
