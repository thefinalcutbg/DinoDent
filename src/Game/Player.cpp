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

Player::Player()
{
	rectangle.setSize({ 50.f, 50.f });
	rectangle.setOrigin({ 25.f, 25.f });
	rectangle.setPosition({ x, y });
	rectangle.setFillColor(sf::Color::Blue);
}

void Player::update(float elapsedSeconds, bool jumpKey, float speed, bool jumpPressed)
{
	constexpr float acceleration = 1200.f; // Reach the initial running speed in 0.25 seconds.
	constexpr float gravity = 2200.f;      // Pixels per second squared; positive Y is down.
	constexpr float jumpSpeed = 1000.f;
	constexpr float jumpReleaseSpeed = 250.f;
	wingFlapRemaining = std::max(0.f, wingFlapRemaining - elapsedSeconds);
	jumpBlinkRemaining = std::max(0.f, jumpBlinkRemaining - elapsedSeconds);

	// Terrain stops movement, but does not change the chosen running direction.
	const float targetSpeed = facingLeft ? -speed : speed;
	// Preserve momentum on reversal: brake through zero before accelerating back.
	constexpr float braking = 800.f;
	const bool reversing = velocityX * targetSpeed < 0.f;
	const float step = (reversing ? braking : acceleration) * elapsedSeconds;
	velocityX += std::clamp(targetSpeed - velocityX, -step, step);
	turnFrame = facingLeft ? std::min(5.f, turnFrame + 24.f * elapsedSeconds)
	                       : std::max(0.f, turnFrame - 24.f * elapsedSeconds);
	const bool freshJump = jumpPressed || (jumpKey && !jumpWasHeld);
	if ((jumpKey || jumpPressed) && grounded) {
		velocityY = -jumpSpeed; // Negative Y moves upward.
		jumpBlinkRemaining = jumpBlinkDuration();
	}
	else if (freshJump && doubleJumpEnabled) {
		velocityY = -jumpSpeed;
		doubleJumpEnabled = false;
		wingFlapRemaining = wingFlapSeconds;
		jumpBlinkRemaining = jumpBlinkDuration();
	}
	jumpWasHeld = jumpKey;
	if (grounded && !jumpKey && std::abs(velocityX) < 1.f)
		idleTime = std::fmod(idleTime + elapsedSeconds, idleEyesOpenSeconds + idleEyesClosedSeconds);
	else idleTime = 0.f;
	const bool running = grounded && !jumpKey && std::abs(velocityX) >= 1.f &&
	                     turnFrame == (facingLeft ? 5.f : 0.f);
	if (running) runBlinkDelay = std::max(0.f, runBlinkDelay - elapsedSeconds);
	else blinkThisRunCycle = false;

	// Releasing Space early cuts the ascent; holding keeps the full jump.
	if (!jumpKey && velocityY < -jumpReleaseSpeed) velocityY = -jumpReleaseSpeed;

	// Collision resolution restores ground support after movement.
	grounded = false;
	velocityY += gravity * elapsedSeconds;

	x += velocityX * elapsedSeconds;
	y += velocityY * elapsedSeconds;

	const float nextRunFrame = runFrame + 12.f * elapsedSeconds * std::abs(velocityX) / 400.f;
	if (nextRunFrame >= 6.f) {
		// Choose at the cycle boundary, so repeated draws never flicker between poses.
		blinkThisRunCycle = running && runBlinkDelay <= 0.f;
		if (blinkThisRunCycle) runBlinkDelay = nextRunBlinkDelay();
	}
	runFrame = std::fmod(nextRunFrame, 6.f);

	rectangle.setPosition({ x, y });
}

void Player::reverseDirection()
{
	facingLeft = !facingLeft;
}

sf::FloatRect Player::getBounds() const
{
	const float width = rectangle.getSize().x;
	const float height = rectangle.getSize().y;
	return sf::FloatRect({ x - width / 2.f, y - height / 2.f }, { width, height });
}

void Player::spawn(sf::Vector2f feet)
{
	x = feet.x;
	y = feet.y - rectangle.getSize().y / 2.f;
	velocityX = 0.f;
	velocityY = 0.f;
	grounded = true;
	doubleJumpEnabled = false;
	jumpWasHeld = false;
	runFrame = 0.f;
	runBlinkDelay = nextRunBlinkDelay();
	blinkThisRunCycle = false;
	jumpBlinkRemaining = 0.f;
	turnFrame = 0.f;
	idleTime = 0.f;
	wingFlapRemaining = 0.f;
	facingLeft = false;
	rectangle.setPosition({ x, y });
}


void Player::applyCollision(const Collision::Result& collision)
{
	x = collision.bounds.position.x + collision.bounds.size.x / 2.f;
	y = collision.bounds.position.y + collision.bounds.size.y / 2.f;
	if (collision.blockedX) velocityX = 0.f;
	if (collision.blockedY || collision.grounded) velocityY = 0.f;
	grounded = collision.grounded;
	if (grounded) {
		doubleJumpEnabled = false;
		wingFlapRemaining = 0.f;
		jumpBlinkRemaining = 0.f;
	}
	rectangle.setPosition({ x, y });
}


void Player::draw(sf::RenderTarget& target, const GameArt& art) const
{
	auto frame = AssetLoader::DINOSAUR_TURN_BEGIN;
	bool mirror = facingLeft;
	const sf::Vector2f feet{ x, y + rectangle.getSize().y / 2.f };
	// The original turning row includes both directions.
	if (turnFrame != (facingLeft ? 5.f : 0.f)) {
		frame = static_cast<AssetLoader::IMAGE_ID>(AssetLoader::DINOSAUR_TURN_BEGIN + static_cast<int>(std::round(turnFrame)));
		mirror = false;
	}
	else if (!grounded) {
		const int jumpFrame = velocityY < -80.f ? 2 : (velocityY > 80.f ? 4 : 3);
		frame = jumpBlinkRemaining > 0.f ? AssetLoader::DINOSAUR_IDLE_CLOSED
			: static_cast<AssetLoader::IMAGE_ID>(AssetLoader::DINOSAUR_JUMP_BEGIN + jumpFrame);
	}
	else if (std::abs(velocityX) < 1.f) {
		frame = idleTime >= idleEyesOpenSeconds ? AssetLoader::DINOSAUR_IDLE_CLOSED : AssetLoader::DINOSAUR_TURN_BEGIN;
	}
	else if (static_cast<int>(runFrame) == 0 && blinkThisRunCycle)
		frame = AssetLoader::DINOSAUR_IDLE_CLOSED;
	else frame = static_cast<AssetLoader::IMAGE_ID>(AssetLoader::DINOSAUR_RUN_BEGIN + static_cast<int>(runFrame));

	const bool wingsVisible = doubleJumpEnabled || wingFlapRemaining > 0.f;
	const float flapProgress = 1.f - wingFlapRemaining / wingFlapSeconds;
	const unsigned int wingFrame = wingFlapRemaining > 0.f
		? std::min(3u, static_cast<unsigned int>(flapProgress * 4.f)) : 0u;
	const float direction = turnFrame < 3.f ? 1.f : -1.f;
	const sf::Vector2f shoulder{ feet.x + direction * 3.f, feet.y - 27.f };
	if (wingsVisible)
		art.drawDinosaurWing(target, wingFrame, shoulder + sf::Vector2f(direction * 7.f, -5.f), direction < 0.f, true);
	if (!art.drawDinosaur(target, frame, feet, mirror)) target.draw(rectangle);
	if (wingsVisible) art.drawDinosaurWing(target, wingFrame, shoulder, direction < 0.f, false);
}
