#pragma once

#include "Player.h"
#include "Level.h"
#include "GameArt.h"
#include "RankingOverlay.h"
#include "SoundManager.h"

#include <SFML/Graphics/RenderTarget.hpp>

class Game
{
	static constexpr float startingRunSpeed = 400;
	GameArt art;
	SoundManager sounds;
	RankingOverlay ranking;
	Player player;
	Level level;
	float cameraLeft = 0.f;
	float cameraTop = 0.f;
	float cameraVelocity = 0.f;
	bool cameraTurning = false;
	float viewWidth = 800.f;
	float runSpeed = startingRunSpeed;
	bool dead = false;
	unsigned int score = 0;
	bool isPaused = false;

public:
	Game();
	void pauseGame();
	void handleClick(sf::Vector2f position, float hudWidth);
	RankingOverlay& leaderboard() { return ranking; }
	void scrollRanking(float dt, int direction) { ranking.update(dt, direction); }
	void restart();
	void update(float elapsedSeconds, bool jumpKey, bool jumpPressed = false);
	void draw(sf::RenderTarget& target) const;
	void setViewWidth(float width);

	bool isDead() const { return dead; }
	bool isInIntro() const { return level.isInIntro() && !dead; }

	bool isRunningLeft() const { return player.isFacingLeft(); }
	unsigned int getScore() const { return score; }
	sf::FloatRect getPlayerBounds() const { return player.getBounds(); }
	sf::FloatRect getViewBounds() const { return { { cameraLeft, cameraTop }, { viewWidth, 600.f } }; }
};
