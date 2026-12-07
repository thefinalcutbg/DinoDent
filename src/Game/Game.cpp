#include "Game.h"
#include <algorithm>

namespace
{
	constexpr unsigned int toothPoints = 1;
}

Game::Game() : level(AssetLoader(), art)
{
	const auto spawn = level.restart(player.getBounds().size.x);

	if (spawn) {
		player.spawn(*spawn);
		cameraLeft = spawn->x - viewWidth / 2.f;
	}
}

void Game::restart()
{
	cameraLeft = 0.f;
	cameraTop = 0.f;
	cameraVelocity = 0.f;
	runStarted = dead;
	dead = false;
	isPaused = false;
	runSpeed = startingRunSpeed;
	runningLeft = false;
	score = 0;
	const auto spawn = level.restart(player.getBounds().size.x);
	if (spawn) {
		player.spawn(*spawn);
		cameraLeft = spawn->x - viewWidth / 2.f;
	}

	if (runStarted) level.startRun(getViewBounds());
	else level.ensureView(getViewBounds(), runningLeft);
}

void Game::pauseGame()	
{
	if (dead || !runStarted) return;
	isPaused = true;
}

void Game::setViewWidth(float width)
{
	if (width <= 0.f) return;
	const float previousWidth = viewWidth;
	viewWidth = width;

	if (!runStarted && !dead && width != previousWidth) {
		const auto bounds = player.getBounds();
		cameraLeft = bounds.position.x + bounds.size.x / 2.f - viewWidth / 2.f;
	}

	level.ensureView(getViewBounds(), runningLeft);
}

void Game::update(float elapsedSeconds, bool jumpKey, bool jumpPressed)
{
	level.update(elapsedSeconds);

	if (jumpKey || jumpPressed) isPaused = false;

	if (dead || isPaused) return;

	if (!runStarted && (jumpKey || jumpPressed)) {
		runStarted = true;
		level.startRun(getViewBounds());
	}
	const auto previousBounds = player.getBounds();

	if (runStarted && runSpeed < 700) {
		runSpeed += 3.5f * elapsedSeconds;
	}

	player.update(elapsedSeconds, jumpKey, runSpeed, jumpPressed);

	auto terrain = level.getColliders();
	auto movement = player.getBounds().position - previousBounds.position;
	auto collision = Collision::move(previousBounds, movement, terrain);
	
	player.applyCollision(collision);

	const auto position = player.getBounds();

	const auto pickedUp = level.collect(position);

	for (const auto& pickup : pickedUp) {
		switch (pickup.type) {
		case TileType::TOOTH:
			score += toothPoints;
			break;
		case TileType::REVERSE_ARROW:
			runningLeft = !runningLeft;
			player.reverseDirection();
			break;
		case TileType::DOUBLE_JUMP:
			player.enableDoubleJump();
			break;
		default:
			break;
		}
	}

	if (position.position.y >= Level::BottomY) {
		dead = true;
		return;
	}
	const float playerCenter = position.position.x + position.size.x / 2.f;
	// Keep gentle pressure from behind, and follow faster when the player advances.
	const float autoScrollSpeed = runSpeed * 0.7f;
	// Track with velocity, never a positional snap when the direction changes.
	// The old min/max position clamp jumped to a different tracking line as the
	// camera crossed zero; stored cameraVelocity also ignored that extra movement.
	const float error = playerCenter - (cameraLeft + viewWidth * 0.5f);
	float targetCameraSpeed = player.getHorizontalVelocity() + error * 4.f;
	targetCameraSpeed = runningLeft ? std::min(-autoScrollSpeed, targetCameraSpeed)
	                               : std::max(autoScrollSpeed, targetCameraSpeed);
	targetCameraSpeed = std::clamp(targetCameraSpeed, -runSpeed * 1.5f, runSpeed * 1.5f);
	const float cameraAcceleration = player.isBraking() ? 800.f : 1200.f;
	cameraVelocity += std::clamp(targetCameraSpeed - cameraVelocity,
	                             -cameraAcceleration * elapsedSeconds, cameraAcceleration * elapsedSeconds);
	const bool cameraMovingLeft = cameraVelocity < 0.f;
	const float scrollDistance = cameraVelocity * elapsedSeconds;
	cameraLeft += scrollDistance;
	if (cameraMovingLeft ? position.position.x > cameraLeft + viewWidth
	                : position.position.x + position.size.x < cameraLeft) {
		dead = true;
		return;
	}
	// Once the player reaches the upper tracking line, keep them at that
	// screen height on both ascent and descent until the camera reaches bottom.
	const float playerCenterY = position.position.y + position.size.y / 2.f;
	cameraTop = std::min(playerCenterY - 150.f, Level::BottomY - 600.f);
	level.updateView(getViewBounds(), runningLeft, cameraMovingLeft);
}

void Game::draw(sf::RenderTarget& target) const
{
	const auto previousView = target.getView();
	target.setView(sf::View(getViewBounds()));
	art.drawBackground(target);
	level.drawTerrain(target, getViewBounds());
	if (!dead) player.draw(target, art);
	// Collectibles and their particle bursts appear in front of the player.
	level.drawCollectibles(target, getViewBounds());
	target.setView(sf::View(sf::FloatRect({ 0.f, 0.f }, { viewWidth, 600.f })));
	art.drawScore(target, score);
	if (isInIntro()) {
		auto playerOnScreen = player.getBounds();
		playerOnScreen.position -= getViewBounds().position;
		art.drawIntroHelp(target, playerOnScreen);
	}
	if (dead) art.drawDeathSummary(target, score);
	target.setView(previousView);
}
