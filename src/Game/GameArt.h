#pragma once
#include "TileType.h"

#include "AssetLoader.h"

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/Image.hpp>
#include <array>
#include <vector>



// Textures are loaded once, shared by every chunk, and never affect collisions.
class GameArt
{
	sf::Texture background;
	sf::Texture introHelp;
	sf::Texture collectedTeethTitle;
	sf::Texture soil;
	std::array<sf::Texture, 3> grass;
	std::vector<sf::Texture> fossils;
	std::array<sf::Texture, 19> dinosaur;
	std::array<sf::Texture, 4> wings;
	std::array<sf::Texture, 6> pterodactyl;
	std::array<sf::Texture, 3> collectibles;
	std::array<sf::Image, 3> collectibleImages;
	static constexpr float dinosaurScale = 65.f / 200.f;

public:
	GameArt();
	void drawPterodactyl(sf::RenderTarget& target, sf::Vector2f center, bool left, float animation, float scale = 1.f) const;
	explicit GameArt(const AssetLoader& assets);
	void drawBackground(sf::RenderTarget& target) const;
	bool drawSoil(sf::RenderTarget& target, const sf::FloatRect& bounds) const;
	bool drawGrass(sf::RenderTarget& target, const sf::FloatRect& bounds, bool leftCap, bool rightCap,
	               bool underside = false) const;
	void drawFossil(sf::RenderTarget& target, unsigned int variant, sf::Vector2f position,
	                const sf::FloatRect& soilBounds) const;
	std::size_t getFossilCount() const { return fossils.size(); }
	sf::Vector2f getFossilSize(unsigned int variant) const;
	bool drawDinosaur(sf::RenderTarget& target, AssetLoader::IMAGE_ID frame, sf::Vector2f feet, bool left) const;
	void drawDinosaurWing(sf::RenderTarget& target, unsigned int frame, sf::Vector2f shoulder, bool left, bool farWing) const;
	void drawCollectible(sf::RenderTarget& target, TileType type, const sf::FloatRect& bounds, float animation = 0.f) const;
	void drawScore(sf::RenderTarget& target, unsigned int score, sf::Vector2f position = {16.f, 16.f}, float scale = 1.f) const;
	void drawDeathSummary(sf::RenderTarget& target, unsigned int teeth) const;
	void drawIntroHelp(sf::RenderTarget& target, const sf::FloatRect& playerOnScreen) const;
	const sf::Image& getCollectibleImage(TileType type) const { return collectibleImages[static_cast<std::size_t>(type) - 1]; }
};
