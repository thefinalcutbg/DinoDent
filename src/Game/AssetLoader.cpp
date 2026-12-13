#include "AssetLoader.h"

#include <SFML/Graphics/Image.hpp>
#include <QDir>
#include <QFile>

bool useQrcAssets = true;	

std::vector<sf::Texture> images;
static std::vector<std::string> chunks;

using namespace AssetLoader;

void initialize()
{
	const QDir root(useQrcAssets ? QStringLiteral(":/assets") : QStringLiteral("assets"));

	const QDir textures(root.filePath("textures"));

	const auto loadFromFile = [&](const QString& name) -> sf::Texture
	{
		QFile file(textures.filePath(name));

		file.open(QIODevice::ReadOnly);

		const auto bytes = file.readAll();

		sf::Texture texture;

		(void)texture.loadFromMemory(bytes.constData(), bytes.size());
		
		return texture;
	};

	const auto loadImageFromFile = [&](const QString& name) -> sf::Image
	{
		QFile file(textures.filePath(name));

		file.open(QIODevice::ReadOnly);

		const auto bytes = file.readAll();

		sf::Image image;

		(void)image.loadFromMemory(bytes.constData(), bytes.size());
		
		return image;
	};

	images = std::vector<sf::Texture>(AssetLoader::IMAGE_COUNT);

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

	//fossils

	for (int i = FOSSIL_BEGIN; i <= FOSSIL_FINAL; i++)
		images[i] = loadFromFile("fossil_" + QString::number(i - FOSSIL_BEGIN) + ".png");

	//dino

	const auto sheet = loadImageFromFile("dinosaur.png");

	for (int i = 0; i <= DINOSAUR_IDLE_CLOSED - DINOSAUR_RUN_BEGIN; i++) {
		(void)images[DINOSAUR_RUN_BEGIN + i].loadFromImage(sheet, false,
			{{(i % 6) * static_cast<int>(dinosaurFrameSize.x),
			  (i / 6) * static_cast<int>(dinosaurFrameSize.y)},
			 sf::Vector2i(dinosaurFrameSize)});
	}

	// Wings

	constexpr sf::Vector2u wingFrameSize{272u, 362u};

	for (int i = 0; i < 4; i++) {
		(void)images[DINOSAUR_WING_BEGIN + i].loadFromImage(sheet, false,
			{{i * static_cast<int>(wingFrameSize.x), 800},
			 sf::Vector2i(wingFrameSize)});
	}

	// Pterodactyl

	const auto birdSheet = loadImageFromFile("pterodactyl.png");

	constexpr sf::Vector2u birdCell{512u, 512u};

	if (birdSheet.getSize().x >= birdCell.x * 3 && 
		birdSheet.getSize().y >= birdCell.y * 2)
	{
		for (int i = 0; i < 6; i++) {
			(void)images[PTERODACTYL_BEGIN + i].loadFromImage(birdSheet, false,
				{{(i % 3) * static_cast<int>(birdCell.x),
				  (i / 3) * static_cast<int>(birdCell.y)},
				 sf::Vector2i(birdCell)});
		}
	}

	//chunks

	const QDir directory(root.filePath("chunks"));

	const auto names = directory.entryList({ "*.txt" }, QDir::Files, QDir::Name);

	for (const auto& name : names) {

		QFile file(directory.filePath(name));

		file.open(QIODevice::ReadOnly);

		chunks.push_back(file.readAll().toStdString());
	}
}

const sf::Texture& AssetLoader::image(IMAGE_ID id)
{
	if (images.empty()) {
		initialize();
	}
	return images[id];
}

const std::vector<std::string>& AssetLoader::getChunks()
{
	if (chunks.empty()) initialize();
	return chunks;
}

const std::string& AssetLoader::getStartingChunk()
{
	static const std::string opening =
		".............................\n"
		".............................\n"
		".............................\n"
		".............................\n"
		"#############################\n"
		"#############################\n";

	return opening;
}

void AssetLoader::cleanup()
{
    images.clear();
    chunks.clear();
}
