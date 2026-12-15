#pragma once
#include "TileType.h"
#include "PickupEffect.h"
#include "Collision.h"

#include <SFML/Graphics/RenderTarget.hpp>
#include <string>
#include <vector>

class GameArt;

class Chunk
{
	std::vector<std::string> rows;

public:
	static constexpr float tileSize = 50.f;
	static constexpr float BottomY = 600.f;

	static constexpr int StartingIndex = -1;

	int layoutIndex;
	float width;
	float height;
	float left;
	float right;
	bool passed = false;
	bool retry = false;

	explicit Chunk(int index = StartingIndex, float edgeX = 0.f, bool mirrored = false);

	void drawTerrain(sf::RenderTarget& target, const GameArt& art) const;
	void placeFossils(const GameArt& art);
	void drawGrass(sf::RenderTarget& target, const GameArt& art,
	               std::span<const sf::FloatRect> groundTops = {}, std::span<const sf::FloatRect> groundBottoms = {}) const;

	const std::vector<std::string>& getRows() const { return rows; }
	bool isRunningLeft() const { return runningLeft; }
	bool wouldPass(bool leftward) const { return layoutIndex >= 0 && !passed && runningLeft == leftward; }

	struct Pickup
	{
		TileType type;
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

private:
	std::vector<PickupEffect> pickupEffects;
	float collectibleAnimation = 0.f;
	char tileAt(int row, int column) const;
	int terrainRunEnd(int row, int column) const;
	sf::FloatRect terrainBounds(int row, int first, int end) const;
	struct TileRange { int firstRow, endRow, firstColumn, endColumn; };
	TileRange tilesIn(const sf::FloatRect& bounds) const;
	struct Fossil
	{
		sf::Vector2f center;
		unsigned int variant;
	};
	std::vector<Fossil> fossils;
	bool runningLeft = false;
};
