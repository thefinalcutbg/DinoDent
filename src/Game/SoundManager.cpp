#include "SoundManager.h"

#include <QFile>
#include <QDebug>
#include <utility>

SoundManager::SoundManager()
{
	const std::pair<Effect, QString> sounds[] = {
		{ Jump, QStringLiteral(":/assets/sounds/jump.mp3") },
		{ Flap, QStringLiteral(":/assets/sounds/flap.mp3") },
		{ Tooth, QStringLiteral(":/assets/sounds/tooth.mp3") },
		{ PowerUp, QStringLiteral(":/assets/sounds/powerup.mp3") },
	};

	for (const auto& [effect, path] : sounds) {

		QFile file(path);

		if (file.open(QIODevice::ReadOnly)) {

			const auto bytes = file.readAll();

			auto& buffer = buffers[effect];

			if (buffer.loadFromMemory(bytes.constData(), bytes.size())) {
				// Keep SFML's audio device alive between effects, even while muted.
				auto& pool = voices[effect];
				for (int i = 0; i < 4; ++i) pool.emplace_back(buffer);
				continue;
			}
			buffers.erase(effect);
		}
	}
}

void SoundManager::toggle()
{
	enabled = !enabled;

	if (enabled) return;

	for (auto& [effect, pool] : voices)
		for (auto& voice : pool) voice.stop();
}

void SoundManager::play(Effect effect)
{
	if (!enabled) return;
	auto it = voices.find(effect);
	if (it == voices.end()) return;

	auto& pool = it->second;
	auto* oldest = &pool.front();
	for (auto& voice : pool) {
		if (voice.getStatus() == sf::Sound::Status::Stopped) {
			voice.play();
			return;
		}
		if (voice.getPlayingOffset() > oldest->getPlayingOffset()) oldest = &voice;
	}
	oldest->play();
}
