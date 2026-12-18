#include "Game.h"
#include <algorithm>
#include <cmath>

Game::Game() : level(art)
{
	player.spawn(level.spawnPosition);
	cameraLeft = level.spawnPosition.x - viewWidth / 2.f;
}

void Game::restart()
{
	if (!dead) return;
	level.restart();
	player.spawn(level.spawnPosition);
	cameraLeft = level.spawnPosition.x - viewWidth / 2.f;
	cameraTop = 0.f;
	cameraVelocity = 0.f;
	cameraTurning = false;
	dead = false;
	isPaused = false;
	runSpeed = startingRunSpeed;
	score = 0;
}

void Game::pauseGame()
{
	if (dead || isInIntro()) return;
	isPaused = true;
}

void Game::setViewWidth(float width)
{
	if (width <= 0.f || width == viewWidth) return;
	viewWidth = width;
	if (isInIntro()) {
		cameraLeft = player.getBounds().getCenter().x - viewWidth / 2.f;
	}
}

void Game::update(float elapsedSeconds, bool jumpKey, bool jumpPressed)
{
	if (jumpKey || jumpPressed) isPaused = false;

	if (isPaused) return;

	// Collectible pterodactyls and pickup effects share the level animation clock.
	level.update(elapsedSeconds);

	if (dead) return;

	if (jumpKey || jumpPressed) level.endIntro(getViewBounds());
	const auto previousBounds = player.getBounds();
	const auto previousBirdBounds = player.getPterodactylBounds();

	if (!isInIntro() && !player.hasPterodactyl() && runSpeed < 700) {
		runSpeed += 7.f * elapsedSeconds;
	}

	const bool wasRising = player.isRising();
	const auto action = player.update(elapsedSeconds, jumpKey, runSpeed, jumpPressed);
	if (action == Player::JumpAction::Jump) sounds.play(SoundManager::Jump);
	if (action == Player::JumpAction::Flap) sounds.play(SoundManager::Flap);

	const auto terrain = level.getColliders();
	const auto movement = player.getBounds().position - previousBounds.position;
	const bool atJumpPeak = wasRising && !player.isRising() && !player.hasPterodactyl();
	player.applyCollision(Collision::move(previousBounds, movement, terrain, atJumpPeak));
	if (player.hasPterodactyl()) {
		const auto resolvedMovement = player.getBounds().position - previousBounds.position;
		player.applyPterodactylCollision(Collision::move(previousBirdBounds, resolvedMovement, terrain));
		// Also catch terrain already overlapping the wing envelope at attachment.
		for (const auto& surface : terrain)
			if (!surface.oneWay && player.getPterodactylBounds().findIntersection(surface.bounds))
				player.applyPterodactylCollision({ player.getPterodactylBounds(), true, false, false });
	}

	const auto bounds = player.getBounds();

	for (const auto& pickup : level.collect(bounds)) {
		switch (pickup.type) {
		case TileType::TOOTH:
			++score;
			sounds.play(SoundManager::Tooth);
			break;
		case TileType::REVERSE_ARROW:
			sounds.play(SoundManager::PowerUp);
			player.reverseDirection();
			cameraTurning = true;
			break;
		case TileType::DOUBLE_JUMP:
			sounds.play(SoundManager::PowerUp);
			player.enableDoubleJump();
			break;
		case TileType::PTERODACTYL:
			if (player.hasPterodactyl()) break;
			// Follow the bird toward its chunk's original exit, even on a return trip.
			if (isRunningLeft() != pickup.runningLeft) {
				player.reverseDirection();
				cameraTurning = true;
			}
			player.enablePterodactyl(pickup.chunkLeft, pickup.chunkRight);
			sounds.play(SoundManager::Flap);
			break;
		}
	}

	if (bounds.position.y >= Level::BottomY) {
		dead = true;
		return;
	}
	const auto playerCenter = bounds.getCenter();
	// Keep gentle pressure from behind, and follow faster when the player advances.
	// Flight uses the same speed as running, including camera catch-up limits.
	const float autoScrollSpeed = runSpeed * 0.7f;
	// Follow actual momentum through a turn; scrolling in the new direction
	// while the dinosaur is still braking can push it out of the opposite edge.
	const float error = playerCenter.x - (cameraLeft + viewWidth * 0.5f);
	float targetCameraSpeed = player.getHorizontalVelocity() + error * 4.f;
	if (!cameraTurning)
		targetCameraSpeed = isRunningLeft() ? std::min(-autoScrollSpeed, targetCameraSpeed)
		                                   : std::max(autoScrollSpeed, targetCameraSpeed);
	targetCameraSpeed = std::clamp(targetCameraSpeed, -runSpeed * 1.5f, runSpeed * 1.5f);
	const float cameraAcceleration = cameraTurning ? 2400.f : (player.isBraking() ? 800.f : 1200.f);
	cameraVelocity += std::clamp(targetCameraSpeed - cameraVelocity,
	                             -cameraAcceleration * elapsedSeconds, cameraAcceleration * elapsedSeconds);
	const float previousCameraLeft = cameraLeft;
	cameraLeft += cameraVelocity * elapsedSeconds;
	if (cameraTurning) {
		// A fixed safe region protects narrow views and rapid repeated turns.
		// It does not switch sides when velocity crosses zero.
		const float margin = std::min(viewWidth * 0.5f, bounds.size.x * 0.5f + viewWidth * 0.1f);
		cameraLeft = std::clamp(cameraLeft, playerCenter.x - viewWidth + margin, playerCenter.x - margin);
		if (elapsedSeconds > 0.f)
			cameraVelocity = (cameraLeft - previousCameraLeft) / elapsedSeconds;
		if (!player.isBraking() &&
		    std::abs(playerCenter.x - (cameraLeft + viewWidth * 0.5f)) < viewWidth * 0.05f + runSpeed * elapsedSeconds &&
		    std::abs(cameraVelocity - player.getHorizontalVelocity()) < runSpeed * 0.1f)
			cameraTurning = false;
	}
	if (cameraVelocity < 0.f ? bounds.position.x > cameraLeft + viewWidth
	                         : bounds.position.x + bounds.size.x < cameraLeft) {
		dead = true;
		return;
	}
	// Once the player reaches the upper tracking line, keep them at that
	// screen height on both ascent and descent until the camera reaches bottom.
	cameraTop = std::min(playerCenter.y - 150.f, Level::BottomY - 600.f);
}

static sf::FloatRect speakerBounds(float width)
{
	return { { width - 60.f, 12.f }, { 48.f, 48.f } };
}

void Game::handleClick(sf::Vector2f position, float hudWidth)
{
	if (speakerBounds(hudWidth).contains(position)) sounds.toggle();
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
	if (!dead) art.drawScore(target, score);
	if (isInIntro()) {
		auto playerOnScreen = player.getBounds();
		playerOnScreen.position -= getViewBounds().position;
		art.drawIntroHelp(target, playerOnScreen);
	}
	if (dead) ranking.draw(target, viewWidth);
	art.drawSpeaker(target, speakerBounds(viewWidth), sounds.isEnabled());
	target.setView(previousView);
}
