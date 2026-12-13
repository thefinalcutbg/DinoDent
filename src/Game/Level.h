#pragma once

#include "Chunk.h"

#include <random>
#include <set>
#include <vector>

class GameArt;

class Level
{
	const GameArt& art;

	std::set<int> passedRight;
	std::set<int> passedLeft;

	Chunk currentChunk;
	Chunk leftChunk;
	Chunk rightChunk;

	std::mt19937 randomEngine{ std::random_device{}() };

	bool inIntro = true;

	unsigned int failedRetries = 0;

	Chunk generateNeighbor(bool left);
	void markAsPassed(int index, bool left);
	void trackPlayer(float playerX);

public:
	static constexpr float BottomY = Chunk::BottomY;

	Level(const GameArt& art);

	const sf::Vector2f spawnPosition;
	bool isInIntro() const { return inIntro; }
	void endIntro(const sf::FloatRect& view);
	void restart();
	void update(float seconds);

	std::vector<Collider> getColliders() const;
	std::vector<Chunk::Pickup> collect(const sf::FloatRect& playerBounds);

	// Separate passes keep pickup particles in front of the player.
	void drawTerrain(sf::RenderTarget& target, const sf::FloatRect& view) const;
	void drawCollectibles(sf::RenderTarget& target, const sf::FloatRect& view) const;
};
