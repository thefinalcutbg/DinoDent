#pragma once

#include <SFML/Graphics/Image.hpp>
#include <string>
#include <vector>

struct AssetLoader
{
	enum IMAGE_ID : std::size_t
	{
		BACKGROUND, SOIL,
		REVERSE, 
		DOUBLE_JUMP,
		FOSSIL_BEGIN,
		FOSSIL_FINAL = FOSSIL_BEGIN + 17,
		TOOTH,
		GRASS_LEFT, 
		GRASS_MIDDLE, 
		GRASS_RIGHT,
		DINOSAUR_RUN_BEGIN,
		DINOSAUR_RUN_FINAL = DINOSAUR_RUN_BEGIN + 5,
		DINOSAUR_TURN_BEGIN,
		DINOSAUR_TURN_FINAL = DINOSAUR_TURN_BEGIN + 5,
		DINOSAUR_JUMP_BEGIN,
		DINOSAUR_JUMP_FINAL = DINOSAUR_JUMP_BEGIN + 5,
		DINOSAUR_IDLE_CLOSED,
		DINOSAUR_WING_BEGIN,
		DINOSAUR_WING_FINAL = DINOSAUR_WING_BEGIN + 3,
		INTRO_KEYBOARD,
		COLLECTED_TEETH,
		PTERODACTYL_BEGIN,
		PTERODACTYL_FINAL = PTERODACTYL_BEGIN + 5,
		IMAGE_COUNT
	};

	std::vector<sf::Image> images;
	std::vector<std::string> chunks;

	AssetLoader();

	const sf::Image& image(IMAGE_ID id) const { return images[id]; }
};
