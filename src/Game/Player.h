#pragma once
#include "Pterodactyl.h"
#include <vector>

#include <SFML/Graphics/RenderTarget.hpp>

class GameArt;

class Player
{
	static constexpr sf::Vector2f size{ 50.f, 50.f };
	sf::Vector2f position{ 100.f, 100.f };
	float velocityX = 0.f; // Pixels per second.
	float velocityY = 0.f;
	bool grounded = false;
	bool doubleJumpEnabled = false;
	bool jumpWasHeld = false;
	float runFrame = 0.f;
	float runBlinkDelay = 3.f;
	bool blinkThisRunCycle = false;
	float jumpBlinkRemaining = 0.f;
	float turnFrame = 0.f;
	float idleTime = 0.f;
	float wingFlapRemaining = 0.f;
	bool facingLeft = false;
	// Only the newest bird can carry the player. Earlier birds finish their exits.
	std::vector<Pterodactyl> pterodactyls;
	float carriedBlinkDelay = 3.f;
	float carriedBlinkRemaining = 0.f;

public:
	static constexpr float pterodactylFlapSpeed = 420.f;
	void enablePterodactyl(float chunkLeft, float chunkRight);
	bool hasPterodactyl() const { return !pterodactyls.empty() && pterodactyls.back().isCarrying(); }
	sf::FloatRect getPterodactylBounds() const;
	void applyPterodactylCollision(const Collision::Result& collision);
	enum class JumpAction { None, Jump, Flap };
	JumpAction update(float elapsedSeconds, bool jumpKey, float speed = 300.f, bool jumpPressed = false);
	void draw(sf::RenderTarget& target, const GameArt& art) const;
	sf::FloatRect getBounds() const;
	void spawn(sf::Vector2f feet);
	void reverseDirection();
	void enableDoubleJump() { doubleJumpEnabled = !grounded; }
	bool isFacingLeft() const { return facingLeft; }
	bool isRising() const { return velocityY < 0.f; }
	float getHorizontalVelocity() const { return velocityX; }
	bool isBraking() const { return facingLeft ? velocityX > 0.f : velocityX < 0.f; }
	void applyCollision(const Collision::Result& collision);
};
