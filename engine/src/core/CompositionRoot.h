#pragma once

#include "core/EngineConfig.h"
#include "platform/IPlatformFactory.h"
#include "platform/WindowConfig.h"
#include "subsystems/physics/IPhysicsWorld.h"

#include <memory>

namespace engine::core
{
    // Stelt de WindowConfig op uit de EngineConfig (appName wordt de titel).
    [[nodiscard]] platform::WindowConfig makeWindowConfig(const EngineConfig& config);

    // Kiest de platform-factory voor de gevraagde backend.
    [[nodiscard]] std::unique_ptr<platform::IPlatformFactory> createPlatformFactory(PlatformBackend backend);

    // Kiest de physicswereld voor de gevraagde backend.
    // None geeft een NullPhysicsWorld. Box2D gooit std::runtime_error zolang die backend er nog niet is.
    [[nodiscard]] std::unique_ptr<subsystems::IPhysicsWorld> createPhysicsWorld(PhysicsBackend backend);
} // namespace engine::core
