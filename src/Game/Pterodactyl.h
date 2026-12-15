#pragma once

#include "Collision.h"
#include <SFML/Graphics/RenderTarget.hpp>

class GameArt;

class Pterodactyl
{
	enum class State { Carrying, FlyingAway, Falling };
	State state = State::Carrying;
	float chunkLeft;
	float chunkRight;
	float flapRemaining = 0.f;
	float remaining = 1.5f;
	float fallSpeed = 0.f;
	float animation = 0.f;
	sf::Vector2f position;
	bool facingLeft = false;

	static constexpr sf::Vector2f offset{ 0.f, -42.f };
	float flapTime() const;

public:
	Pterodactyl(float left, float right);
	bool isCarrying() const { return state == State::Carrying; }
	bool isFinished() const { return remaining <= 0.f; }
	void flap();
	void update(float seconds, float speed);
	static sf::FloatRect getBounds(sf::Vector2f playerPosition);
	void applyCollision(const Collision::Result& collision, sf::Vector2f playerPosition, bool left);
	void draw(sf::RenderTarget& target, const GameArt& art, sf::Vector2f playerPosition, bool left) const;
};
