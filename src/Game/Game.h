#pragma once

#include "Player.h"
#include "Level.h"
#include "GameArt.h"
#include "AssetLoader.h"

#include <SFML/Graphics/RenderTarget.hpp>

struct KeyInput;

class Game
{
	static constexpr float startingRunSpeed = 400;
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
	bool isInIntro() const { return level.isInIntro() && !dead; }

	bool isRunningLeft() const { return runningLeft; }
	unsigned int getScore() const { return score; }
	sf::FloatRect getPlayerBounds() const { return player.getBounds(); }
	sf::FloatRect getViewBounds() const { return { { cameraLeft, cameraTop }, { viewWidth, 600.f } }; }
};
