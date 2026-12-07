#pragma once
#include "TileType.h"

#include <SFML/Graphics/RenderTarget.hpp>

#include <random>
#include <vector>

class GameArt;

// Opaque world-space pieces of the collected sprite, bursting in all directions with a short lifetime.
class PickupEffect
{
	struct Pixel
	{
		sf::Vector2f position;
		sf::Vector2f velocity;
		sf::Color color;
		float remaining;
	};
	std::vector<Pixel> pixels;

public:
	PickupEffect(const GameArt& art, TileType type, sf::FloatRect bounds, std::mt19937& random);

	void update(float seconds);

	bool finished() const { return pixels.empty(); }

	void draw(sf::RenderTarget& target) const;
};
