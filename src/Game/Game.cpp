#include "Game.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr unsigned int toothPoints = 1;
}

Game::Game() : level(art)
{
	const auto spawn = level.restart(player.getBounds().size);

	if (spawn) {
		player.spawn(*spawn);
		cameraLeft = spawn->x - viewWidth / 2.f;
	}
}

void Game::restart()
{
	const auto bounds = player.getBounds();
	const auto spawn = level.restart(bounds.size, dead
	    ? std::optional<float>(bounds.position.x + bounds.size.x / 2.f) : std::nullopt);
	cameraLeft = 0.f;
	cameraTop = 0.f;
	cameraVelocity = 0.f;
	cameraTurning = false;
	runStarted = dead;
	dead = false;
	isPaused = false;
	runSpeed = startingRunSpeed;
	runningLeft = false;
	score = 0;
	if (spawn) {
		player.spawn(*spawn);
		cameraLeft = spawn->x - viewWidth / 2.f;
		cameraTop = std::min(spawn->y - bounds.size.y / 2.f - 150.f, Level::BottomY - 600.f);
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
#include <QDebug>
void Game::update(float elapsedSeconds, bool jumpKey, bool jumpPressed)
{
	if (jumpKey || jumpPressed) isPaused = false;

	if (isPaused) return;

	// Collectible pterodactyls and pickup effects share the level animation clock.
	level.update(elapsedSeconds);

	if (dead) return;

	if (!runStarted && (jumpKey || jumpPressed)) {
		runStarted = true;
		level.startRun(getViewBounds());
	}
	const auto previousBounds = player.getBounds();
	const auto previousBirdBounds = player.getPterodactylBounds();
	const bool wasFlying = player.hasPterodactyl();

	if (runStarted && !player.hasPterodactyl() && runSpeed < 700) {
		runSpeed += 7.f * elapsedSeconds;
		qDebug() << "Run speed: " << runSpeed << " seconds elapsed: " << elapsedSeconds;
	}

	player.update(elapsedSeconds, jumpKey, runSpeed, jumpPressed);

	auto terrain = level.getColliders();
	auto movement = player.getBounds().position - previousBounds.position;
	auto collision = Collision::move(previousBounds, movement, terrain);
	
	player.applyCollision(collision);
	if (wasFlying && player.hasPterodactyl()) {
		const auto resolvedMovement = player.getBounds().position - previousBounds.position;
		player.applyPterodactylCollision(Collision::move(previousBirdBounds, resolvedMovement, terrain));
		// Also catch terrain already overlapping the wing envelope at attachment.
		for (const auto& surface : terrain)
			if (!surface.oneWay && player.getPterodactylBounds().findIntersection(surface.bounds))
				player.applyPterodactylCollision({ player.getPterodactylBounds(), true, false, false });
	}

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
			cameraTurning = true;
			break;
		case TileType::DOUBLE_JUMP:
			player.enableDoubleJump();
			break;
		case TileType::PTERODACTYL:
			if (player.hasPterodactyl()) break;
			// Follow the bird toward its chunk's original exit, even on a return trip.
			if (runningLeft != pickup.runningLeft) {
				runningLeft = pickup.runningLeft;
				player.reverseDirection();
				cameraTurning = true;
			}
			player.enablePterodactyl(pickup.chunkLeft, pickup.chunkRight);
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
	// Flight uses the same speed as running, including camera catch-up limits.
	const float cameraRunSpeed = runSpeed;
	const float autoScrollSpeed = cameraRunSpeed * 0.7f;
	// Follow actual momentum through a turn; scrolling in the new direction
	// while the dinosaur is still braking can push it out of the opposite edge.
	const float error = playerCenter - (cameraLeft + viewWidth * 0.5f);
	float targetCameraSpeed = player.getHorizontalVelocity() + error * 4.f;
	if (!cameraTurning)
		targetCameraSpeed = runningLeft ? std::min(-autoScrollSpeed, targetCameraSpeed)
		                               : std::max(autoScrollSpeed, targetCameraSpeed);
	targetCameraSpeed = std::clamp(targetCameraSpeed, -cameraRunSpeed * 1.5f, cameraRunSpeed * 1.5f);
	const float cameraAcceleration = cameraTurning ? 2400.f : (player.isBraking() ? 800.f : 1200.f);
	cameraVelocity += std::clamp(targetCameraSpeed - cameraVelocity,
	                             -cameraAcceleration * elapsedSeconds, cameraAcceleration * elapsedSeconds);
	const float previousCameraLeft = cameraLeft;
	const float scrollDistance = cameraVelocity * elapsedSeconds;
	cameraLeft += scrollDistance;
	if (cameraTurning) {
		// A fixed safe region protects narrow views and rapid repeated turns.
		// It does not switch sides when velocity crosses zero.
		const float halfPlayer = position.size.x * 0.5f;
		const float margin = std::min(viewWidth * 0.5f, halfPlayer + viewWidth * 0.1f);
		cameraLeft = std::clamp(cameraLeft, playerCenter - viewWidth + margin, playerCenter - margin);
		if (elapsedSeconds > 0.f)
			cameraVelocity = (cameraLeft - previousCameraLeft) / elapsedSeconds;
		if (!player.isBraking() &&
		    std::abs(playerCenter - (cameraLeft + viewWidth * 0.5f)) < viewWidth * 0.05f + cameraRunSpeed * elapsedSeconds &&
		    std::abs(cameraVelocity - player.getHorizontalVelocity()) < cameraRunSpeed * 0.1f)
			cameraTurning = false;
	}
	const bool cameraMovingLeft = cameraVelocity < 0.f;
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
