#include "PhysicsDemo.h"

#include "assets/TextureData.h"
#include "facades/AssetsFacade.h"
#include "facades/InputFacade.h"
#include "facades/Physics.h"
#include "facades/Time.h"
#include "runtime/BehaviourScript.h"
#include "runtime/BoxCollider.h"
#include "runtime/Camera.h"
#include "runtime/CircleCollider.h"
#include "runtime/Collider.h"
#include "runtime/Collision.h"
#include "runtime/GameObject.h"
#include "runtime/Level.h"
#include "runtime/PolygonCollider.h"
#include "runtime/Region.h"
#include "runtime/Rigidbody.h"
#include "runtime/Scene.h"
#include "runtime/SceneManager.h"
#include "runtime/SpriteRenderer.h"
#include "utils/Color.h"
#include "utils/KeyCode.h"
#include "utils/Vector2.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace game
{
    namespace
    {
        // ── Speelveld: binnenkant van x = 0 tot 20 en van y = 0 (plafond) tot 12 (vloer) ──
        constexpr float arenaWidth{20.0F};
        constexpr float arenaHeight{12.0F};
        constexpr float wallThickness{1.0F};
        constexpr float halfWall{wallThickness / 2.0F};
        constexpr engine::Vector2 arenaCenter{arenaWidth / 2.0F, arenaHeight / 2.0F};
        constexpr engine::Vector2 horizontalWall{arenaWidth + wallThickness + wallThickness, wallThickness};
        constexpr engine::Vector2 verticalWall{wallThickness, arenaHeight + wallThickness + wallThickness};

        // ── Stuiterbal ──
        constexpr engine::Vector2 ballStart{2.0F, 3.0F};
        constexpr engine::Vector2 ballStartVelocity{1.5F, 0.0F};
        constexpr float ballRadius{0.5F};
        constexpr float ballBounciness{0.9F}; // 1 = verliest geen energie, 0 = stuitert niet
        constexpr float ballFriction{0.1F};
        constexpr engine::Vector2 kickImpulse{3.0F, -6.0F}; // naar rechts en omhoog (y wijst naar beneden)

        // ── Kisten (op elkaar gestapeld), helling en doelzone ──
        constexpr float crateX{16.0F};
        constexpr float crateSize{1.0F};
        constexpr int crateCount{3};
        constexpr engine::Vector2 fallingCrateStart{16.6F, 2.0F}; // valt net naast het midden op de stapel
        constexpr engine::Vector2 rampPosition{11.0F, arenaHeight};
        constexpr float rampHalfWidth{1.5F};
        constexpr float rampHeight{1.0F};
        constexpr engine::Vector2 goalPosition{6.0F, 5.0F}; // in de lucht: de bal stuitert erdoorheen
        constexpr engine::Vector2 goalSize{2.0F, 4.0F};

        // ── Laser: kijkt vanaf de linkermuur horizontaal naar rechts ──
        constexpr engine::Vector2 laserOrigin{0.1F, 10.5F};
        constexpr engine::Vector2 laserDirection{1.0F, 0.0F};
        constexpr float laserRange{arenaWidth};
        constexpr float laserThickness{0.06F};
        constexpr float laserDotSize{0.25F};

        // Hoe ver de bal naar beneden kijkt om te meten hoe hoog hij is, en vanaf welke hoogte een stuit telt
        // (kleiner is trillen op de vloer).
        constexpr float groundProbeRange{arenaHeight};
        constexpr float minReportedBounce{0.05F};
        constexpr engine::Vector2 down{0.0F, 1.0F};

        // ── Tekenen ──
        // Camera: het speelveld met muren (22 x 14) past in een venster van 1280 x 720 bij 48 pixels per unit.
        constexpr float cameraZoom{48.0F};
        constexpr float pixelsPerUnit{100.0F}; // van de sprites; de grootte in units = pixels / pixelsPerUnit
        constexpr float flashDuration{0.25F};  // zo lang licht iets op na een botsing
        constexpr engine::Vector2 pivotCenter{0.5F, 0.5F};
        constexpr engine::Vector2 pivotLeftMiddle{0.0F, 0.5F};

        constexpr engine::Color wallColor{70, 82, 105, 255};
        constexpr engine::Color rampColor{90, 170, 95, 255};
        constexpr engine::Color crateColor{180, 120, 60, 255};
        constexpr engine::Color fallingCrateColor{140, 90, 45, 255};
        constexpr engine::Color ballColor{255, 140, 40, 255};
        constexpr engine::Color goalIdleColor{255, 220, 60, 50};
        constexpr engine::Color goalActiveColor{255, 220, 60, 140};
        constexpr engine::Color laserColor{255, 60, 60, 220};
        constexpr engine::Color laserTriggerColor{255, 220, 60, 220};

        // Volgorde van tekenen: hogere getallen komen bovenop.
        constexpr int orderBackground{0};
        constexpr int orderStatic{1};
        constexpr int orderDynamic{2};
        constexpr int orderBall{3};
        constexpr int orderLaser{4};

        constexpr int decimals{2};

        std::ostream& operator<<(std::ostream& out, engine::Vector2 vector)
        {
            return out << '(' << vector.x << ", " << vector.y << ')';
        }

        // Eén regel in de console, met getallen op twee decimalen. De opmaak van std::cout zelf blijft ongemoeid.
        // Gebruik: Line{} << "tekst " << getal;   (de regel wordt geschreven aan het eind van de expressie)
        class Line
        {
        public:
            Line()
            {
                text << std::fixed << std::setprecision(decimals);
            }
            ~Line()
            {
                std::cout << text.str() << '\n';
            }
            Line(const Line&) = delete;
            auto operator=(const Line&) -> Line& = delete;
            Line(Line&&) = delete;
            auto operator=(Line&&) -> Line& = delete;

            // Tekst apart, zodat een string-literal niet als array naar een pointer hoeft te vervallen.
            Line& operator<<(std::string_view value)
            {
                text << value;
                return *this;
            }

            template <typename T>
                requires(!std::is_array_v<T>)
            Line& operator<<(const T& value)
            {
                text << value;
                return *this;
            }

        private:
            std::ostringstream text;
        };

        // ── Textures, uit pixels gemaakt (wit, de kleur komt van de tint van de sprite) ──

        constexpr std::uint8_t opaque{255};
        constexpr std::size_t bytesPerPixel{4};

        // Maakt een texture van width x height waarin pixelAt(x, y) de kleur van elke pixel geeft.
        template <typename PixelFunction>
        engine::TextureHandle makeTexture(int width, int height, PixelFunction pixelAt)
        {
            engine::TextureData image;
            image.width = width;
            image.height = height;
            image.pixels.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * bytesPerPixel);
            for (int y = 0; y < height; ++y)
            {
                for (int x = 0; x < width; ++x)
                {
                    const engine::Color color = pixelAt(x, y);
                    const std::size_t index = ((static_cast<std::size_t>(y) * static_cast<std::size_t>(width)) +
                                               static_cast<std::size_t>(x)) *
                                              bytesPerPixel;
                    image.pixels[index] = color.r;
                    image.pixels[index + 1] = color.g;
                    image.pixels[index + 2] = color.b;
                    image.pixels[index + 3] = color.a;
                }
            }
            return engine::AssetsFacade::createTexture(std::move(image));
        }

        struct DemoTextures
        {
            engine::TextureHandle block;    // vierkant met een lichte rand
            engine::TextureHandle ball;     // cirkel met een streep, zodat je ziet dat hij draait
            engine::TextureHandle triangle; // punt boven, basis onder
            engine::TextureHandle plain;    // effen wit (laser, doelzone)
        };

        DemoTextures makeTextures()
        {
            constexpr int blockSize{32};
            constexpr int blockBorder{2};
            constexpr std::uint8_t blockInside{200};
            constexpr int ballSize{64};
            constexpr float ballHalf{ballSize / 2.0F};
            constexpr float stripeHalfHeight{5.0F};
            constexpr std::uint8_t stripeShade{150};
            constexpr int triangleWidth{64};
            constexpr int triangleHeight{32};
            constexpr int plainSize{4};

            DemoTextures textures;
            textures.block = makeTexture(blockSize,
                                         blockSize,
                                         [](int x, int y)
                                         {
                                             const bool border = x < blockBorder || y < blockBorder ||
                                                                 x >= blockSize - blockBorder ||
                                                                 y >= blockSize - blockBorder;
                                             const std::uint8_t shade = border ? opaque : blockInside;
                                             return engine::Color{shade, shade, shade, opaque};
                                         });
            textures.ball =
                makeTexture(ballSize,
                            ballSize,
                            [](int x, int y)
                            {
                                const float dx = static_cast<float>(x) + 0.5F - ballHalf;
                                const float dy = static_cast<float>(y) + 0.5F - ballHalf;
                                // Zachte rand van één pixel breed (alpha loopt af van binnen naar buiten).
                                const float edge = std::clamp(ballHalf - std::hypot(dx, dy), 0.0F, 1.0F);
                                const std::uint8_t shade = std::abs(dy) < stripeHalfHeight ? stripeShade : opaque;
                                return engine::Color{shade, shade, shade, static_cast<std::uint8_t>(edge * opaque)};
                            });
            textures.triangle =
                makeTexture(triangleWidth,
                            triangleHeight,
                            [](int x, int y)
                            {
                                // Breedte groeit van 0 (boven) tot de hele texture (onder).
                                const float halfWidthHere = (static_cast<float>(y) + 0.5F) /
                                                            static_cast<float>(triangleHeight) *
                                                            (static_cast<float>(triangleWidth) / 2.0F);
                                const float fromCenter =
                                    std::abs(static_cast<float>(x) + 0.5F - (static_cast<float>(triangleWidth) / 2.0F));
                                const bool inside = fromCenter <= halfWidthHere;
                                const std::uint8_t alpha = inside ? opaque : std::uint8_t{0};
                                return engine::Color{opaque, opaque, opaque, alpha};
                            });
            textures.plain =
                makeTexture(plainSize, plainSize, [](int /*x*/, int /*y*/) { return engine::Color::WHITE; });
            return textures;
        }

        // Een sprite op object, met een grootte en verschuiving in units (niet in pixels).
        engine::SpriteRenderer& addSprite(engine::GameObject& object,
                                          engine::TextureHandle texture,
                                          engine::Vector2 worldSize,
                                          engine::Color tint,
                                          int order,
                                          engine::Vector2 worldOffset = {},
                                          engine::Vector2 pivot = pivotCenter)
        {
            engine::SpriteDrawParams params;
            params.destRect = {{worldOffset.x * pixelsPerUnit, worldOffset.y * pixelsPerUnit},
                               {worldSize.x * pixelsPerUnit, worldSize.y * pixelsPerUnit}};
            params.pixelsPerUnit = pixelsPerUnit;
            params.tint = tint;
            params.orderInLayer = order;
            params.pivot = pivot;
            return object.addComponent<engine::SpriteRenderer>(texture, params);
        }

        engine::Color mix(engine::Color from, engine::Color to, float amount)
        {
            const auto channel = [amount](std::uint8_t a, std::uint8_t b)
            {
                const float value = static_cast<float>(a) + ((static_cast<float>(b) - static_cast<float>(a)) * amount);
                return static_cast<std::uint8_t>(std::lround(value));
            };
            return engine::Color{channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b), from.a};
        }

        void setTint(engine::SpriteRenderer& sprite, engine::Color tint)
        {
            engine::SpriteDrawParams params = sprite.getDrawParams();
            params.tint = tint;
            sprite.setDrawParams(params);
        }

        engine::GameObject& spawn(engine::Region& region, std::string_view name, engine::Vector2 position)
        {
            engine::GameObject& gameObject = region.createGameObject(name);
            gameObject.getTransform().setLocalPosition(position);
            return gameObject;
        }

        // ── Scripts ──

        // Laat de sprite van dit object kort wit oplichten bij elke botsing (zo zie je dat botsingen gedetecteerd
        // worden).
        class HitFlashScript final : public engine::BehaviourScript
        {
        public:
            using BehaviourScript::BehaviourScript;

            void onUpdate() override
            {
                if (remaining <= 0.0F)
                    return;
                remaining = std::max(0.0F, remaining - engine::Time::getDeltaTime());
                show(remaining / flashDuration);
            }

        protected:
            void onCollisionEnter(const engine::Collision& /*collision*/) override
            {
                remaining = flashDuration;
                show(1.0F);
            }

        private:
            void show(float strength)
            {
                engine::SpriteRenderer* sprite = getOwner().getComponent<engine::SpriteRenderer>();
                if (sprite == nullptr)
                    return;
                if (!baseTint.has_value())
                    baseTint = sprite->getDrawParams().tint;
                setTint(*sprite, mix(*baseTint, engine::Color::WHITE, strength));
            }

            std::optional<engine::Color> baseTint;
            float remaining{0.0F};
        };

        // Op de stuiterbal: meldt botsingen en het hoogste punt van elke stuit.
        class BouncingBallScript final : public engine::BehaviourScript
        {
        public:
            using BehaviourScript::BehaviourScript;

            void onUpdate() override
            {
                engine::Rigidbody* rigidbody = getOwner().getComponent<engine::Rigidbody>();
                if (rigidbody == nullptr)
                    return;

                if (engine::InputFacade::getKeyDown(engine::KeyCode::B))
                {
                    rigidbody->addImpulse(kickImpulse);
                    Line{} << "[Input]   Trap tegen de bal";
                }

                // Hoogste punt: de bal ging omhoog (y-snelheid < 0) en gaat nu omlaag.
                const float verticalSpeed = rigidbody->getVelocity().y;
                if (wasRising && verticalSpeed >= 0.0F)
                    reportApex();
                wasRising = verticalSpeed < 0.0F;
            }

        protected:
            void onCollisionEnter(const engine::Collision& collision) override
            {
                const engine::Rigidbody* rigidbody = getOwner().getComponent<engine::Rigidbody>();
                Line line;
                line << "[Botsing] Stuiterbal botst tegen " << collision.other->getName();
                if (rigidbody != nullptr)
                    line << ", snelheid " << rigidbody->getVelocity();
            }

        private:
            // De straal begint in het midden van de bal; de bal zelf telt dan niet mee.
            void reportApex() const
            {
                const engine::Vector2 position = getOwner().getTransform().getWorldPosition();
                const auto below = engine::Physics::raycast(position, down, groundProbeRange);
                if (!below.has_value())
                    return;

                const float clearance = below->distance - ballRadius;
                if (clearance < minReportedBounce)
                    return;
                Line{} << "[Stuit]   Hoogste punt: " << clearance << " m boven " << below->gameObject->getName()
                       << " (raycast raakt " << below->point << ")";
            }

            bool wasRising{false};
        };

        // Op de kisten: meldt waar een kist tegenaan botst (zo zie je dat objecten ook op elkaar reageren).
        class CrateScript final : public engine::BehaviourScript
        {
        public:
            using BehaviourScript::BehaviourScript;

        protected:
            void onCollisionEnter(const engine::Collision& collision) override
            {
                Line{} << "[Botsing] " << getOwner().getName() << " botst tegen " << collision.other->getName();
            }
        };

        // Op de doelzone (trigger): licht op zolang er iets in is.
        class GoalZoneScript final : public engine::BehaviourScript
        {
        public:
            using BehaviourScript::BehaviourScript;

        protected:
            void onTriggerEnter(engine::Collider& other) override
            {
                ++inside;
                Line{} << "[Trigger] " << other.getOwner().getName() << " komt in " << getOwner().getName();
                update();
            }

            void onTriggerExit(engine::Collider& other) override
            {
                inside = std::max(0, inside - 1);
                Line{} << "[Trigger] " << other.getOwner().getName() << " verlaat " << getOwner().getName();
                update();
            }

        private:
            void update()
            {
                if (engine::SpriteRenderer* sprite = getOwner().getComponent<engine::SpriteRenderer>())
                    setTint(*sprite, inside > 0 ? goalActiveColor : goalIdleColor);
            }

            int inside{0};
        };

        // Op de laser: kijkt elke frame met een raycast, tekent de straal tot het raakpunt en zet daar een stip.
        class LaserScript final : public engine::BehaviourScript
        {
        public:
            LaserScript(engine::GameObject& owner, engine::GameObject& dot)
                : BehaviourScript(owner)
                , dot(dot)
            {
            }

            void onUpdate() override
            {
                const auto hit = engine::Physics::raycast(laserOrigin, laserDirection, laserRange);
                draw(hit);

                const std::string seen = hit.has_value() ? hit->gameObject->getName() : std::string{};
                if (seen != lastSeen || engine::InputFacade::getKeyDown(engine::KeyCode::L))
                    report(hit);
                lastSeen = seen;
            }

        private:
            void draw(const std::optional<engine::RaycastResult>& hit)
            {
                const bool isTrigger = hit.has_value() && hit->collider->isTrigger();
                const engine::Color color = isTrigger ? laserTriggerColor : laserColor;

                if (engine::SpriteRenderer* beam = getOwner().getComponent<engine::SpriteRenderer>())
                {
                    engine::SpriteDrawParams params = beam->getDrawParams();
                    params.destRect.size.x = (hit.has_value() ? hit->distance : laserRange) * pixelsPerUnit;
                    params.tint = color;
                    beam->setDrawParams(params);
                }

                if (engine::SpriteRenderer* dotSprite = dot.getComponent<engine::SpriteRenderer>())
                {
                    dotSprite->setEnabled(hit.has_value());
                    setTint(*dotSprite, color);
                }
                if (hit.has_value())
                    dot.getTransform().setLocalPosition(hit->point);
            }

            static void report(const std::optional<engine::RaycastResult>& hit)
            {
                if (!hit.has_value())
                {
                    Line{} << "[Laser]   Ziet niets";
                    return;
                }
                Line{} << "[Laser]   Ziet " << hit->gameObject->getName()
                       << (hit->collider->isTrigger() ? " (trigger)" : "") << " op " << hit->distance << " m, punt "
                       << hit->point << ", normaal " << hit->normal;
            }

            engine::GameObject& dot;
            std::string lastSeen{"-"}; // iets wat nooit een naam is, zodat de eerste meting altijd gemeld wordt
        };

        // ── Opbouw ──

        // Een static blok (muur, vloer): collider + sprite, geen Rigidbody.
        void spawnWall(engine::Region& region,
                       const DemoTextures& textures,
                       std::string_view name,
                       engine::Vector2 center,
                       engine::Vector2 size)
        {
            engine::GameObject& wall = spawn(region, name, center);
            static_cast<void>(wall.addComponent<engine::BoxCollider>(size));
            static_cast<void>(addSprite(wall, textures.block, size, wallColor, orderStatic));
            static_cast<void>(wall.addComponent<HitFlashScript>());
        }

        void spawnCrate(engine::Region& region,
                        const DemoTextures& textures,
                        const std::string& name,
                        engine::Vector2 position,
                        engine::Color color)
        {
            const engine::Vector2 size{crateSize, crateSize};
            engine::GameObject& crate = spawn(region, name, position);
            static_cast<void>(crate.addComponent<engine::Rigidbody>());
            static_cast<void>(crate.addComponent<engine::BoxCollider>(size));
            static_cast<void>(addSprite(crate, textures.block, size, color, orderDynamic));
            static_cast<void>(crate.addComponent<HitFlashScript>());
            static_cast<void>(crate.addComponent<CrateScript>());
        }

        void buildArena(engine::Region& region, const DemoTextures& textures)
        {
            // Camera in het midden van het speelveld
            engine::GameObject& cameraObject = spawn(region, "Camera", arenaCenter);
            cameraObject.addComponent<engine::Camera>().zoom = cameraZoom;

            // Speelveld (static)
            spawnWall(region, textures, "Vloer", {arenaCenter.x, arenaHeight + halfWall}, horizontalWall);
            spawnWall(region, textures, "Plafond", {arenaCenter.x, -halfWall}, horizontalWall);
            spawnWall(region, textures, "Muur links", {-halfWall, arenaCenter.y}, verticalWall);
            spawnWall(region, textures, "Muur rechts", {arenaWidth + halfWall, arenaCenter.y}, verticalWall);

            // Helling: een driehoek op de vloer (static). De transform staat op het midden van de basis,
            // dus de sprite schuift een halve hoogte omhoog.
            engine::GameObject& ramp = spawn(region, "Helling", rampPosition);
            static_cast<void>(ramp.addComponent<engine::PolygonCollider>(
                std::vector<engine::Vector2>{{-rampHalfWidth, 0.0F}, {rampHalfWidth, 0.0F}, {0.0F, -rampHeight}}));
            static_cast<void>(addSprite(ramp,
                                        textures.triangle,
                                        {rampHalfWidth + rampHalfWidth, rampHeight},
                                        rampColor,
                                        orderStatic,
                                        {0.0F, -rampHeight * pivotCenter.y}));
            static_cast<void>(ramp.addComponent<HitFlashScript>());

            // Stapel kisten (dynamic), en een vierde kist die er van bovenaf schuin op valt
            for (int i = 0; i < crateCount; ++i)
            {
                const float y = arenaHeight - (crateSize / 2.0F) - (static_cast<float>(i) * crateSize);
                spawnCrate(region, textures, "Kist " + std::to_string(i + 1), {crateX, y}, crateColor);
            }
            spawnCrate(region, textures, "Vallende kist", fallingCrateStart, fallingCrateColor);

            // Doelzone: een trigger, de bal gaat er doorheen
            engine::GameObject& goal = spawn(region, "Doelzone", goalPosition);
            goal.addComponent<engine::BoxCollider>(goalSize).setTrigger(true);
            static_cast<void>(addSprite(goal, textures.plain, goalSize, goalIdleColor, orderBackground));
            static_cast<void>(goal.addComponent<GoalZoneScript>());
        }

        void buildBall(engine::Region& region, const DemoTextures& textures)
        {
            engine::GameObject& ball = spawn(region, "Stuiterbal", ballStart);
            ball.addComponent<engine::Rigidbody>().setVelocity(ballStartVelocity);
            auto& collider = ball.addComponent<engine::CircleCollider>(ballRadius);
            collider.setBounciness(ballBounciness);
            collider.setFriction(ballFriction);
            static_cast<void>(addSprite(
                ball, textures.ball, {ballRadius + ballRadius, ballRadius + ballRadius}, ballColor, orderBall));
            static_cast<void>(ball.addComponent<HitFlashScript>());
            static_cast<void>(ball.addComponent<BouncingBallScript>());
        }

        void buildLaser(engine::Region& region, const DemoTextures& textures)
        {
            // Raakpunt: alleen een sprite, geen collider (anders zou de laser zijn eigen stip raken)
            engine::GameObject& dot = spawn(region, "Laserpunt", laserOrigin);
            static_cast<void>(addSprite(dot, textures.ball, {laserDotSize, laserDotSize}, laserColor, orderLaser));

            // Straal: begint bij de laser (pivot links) en wordt elke frame zo lang als de afstand tot het raakpunt
            engine::GameObject& laser = spawn(region, "Laser", laserOrigin);
            static_cast<void>(addSprite(
                laser, textures.plain, {laserRange, laserThickness}, laserColor, orderLaser, {}, pivotLeftMiddle));
            static_cast<void>(laser.addComponent<LaserScript>(dot));
        }
    } // namespace

    engine::Scene& createPhysicsDemoScene(engine::SceneManager& sceneManager)
    {
        engine::Scene& scene = sceneManager.createScene("Physics demo");
        engine::Level& level = scene.createLevel("Physics level");
        engine::Region& region = level.createRegion("Arena");
        level.activateRegion(region);
        scene.activateLevel(level);

        const DemoTextures textures = makeTextures();
        buildArena(region, textures);
        buildBall(region, textures);
        buildLaser(region, textures);

        Line{} << "[Demo]    Physics-demo: B = trap tegen de bal, L = laser uitlezen.";
        return scene;
    }
} // namespace game
