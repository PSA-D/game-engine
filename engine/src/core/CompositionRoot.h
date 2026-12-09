#pragma once

#include "core/EngineConfig.h"
#include "platform/IPlatformFactory.h"
#include "platform/WindowConfig.h"
#include "subsystems/debug/IDebugUi.h"

#include <memory>

namespace engine::core
{
    // Stelt de WindowConfig op uit de EngineConfig (appName wordt de titel).
    [[nodiscard]] platform::WindowConfig makeWindowConfig(const EngineConfig& config);

    // Kiest de platform-factory voor de gevraagde backend.
    [[nodiscard]] std::unique_ptr<platform::IPlatformFactory> createPlatformFactory(PlatformBackend backend);

    // Kiest de debug-UI voor de gevraagde backend. Geeft nooit nullptr.
    // ImGui volgt in taak 3 (heeft de renderer nodig); tot die tijd geeft ook DebugBackend::ImGui een NullDebugUi.
    [[nodiscard]] std::unique_ptr<subsystems::IDebugUi> createDebugUi(DebugBackend backend);
} // namespace engine::core
