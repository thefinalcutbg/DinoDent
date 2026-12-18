#include "Player.h"
#include "GameArt.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace
{
	constexpr float idleEyesOpenSeconds = 2.f;
	constexpr float idleEyesClosedSeconds = 0.2f;
	constexpr float wingFlapSeconds = 0.3f;

	float nextRunBlinkDelay()
	{
		static std::mt19937 random{ std::random_device{}() };
		return std::uniform_real_distribution<float>(2.f, 5.f)(random);
	}

	float jumpBlinkDuration()
	{
		static std::mt19937 random{ std::random_device{}() };
		// Roughly one jump in five gets a single short closed-eye pose.
		return std::bernoulli_distribution(0.2)(random) ? 1.f / 12.f : 0.f;
	}
}

Player::JumpAction Player::update(float elapsedSeconds, bool jumpKey, float speed, bool jumpPressed)
{
	constexpr float acceleration = 1200.f; // Reach the initial running speed in 0.25 seconds.
	constexpr float gravity = 2200.f;      // Pixels per second squared; positive Y is down.
	constexpr float jumpSpeed = 1000.f;
	constexpr float jumpReleaseSpeed = 250.f;

	for (auto& bird : pterodactyls) bird.update(elapsedSeconds, speed);
	std::erase_if(pterodactyls, [](const Pterodactyl& bird) { return bird.isFinished(); });

	const bool flying = hasPterodactyl();
	carriedBlinkRemaining = std::max(0.f, carriedBlinkRemaining - elapsedSeconds);
	if (flying) {
		carriedBlinkDelay -= elapsedSeconds;
		if (carriedBlinkDelay <= 0.f) {
			carriedBlinkRemaining = 0.15f;
			carriedBlinkDelay = nextRunBlinkDelay();
		}
	}
	wingFlapRemaining = std::max(0.f, wingFlapRemaining - elapsedSeconds);
	jumpBlinkRemaining = std::max(0.f, jumpBlinkRemaining - elapsedSeconds);

	// Terrain stops movement, but does not change the chosen running direction.
	const float targetSpeed = facingLeft ? -speed : speed;
	// Preserve momentum on reversal: brake through zero before accelerating back.
	constexpr float braking = 800.f;
	const bool reversing = velocityX * targetSpeed < 0.f;
	const float step = (reversing ? braking : acceleration) * elapsedSeconds;
	velocityX += std::clamp(targetSpeed - velocityX, -step, step);
	if (flying) velocityX = targetSpeed;
	turnFrame = facingLeft ? std::min(5.f, turnFrame + 24.f * elapsedSeconds)
	                       : std::max(0.f, turnFrame - 24.f * elapsedSeconds);
	auto action = JumpAction::None;
	const bool freshJump = jumpPressed || (jumpKey && !jumpWasHeld);
	if ((jumpKey || jumpPressed) && grounded) {
		action = flying ? JumpAction::Flap : JumpAction::Jump;
		velocityY = -jumpSpeed; // Negative Y moves upward.
		jumpBlinkRemaining = jumpBlinkDuration();
	}
	else if (freshJump && (doubleJumpEnabled || flying)) {
		action = JumpAction::Flap;
		velocityY = flying ? -pterodactylFlapSpeed : -jumpSpeed;
		if (!flying) {
			doubleJumpEnabled = false;
			wingFlapRemaining = wingFlapSeconds;
		}
		else pterodactyls.back().flap();
		jumpBlinkRemaining = jumpBlinkDuration();
	}
	jumpWasHeld = jumpKey;
	if (grounded && !jumpKey && std::abs(velocityX) < 1.f)
		idleTime = std::fmod(idleTime + elapsedSeconds, idleEyesOpenSeconds + idleEyesClosedSeconds);
	else idleTime = 0.f;
	const bool running = grounded && !jumpKey && std::abs(velocityX) >= 1.f &&
	                     turnFrame == (facingLeft ? 5.f : 0.f);
	if (running && !isBraking()) runBlinkDelay = std::max(0.f, runBlinkDelay - elapsedSeconds);
	else blinkThisRunCycle = false;

	// Releasing Space early cuts the ascent; holding keeps the full jump.
	if (!flying && !jumpKey && velocityY < -jumpReleaseSpeed) velocityY = -jumpReleaseSpeed;

	// Collision resolution restores ground support after movement.
	grounded = false;
	velocityY += (flying ? 1200.f : gravity) * elapsedSeconds;
	if (flying) velocityY = std::min(velocityY, 650.f);

	position.x += velocityX * elapsedSeconds;
	position.y += velocityY * elapsedSeconds;

	const float nextRunFrame = runFrame + 12.f * elapsedSeconds * std::abs(velocityX) / 400.f;
	if (nextRunFrame >= 6.f) {
		// Choose at the cycle boundary, so repeated draws never flicker between poses.
		blinkThisRunCycle = running && !isBraking() && runBlinkDelay <= 0.f;
		if (blinkThisRunCycle) runBlinkDelay = nextRunBlinkDelay();
	}
	runFrame = std::fmod(nextRunFrame, 6.f);
	return action;
}

