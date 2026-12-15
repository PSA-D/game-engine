#include "backends/imgui/ImGuiDebugUiFactory.h"

// Wordt alleen meegebouwd als ImGui NIET gevonden is (zie engine/CMakeLists.txt).

namespace engine::backends
{
    std::unique_ptr<subsystems::IDebugUi> createImGuiDebugUi(const platform::NativeHandles& /*handles*/,
                                                             platform::IInputSource& /*inputSource*/)
    {
        return nullptr;
    }
} // namespace engine::backends
