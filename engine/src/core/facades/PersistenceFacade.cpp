#include "facades/PersistenceFacade.h"

#include "core/facades/PersistenceFacadeBinding.h"
#include "subsystems/persistence/PersistenceSubsystem.h"

#include <stdexcept>

namespace
{
    engine::subsystems::PersistenceSubsystem* boundPersistence = nullptr;

    engine::subsystems::PersistenceSubsystem& persistence()
    {
        if (boundPersistence == nullptr)
            throw std::logic_error(
                "PersistenceFacade gebruikt terwijl er geen engine is");

        return *boundPersistence;
    }
}

namespace engine
{
    void bindPersistenceFacade(
        subsystems::PersistenceSubsystem& persistenceSubsystem) noexcept
    {
        boundPersistence = &persistenceSubsystem;
    }

    void unbindPersistenceFacade() noexcept
    {
        boundPersistence = nullptr;
    }

    bool PersistenceFacade::saveGame(
        const std::string& slot,
        const DataNode& data)
    {
        subsystems::GameData gameData;
        gameData.version =
            subsystems::PersistenceSubsystem::SAVE_GAME_VERSION;
        gameData.root = data;

        return persistence().saveGame(slot, gameData);
    }

    std::optional<DataNode> PersistenceFacade::loadGame(
        const std::string& slot)
    {
        auto gameData = persistence().loadGame(slot);

        if (!gameData)
            return std::nullopt;

        return std::move(gameData->root);
    }

    bool PersistenceFacade::hasSave(const std::string& slot)
    {
        return persistence().hasSave(slot);
    }

    bool PersistenceFacade::deleteSave(const std::string& slot)
    {
        return persistence().deleteSave(slot);
    }

    std::vector<std::string> PersistenceFacade::listSaves()
    {
        return persistence().listSaves();
    }

    bool PersistenceFacade::saveLevel(
        const std::string& name,
        const Level& level)
    {
        return persistence().saveLevel(name, level);
    }

    std::unique_ptr<Level> PersistenceFacade::loadLevel(
        const std::string& name)
    {
        return persistence().loadLevel(name);
    }
}