void Player::enablePterodactyl(float chunkLeft, float chunkRight)
{
	// An extra pickup cannot change the current ride's destination or add lift.
	if (hasPterodactyl()) return;
	pterodactyls.emplace_back(chunkLeft, chunkRight);
	carriedBlinkDelay = nextRunBlinkDelay();
	carriedBlinkRemaining = 0.f;
	// Lift off immediately, including when collected at ground level.
	velocityY = -pterodactylFlapSpeed;
	grounded = false;
}

sf::FloatRect Player::getPterodactylBounds() const
{
	return Pterodactyl::getBounds(position);
}

void Player::applyPterodactylCollision(const Collision::Result& collision)
{
	if (hasPterodactyl()) pterodactyls.back().applyCollision(collision, position, facingLeft);
}

void Player::reverseDirection()
{
	facingLeft = !facingLeft;
}

sf::FloatRect Player::getBounds() const
{
	return { position - size / 2.f, size };
}

void Player::spawn(sf::Vector2f feet)
{
	*this = Player{};
	position = feet - sf::Vector2f(0.f, size.y / 2.f);
	grounded = true;
	runBlinkDelay = nextRunBlinkDelay();
}

void Player::applyCollision(const Collision::Result& collision)
{
	position = collision.bounds.getCenter();
	if (collision.blockedX) velocityX = 0.f;
	if (collision.blockedY || collision.grounded) velocityY = 0.f;
	grounded = collision.grounded;
	applyPterodactylCollision(collision);
	if (grounded) {
		doubleJumpEnabled = false;
		wingFlapRemaining = 0.f;
		jumpBlinkRemaining = 0.f;
	}
}

void Player::draw(sf::RenderTarget& target, const GameArt& art) const
{
	const bool flying = hasPterodactyl();
	auto frame = AssetLoader::DINOSAUR_TURN_BEGIN;
	bool mirror = facingLeft;
	const sf::Vector2f feet{ position.x, position.y + size.y / 2.f };
	// The original turning row includes both directions.
	if (turnFrame != (facingLeft ? 5.f : 0.f)) {
		frame = static_cast<AssetLoader::IMAGE_ID>(AssetLoader::DINOSAUR_TURN_BEGIN + static_cast<int>(std::round(turnFrame)));
		mirror = false;
	}
	else if (!grounded) {
		// Keep the legs tucked while carried; the forward-leg pose is for ordinary falls.
		const int jumpFrame = velocityY < -80.f ? 2 : (velocityY > 80.f && !flying ? 4 : 3);
		const bool blinking = flying ? carriedBlinkRemaining > 0.f : jumpBlinkRemaining > 0.f;
		frame = blinking ? AssetLoader::DINOSAUR_IDLE_CLOSED
			: static_cast<AssetLoader::IMAGE_ID>(AssetLoader::DINOSAUR_JUMP_BEGIN + jumpFrame);
	}
	else if (std::abs(velocityX) < 1.f) {
		frame = idleTime >= idleEyesOpenSeconds ? AssetLoader::DINOSAUR_IDLE_CLOSED : AssetLoader::DINOSAUR_TURN_BEGIN;
	}
	else if (static_cast<int>(runFrame) == 0 && blinkThisRunCycle)
		frame = AssetLoader::DINOSAUR_IDLE_CLOSED;
	else frame = static_cast<AssetLoader::IMAGE_ID>(AssetLoader::DINOSAUR_RUN_BEGIN + static_cast<int>(runFrame));

	const bool wingsVisible = !flying && (doubleJumpEnabled || wingFlapRemaining > 0.f);
	const float flapProgress = 1.f - wingFlapRemaining / wingFlapSeconds;
	const unsigned int wingFrame = wingFlapRemaining > 0.f
		? std::min(3u, static_cast<unsigned int>(flapProgress * 4.f)) : 0u;
	const float direction = turnFrame < 3.f ? 1.f : -1.f;
	const sf::Vector2f shoulder{ feet.x + direction * 3.f, feet.y - 27.f };
	if (wingsVisible)
		art.drawDinosaurWing(target, wingFrame, shoulder + sf::Vector2f(direction * 7.f, -5.f), direction < 0.f, true);
	art.drawDinosaur(target, frame, feet, mirror);
	if (wingsVisible) art.drawDinosaurWing(target, wingFrame, shoulder, direction < 0.f, false);
	for (const auto& bird : pterodactyls) bird.draw(target, art, position, facingLeft);
}
