#pragma once
#include "TileType.h"
#include "PickupEffect.h"
#include "Collision.h"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <string>
#include <vector>

class GameArt;

class Chunk
{
public:
	static constexpr float tileSize = 50.f;
	static constexpr float BottomY = 600.f;

	explicit Chunk(const std::string& layout, float edgeX = 0.f, bool mirrored = false);

	void drawTerrain(sf::RenderTarget& target, const GameArt& art) const;
	void placeFossils(const GameArt& art);
	void drawGrass(sf::RenderTarget& target, const GameArt& art,
	               std::span<const sf::FloatRect> groundTops = {}, std::span<const sf::FloatRect> groundBottoms = {}) const;

	const std::vector<std::string>& getRows() const { return rows; }
	const std::string& getOriginalLayout() const { return originalLayout; }
	bool isRunningLeft() const { return runningLeft; }

	struct Pickup
	{
		TileType type;
		sf::Vector2f position; // Top-left of the collected tile in world coordinates.
		float chunkLeft;
		float chunkRight;
		bool runningLeft;
	};

	std::vector<Pickup> collect(const sf::FloatRect& playerBounds, const GameArt& art, std::mt19937& random);
	void updatePickupEffects(float seconds);
	void drawCollectibles(sf::RenderTarget& target, const GameArt& art) const;
	std::vector<Collider> getColliders() const;
	std::vector<sf::FloatRect> getGroundTops() const;
	std::vector<sf::FloatRect> getGroundBottoms() const;
	float getWidth() const;
	float getRight() const { return startX + m_width; }

private:
	std::string originalLayout;
	std::vector<std::string> rows;
	std::vector<PickupEffect> pickupEffects;
	float collectibleAnimation = 0.f;
	char tileAt(int row, int column) const;
	int terrainRunEnd(int row, int column) const;
	sf::FloatRect terrainBounds(int row, int first, int end) const;
	struct Fossil
	{
		sf::Vector2f center;
		unsigned int variant;
	};
	std::vector<Fossil> fossils;
	float m_width = 0.f;
	float startX = 0.f;
	bool runningLeft = false;
};
