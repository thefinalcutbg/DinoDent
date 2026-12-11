#pragma once

#include "Player.h"
#include "Level.h"
#include "GameArt.h"
#include "AssetLoader.h"

#include <SFML/Graphics/RenderTarget.hpp>
#include <vector>

struct KeyInput;

class Game
{
	static constexpr float startingRunSpeed = 450;
	GameArt art;
	Player player;
	Level level;
	float cameraLeft = 0.f;
	float cameraTop = 0.f;
	float cameraVelocity = 0.f;
	bool cameraTurning = false;
	float viewWidth = 800.f;
	float runSpeed = startingRunSpeed;
	bool dead = false;
	bool runStarted = false;
	bool runningLeft = false;
	unsigned int score = 0;
	bool isPaused = false;

public:
	Game();
	void pauseGame();
	void restart();
	void update(float elapsedSeconds, bool jumpKey, bool jumpPressed = false);
	void draw(sf::RenderTarget& target) const;
	void setViewWidth(float width);

	bool isDead() const { return dead; }
	bool isInIntro() const { return !runStarted && !dead; }

	bool isRunningLeft() const { return runningLeft; }
	unsigned int getScore() const { return score; }
	// Generation order per layout; zero means not yet used this run.
	const std::vector<std::size_t>& getChunkLastUsed(bool runningLeft = false) const { return level.getChunkLastUsed(runningLeft); }
	sf::FloatRect getPlayerBounds() const { return player.getBounds(); }
	sf::FloatRect getViewBounds() const { return { { cameraLeft, cameraTop }, { viewWidth, 600.f } }; }
};
