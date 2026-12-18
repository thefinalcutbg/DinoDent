#pragma once

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <deque>
#include <map>

class SoundManager
{
public:
	enum Effect { Jump, Flap, Tooth, PowerUp };
	SoundManager();

private:
	// Buffers must outlive every playing sound.
	std::map<Effect, sf::SoundBuffer> buffers;
	std::map<Effect, std::deque<sf::Sound>> voices;
	bool enabled = false;

public:
	bool isEnabled() const { return enabled; }

	void toggle();
	void play(Effect effect);
};
