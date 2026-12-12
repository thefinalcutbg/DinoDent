#pragma once

#include "Chunk.h"

#include <deque>
#include <optional>
#include <random>
#include <vector>

class GameArt;

class Level
{
	const GameArt& art;
	std::vector<std::string> chunkLayouts;
	struct Rotation
	{
		std::vector<std::size_t> lastUsed;
		std::size_t generatedCount = 0;
		std::size_t cycleStart = 0;
		std::optional<std::size_t> firstInCycle;
	};
	Rotation rightRotation;
	Rotation leftRotation;
	std::deque<Chunk> chunks;
	std::mt19937 randomEngine{ std::random_device{}() };
	float nextChunkX = 0.f;
	float previousChunkX = 0.f;
	bool repeatStartingChunk = true;
    int retryChunkCount = 0;

public:
	static constexpr float BottomY = Chunk::BottomY;
	Level(const GameArt& art);
	std::optional<sf::Vector2f> restart(sf::Vector2f playerSize, std::optional<float> deathX = std::nullopt);
	void startRun(const sf::FloatRect& view);
	void update(float seconds);
	void ensureView(const sf::FloatRect& view, bool runningLeft);
	void updateView(const sf::FloatRect& view, bool runningLeft, bool cameraMovingLeft);
	std::vector<Collider> getColliders() const;
	std::vector<Chunk::Pickup> collect(const sf::FloatRect& playerBounds);
	// Separate passes keep pickup particles in front of the player.
	void drawTerrain(sf::RenderTarget& target, const sf::FloatRect& view) const;
	void drawCollectibles(sf::RenderTarget& target, const sf::FloatRect& view) const;
	const std::vector<std::size_t>& getChunkLastUsed(bool runningLeft = false) const
	{ return runningLeft ? leftRotation.lastUsed : rightRotation.lastUsed; }
};
