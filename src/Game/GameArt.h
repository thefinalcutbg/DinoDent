#pragma once

#include "AssetLoader.h"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/Image.hpp>
#include <array>
#include <vector>
#include "TileType.h"

// GameArt caches pickup images for particles and the visible bounds of fossils.
class GameArt
{
    struct FossilRegion
    {
        AssetLoader::IMAGE_ID id;
        sf::IntRect bounds;
    };

    // Release GPU resources with the game, before Qt shuts down.
    sf::Texture muted, audible;
    std::vector<FossilRegion> fossils;
    std::array<sf::Image, 3> collectibleImages;
    static constexpr float dinosaurScale = 65.f / 200.f;

public:
    GameArt();
    void drawPterodactyl(sf::RenderTarget& target, sf::Vector2f center, bool left, float animation,
                         bool upsideDown = false) const;
    void drawBackground(sf::RenderTarget& target) const;
    void drawSoil(sf::RenderTarget& target, const sf::FloatRect& bounds) const;
    void drawGrass(sf::RenderTarget& target, const sf::FloatRect& bounds, bool leftCap, bool rightCap,
                   bool underside = false) const;
    void drawFossil(sf::RenderTarget& target, unsigned int variant, sf::Vector2f position,
                    const sf::FloatRect& soilBounds) const;
    std::size_t getFossilCount() const { return fossils.size(); }
    sf::Vector2f getFossilSize(unsigned int variant) const;
    void drawDinosaur(sf::RenderTarget& target, AssetLoader::IMAGE_ID frame, sf::Vector2f feet, bool left) const;
    void drawDinosaurWing(sf::RenderTarget& target, unsigned int frame, sf::Vector2f shoulder, bool left, bool farWing) const;
    void drawCollectible(sf::RenderTarget& target, TileType type, const sf::FloatRect& bounds) const;
    void drawSpeaker(sf::RenderTarget& target, sf::FloatRect bounds, bool enabled) const;
    void drawScore(sf::RenderTarget& target, unsigned int score, sf::Vector2f position = {16.f, 16.f}, float scale = 1.f) const;
    void drawDeathSummary(sf::RenderTarget& target, unsigned int teeth) const;
    void drawIntroHelp(sf::RenderTarget& target, const sf::FloatRect& playerOnScreen) const;
    const sf::Image& getCollectibleImage(TileType type) const { return collectibleImages[static_cast<std::size_t>(type) - 1]; }
};
