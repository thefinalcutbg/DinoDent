#pragma once

#include <SFML/Graphics/Texture.hpp>
#include <string>
#include <vector>

namespace AssetLoader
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

	const sf::Texture& image(IMAGE_ID id);

	const std::vector<std::string>& getChunks();
	std::size_t hardChunksBegin();
	extern const std::string startingChunk;
    void cleanup();
	static constexpr sf::Vector2u dinosaurFrameSize{ 279u, 200u };

};
