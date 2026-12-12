#include "runtime/PolygonCollider.h"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace
{
    // Convex = elke hoek draait dezelfde kant op. Per drie opeenvolgende punten a, b, c geeft het
    // kruisproduct aan of de rand bij b linksom (> 0) of rechtsom (< 0) afbuigt.
    // 0 betekent drie punten op één lijn (of twee dezelfde punten): ook afgekeurd.
    // Let op: een ster die zichzelf kruist (pentagram) draait ook steeds dezelfde kant op en komt
    // hier dus doorheen. Dat accepteren we.
    bool isConvex(const std::vector<engine::Vector2>& points)
    {
        const std::size_t count = points.size();
        float firstTurn = 0.0F;
        for (std::size_t i = 0; i < count; ++i)
        {
            const engine::Vector2& a = points[i];
            const engine::Vector2& b = points[(i + 1) % count];
            const engine::Vector2& c = points[(i + 2) % count];
            const float turn = ((b.x - a.x) * (c.y - b.y)) - ((b.y - a.y) * (c.x - b.x));
            if (turn == 0.0F)
                return false;
            if (firstTurn == 0.0F)
                firstTurn = turn;
            else if ((turn > 0.0F) != (firstTurn > 0.0F))
                return false;
        }
        return true;
    }

    std::vector<engine::Vector2> requireValidPolygon(std::vector<engine::Vector2> vertices)
    {
        using engine::PolygonCollider;

        if (vertices.size() < PolygonCollider::minVertices || vertices.size() > PolygonCollider::maxVertices)
            throw std::invalid_argument("PolygonCollider::vertices: er zijn 3 tot 8 punten nodig");

        for (const engine::Vector2& point : vertices)
        {
            if (!std::isfinite(point.x) || !std::isfinite(point.y))
                throw std::invalid_argument("PolygonCollider::vertices: punten moeten eindige getallen zijn");
        }

        if (!isConvex(vertices))
            throw std::invalid_argument(
                "PolygonCollider::vertices: de vorm moet convex zijn, zonder drie punten op één lijn");

        return vertices;
    }
} // namespace

namespace engine
{
    PolygonCollider::PolygonCollider(GameObject& ownerObject, std::vector<Vector2> newVertices)
        : Collider(ownerObject)
        , vertices(requireValidPolygon(std::move(newVertices)))
    {
    }

    const std::vector<Vector2>& PolygonCollider::getVertices() const noexcept
    {
        return vertices;
    }

    void PolygonCollider::setVertices(std::vector<Vector2> newVertices)
    {
        vertices = requireValidPolygon(std::move(newVertices));
        touch();
    }
} // namespace engine
