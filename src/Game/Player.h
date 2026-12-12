#pragma once
#include "Collision.h"
#include <vector>

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

struct KeyInput;
class GameArt;

class Player
{
	float x = 100.f;
	float y = 100.f;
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
	bool pterodactylActive = false;
	float flightChunkLeft = 0.f;
	float flightChunkRight = 0.f;
	float pterodactylAnimation = 0.f;
	float pterodactylFlapRemaining = 0.f;
	float carriedBlinkDelay = 3.f;
	float carriedBlinkRemaining = 0.f;
	struct DepartingPterodactyl {
		sf::Vector2f position;
		float direction;
		bool dead;
		float animation;
		float fallSpeed = 0.f;
		float remaining = 1.5f;
	};
	std::vector<DepartingPterodactyl> departingPterodactyls;
	float flapTime() const;
	void releasePterodactyl(bool dead = false);
	sf::RectangleShape rectangle;

public:
	Player();
	static constexpr float pterodactylSpeed = 400.f;
	static constexpr float pterodactylFlapSpeed = 420.f;
	void enablePterodactyl(float chunkLeft, float chunkRight);
	bool hasPterodactyl() const { return pterodactylActive; }
	sf::FloatRect getPterodactylBounds() const;
	void applyPterodactylCollision(const Collision::Result& collision);
	void update(float elapsedSeconds, bool jumpKey, float speed = 300.f, bool jumpPressed = false);
	void draw(sf::RenderTarget& target, const GameArt& art) const;
	sf::FloatRect getBounds() const;
	void spawn(sf::Vector2f feet);
	void reverseDirection();
	void enableDoubleJump() { doubleJumpEnabled = !grounded; }
	bool hasDoubleJump() const { return doubleJumpEnabled; }
	float getHorizontalVelocity() const { return velocityX; }
	bool isBraking() const { return facingLeft ? velocityX > 0.f : velocityX < 0.f; }
	void applyCollision(const Collision::Result& collision);
};
