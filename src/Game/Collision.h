#pragma once

#include <SFML/Graphics/Rect.hpp>

#include <span>

struct Collider
{
	sf::FloatRect bounds;
	bool oneWay = false; // '=' platforms catch only downward movement.
};

namespace Collision
{
	struct Result
	{
		sf::FloatRect bounds;
		bool blockedX = false;
		bool blockedY = false;
		bool grounded = false;
	};

	Result move(sf::FloatRect previous, sf::Vector2f movement, std::span<const Collider> terrain,
	            bool atJumpPeak = false);
}
