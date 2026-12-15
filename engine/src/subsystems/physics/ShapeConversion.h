#pragma once

#include "PhysicsTypes.h"

#include <vector>

namespace engine
{
    class Collider;
} // namespace engine

namespace engine::subsystems
{
    // Vertaalt de runtime-componenten naar de taal van de physicswereld (ShapeDesc).
    // Dit is de enige plek in physics die weet welke soorten colliders er zijn.

    // Collider → ShapeDesc. density blijft de standaardwaarde (1); die zet applyMass.
    // Gooit std::invalid_argument bij een onbekend Collider-type.
    [[nodiscard]] ShapeDesc toShapeDesc(const Collider& collider);

    // Oppervlakte in engine-units². Box: breedte × hoogte. Circle: πr². Polygon: shoelace-formule
    // (werkt voor beide draairichtingen).
    [[nodiscard]] float computeArea(const ShapeDesc& shape);

    // Verdeelt de massa van een Rigidbody over zijn vormen (B2): density = mass / totale oppervlakte.
    // Triggers krijgen density 0 en tellen niet mee voor de oppervlakte (ze duwen niets, dus geen gewicht).
    // Is de totale oppervlakte 0 (geen vormen, of alleen triggers), dan krijgen de gewone vormen niets.
    void applyMass(std::vector<ShapeDesc>& shapes, float mass);
} // namespace engine::subsystems
