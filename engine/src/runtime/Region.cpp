#include "runtime/Region.h"

#include "runtime/GameObject.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>

namespace engine
{
    Region::Region(std::string regionName)
        : name(std::move(regionName))
    {
    }

    Region::~Region() = default;

    GameObject& Region::createGameObject(std::string_view objectName)
    {
        auto gameObject = std::unique_ptr<GameObject>(new GameObject(*this, std::string(objectName)));
        GameObject& result = *gameObject;
        gameObjects.push_back(std::move(gameObject));
        return result;
    }

    GameObject& Region::cloneGameObject(const GameObject& source, std::string_view cloneName)
    {
        std::vector<std::unique_ptr<GameObject>> pendingClones;
        GameObject* clonedRoot = nullptr;

        const auto cloneNode =
            [&](const auto& self, const GameObject& original, std::string_view newName) -> GameObject&
        {
            const std::string objectName = newName.empty() ? original.name : std::string{newName};
            auto clone = std::unique_ptr<GameObject>(new GameObject(*this, objectName));
            GameObject& result = *clone;
            result.tag = original.tag;
            result.transform.setLocalPosition(original.transform.getLocalPosition());
            result.transform.setLocalRotation(original.transform.getLocalRotation());
            result.transform.setLocalScale(original.transform.getLocalScale());
            result.transform.setEnabled(original.transform.isEnabled());

            for (const auto& component : original.components)
            {
                std::unique_ptr<Component> clonedComponent = component->clone(result);
                if (clonedComponent == nullptr || &clonedComponent->getOwner() != &result)
                {
                    throw std::logic_error("Component clone must return a component owned by the cloned GameObject");
                }
                if (typeid(*clonedComponent) != typeid(*component))
                {
                    throw std::logic_error("Component clone must preserve the component's dynamic type");
                }

                clonedComponent->setEnabled(component->isEnabled());
                Component* componentPointer = clonedComponent.get();
                if (auto* behaviour = dynamic_cast<BehaviourScript*>(componentPointer))
                {
                    result.behaviourScripts.push_back(behaviour);
                }
                result.components.push_back(std::move(clonedComponent));
            }

            pendingClones.push_back(std::move(clone));
            if (&original == &source)
            {
                clonedRoot = &result;
            }

            for (const GameObject* child : original.children)
            {
                if (child == nullptr || child->parent != &original)
                {
                    continue;
                }

                GameObject& clonedChild = self(self, *child, {});
                if (!clonedChild.setParent(&result, false))
                {
                    throw std::logic_error("Could not preserve the cloned GameObject hierarchy");
                }
            }
            return result;
        };

        static_cast<void>(cloneNode(cloneNode, source, cloneName));
        if (pendingClones.size() > gameObjects.max_size() - gameObjects.size())
        {
            throw std::length_error("Region has no capacity for the cloned GameObject hierarchy");
        }
        gameObjects.reserve(gameObjects.size() + pendingClones.size());
        for (auto& clone : pendingClones)
        {
            gameObjects.push_back(std::move(clone));
        }
        return *clonedRoot;
    }

    void Region::requestDestroy(GameObject& gameObject)
    {
        if (&gameObject.getRegion() != this)
            return;

        const auto id = gameObject.getId();
        if (std::find(pendingDestruction.begin(), pendingDestruction.end(), id) == pendingDestruction.end())
        {
            pendingDestruction.push_back(id);
        }
    }

    void Region::processPendingDestruction()
    {
        // Een lus, want vernietigen kan nieuwe verzoeken veroorzaken.
        while (!pendingDestruction.empty())
        {
            const auto batch = std::move(pendingDestruction);
            pendingDestruction.clear();

            for (const auto id : batch)
            {
                const auto found = std::find_if(
                    gameObjects.begin(), gameObjects.end(), [id](const auto& owned) { return owned->getId() == id; });
                // Niet gevonden betekent dat het al weg is, bijvoorbeeld als kind van een ouder.
                if (found != gameObjects.end())
                    destroyRecursive(**found);
            }
        }
    }

    const std::string& Region::getName() const
    {
        return name;
    }

    std::vector<GameObject*> Region::getGameObjects()
    {
        std::vector<GameObject*> result;
        result.reserve(gameObjects.size());
        for (auto& gameObject : gameObjects)
        {
            if (!gameObject->isPendingDestroy())
                result.push_back(gameObject.get());
        }
        return result;
    }

    std::vector<const GameObject*> Region::getGameObjects() const
    {
        std::vector<const GameObject*> result;
        result.reserve(gameObjects.size());
        for (const auto& gameObject : gameObjects)
        {
            if (!gameObject->isPendingDestroy())
                result.push_back(gameObject.get());
        }
        return result;
    }

    void Region::destroyRecursive(GameObject& gameObject)
    {
        // Een kopie, want het losmaken van een kind past de kinderlijst van de ouder aan.
        const std::vector<GameObject*> children = gameObject.getChildren();
        for (auto* child : children)
            destroyRecursive(*child);

        // Uit de kinderlijst van zijn ouder halen. Zonder ouder lukt dit altijd.
        static_cast<void>(gameObject.setParent(nullptr, false));

        // erase behoudt de volgorde van de overige objecten.
        const auto found = std::find_if(gameObjects.begin(),
                                        gameObjects.end(),
                                        [&gameObject](const auto& owned) { return owned.get() == &gameObject; });
        if (found != gameObjects.end())
            gameObjects.erase(found);
    }

    GameObject* Region::findGameObject(std::uint64_t id)
    {
        const auto found =
            std::find_if(gameObjects.begin(),
                         gameObjects.end(),
                         [id](const auto& owned) { return owned->getId() == id && !owned->isPendingDestroy(); });

        return found != gameObjects.end() ? found->get() : nullptr;
    }

    GameObject* Region::findGameObjectByName(std::string objectName)
    {
        const auto found = std::find_if(gameObjects.begin(),
                                        gameObjects.end(),
                                        [objectName](const auto& owned)
                                        { return owned->getName() == objectName && !owned->isPendingDestroy(); });

        return found != gameObjects.end() ? found->get() : nullptr;
    }

    void Region::adopt(std::unique_ptr<GameObject> gameObject)
    {
        if (gameObject == nullptr)
            throw std::invalid_argument("Region::adopt: het GameObject is nullptr.");

        gameObject->setRegion(*this);
        gameObjects.push_back(std::move(gameObject));
    }

    std::unique_ptr<GameObject> Region::detach(uint64_t id)
    {
        const auto found =
            std::find_if(gameObjects.begin(), gameObjects.end(), [id](const auto& go) { return go->getId() == id; });

        if (found == gameObjects.end())
            return nullptr;

        std::unique_ptr<GameObject> gameObject = std::move(*found);
        gameObjects.erase(found);
        return gameObject;
    }
} // namespace engine
