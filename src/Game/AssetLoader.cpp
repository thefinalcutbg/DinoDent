#include "AssetLoader.h"

#include <SFML/Graphics/Image.hpp>
#include <QDir>
#include <QFile>

using namespace AssetLoader;

static std::vector<sf::Texture> loadTextures()
{
	const QDir textures(QStringLiteral(":/assets/textures"));

	const auto readTexture = [&](const QString& name) {
		QFile file(textures.filePath(name));
		file.open(QIODevice::ReadOnly);
		return file.readAll();
	};

	const auto loadFromFile = [&](const QString& name) {
		const auto bytes = readTexture(name);
		return sf::Texture(bytes.constData(), bytes.size());
	};

	const auto loadImageFromFile = [&](const QString& name) {
		const auto bytes = readTexture(name);
		return sf::Image(bytes.constData(), bytes.size());
	};

	std::vector<sf::Texture> images(IMAGE_COUNT);

	images[BACKGROUND] = loadFromFile("background.png");
	images[INTRO_KEYBOARD] = loadFromFile("intro-keyboard.png");
	images[COLLECTED_TEETH] = loadFromFile("collected-teeth.png");
	images[SOIL] = loadFromFile("soil.png");
	images[TOOTH] = loadFromFile("tooth.png");
	images[REVERSE] = loadFromFile("reverse.png");
	images[DOUBLE_JUMP] = loadFromFile("double-jump.png");
	images[GRASS_LEFT] = loadFromFile("grass-left.png");
	images[GRASS_MIDDLE] = loadFromFile("grass-middle.png");
	images[GRASS_RIGHT] = loadFromFile("grass-right.png");

	images[SOIL].setRepeated(true);
	images[GRASS_MIDDLE].setRepeated(true);

	// Fossils

	for (int i = FOSSIL_BEGIN; i <= FOSSIL_FINAL; i++)
		images[i] = loadFromFile("fossil_" + QString::number(i - FOSSIL_BEGIN) + ".png");

	// Dinosaur

	const auto sheet = loadImageFromFile("dinosaur.png");

	for (int i = 0; i <= DINOSAUR_IDLE_CLOSED - DINOSAUR_RUN_BEGIN; i++) {
		images[DINOSAUR_RUN_BEGIN + i] = sf::Texture(sheet, false,
			{{(i % 6) * static_cast<int>(dinosaurFrameSize.x),
			  (i / 6) * static_cast<int>(dinosaurFrameSize.y)},
			 sf::Vector2i(dinosaurFrameSize)});
	}

	// Wings

	constexpr sf::Vector2u wingFrameSize{272u, 362u};

	for (int i = 0; i < 4; i++) {
		images[DINOSAUR_WING_BEGIN + i] = sf::Texture(sheet, false,
			{{i * static_cast<int>(wingFrameSize.x), 800},
			 sf::Vector2i(wingFrameSize)});
	}

	// Pterodactyl

	const auto birdSheet = loadImageFromFile("pterodactyl.png");

	constexpr sf::Vector2u birdCell{512u, 512u};

	for (int i = 0; i < 6; i++) {
		images[PTERODACTYL_BEGIN + i] = sf::Texture(birdSheet, false,
			{{(i % 3) * static_cast<int>(birdCell.x),
			  (i / 3) * static_cast<int>(birdCell.y)},
			 sf::Vector2i(birdCell)});
	}
	return images;
}

static std::vector<sf::Texture> images;

const sf::Texture& AssetLoader::image(IMAGE_ID id)
{
    if (images.empty())
        images = loadTextures();

    return images[id];
}

static std::size_t firstHard;

static std::vector<std::string> loadChunks()
{
	std::vector<std::string> chunks;
	std::vector<std::string> hardChunks;

	const QDir directory(QStringLiteral(":/assets/chunks"));

	auto names = directory.entryList({ "*.txt" }, QDir::Files, QDir::Name);

	for (const auto& name : names) {
		QFile file(directory.filePath(name));
		file.open(QIODevice::ReadOnly);
		auto& destination = name.startsWith('h') ? hardChunks : chunks;
		destination.push_back(file.readAll().toStdString());
	}

	firstHard = chunks.size();
	chunks.insert(chunks.end(), hardChunks.begin(), hardChunks.end());
	return chunks;
}

const std::vector<std::string>& AssetLoader::getChunks()
{
	static const auto chunks = loadChunks();
	return chunks;
}

std::size_t AssetLoader::hardChunksBegin()
{
	getChunks();
	return firstHard;
}

void AssetLoader::cleanup()
{
    images.clear();
}

const std::string AssetLoader::startingChunk =
	".............................\n"
	".............................\n"
	".............................\n"
	".............................\n"
	"#############################\n"
	"#############################\n";
