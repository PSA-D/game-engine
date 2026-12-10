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

    // Kiest de physicswereld voor config.physicsBackend: Box2D rekent echt, None geeft een NullPhysicsWorld.
    // De zwaartekracht uit de config wordt in beide gevallen ingesteld.
    // Gooit std::invalid_argument bij ongeldige Box2D-instellingen (substeps < 1, zwaartekracht niet eindig).
    [[nodiscard]] std::unique_ptr<subsystems::IPhysicsWorld> createPhysicsWorld(const EngineConfig& config);
} // namespace engine::core
