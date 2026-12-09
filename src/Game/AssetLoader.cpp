#include "AssetLoader.h"

#include <QDir>
#include <QFile>
#include <array>

static constexpr bool useQrcAssets = true;

AssetLoader::AssetLoader() : images(IMAGE_COUNT)
{
	const QDir root(useQrcAssets ? QStringLiteral(":/assets") : QStringLiteral("assets"));

	const QDir textures(root.filePath("textures"));

	const auto loadFromFile = [&](const QString& name) -> sf::Image
	{
		QFile file(textures.filePath(name));

		file.open(QIODevice::ReadOnly);

		const auto bytes = file.readAll();

		sf::Image image;

		(void)image.loadFromMemory(bytes.constData(), bytes.size());

		return image;
	};

	images[BACKGROUND] = loadFromFile("background.png");
	images[INTRO_KEYBOARD] = loadFromFile("intro-keyboard.png");
	images[COLLECTED_TEETH] = loadFromFile("collected-teeth.png");
	images[SOIL] = loadFromFile("soil.png");
	images[TOOTH] = loadFromFile("tooth.png");
	images[REVERSE] = loadFromFile("reverse.png");
	images[DOUBLE_JUMP] = loadFromFile("double-jump.png");
	const auto birdSheet = loadFromFile("pterodactyl.png");

	const sf::Vector2u birdCell{ birdSheet.getSize().x / 3, birdSheet.getSize().y / 2 };
	if (birdCell.x && birdCell.y)
		for (int i = 0; i < 6; ++i) {
			images[PTERODACTYL_BEGIN + i] = sf::Image(birdCell, sf::Color::Transparent);
			(void)images[PTERODACTYL_BEGIN + i].copy(birdSheet, {},
			    { { (i % 3) * static_cast<int>(birdCell.x), (i / 3) * static_cast<int>(birdCell.y) },
			      sf::Vector2i(birdCell) });
		}
	images[GRASS_LEFT] = loadFromFile("grass-left.png");
	images[GRASS_MIDDLE] = loadFromFile("grass-middle.png");
	images[GRASS_RIGHT] = loadFromFile("grass-right.png");

	for (int i = FOSSIL_BEGIN; i <= FOSSIL_FINAL; ++i)
		images[i] = loadFromFile("fossil_" + QString::number(i - FOSSIL_BEGIN) + ".png");


	const auto sheet = loadFromFile("dinosaur.png");

	constexpr std::array<sf::IntRect, 19> frames{{
		{ { 17, 61 }, { 277, 185 } },
		{ { 313, 63 }, { 278, 182 } },
		{ { 609, 61 }, { 276, 183 } },
		{ { 903, 61 }, { 276, 184 } },
		{ { 1200, 70 }, { 278, 180 } },
		{ { 1497, 61 }, { 277, 188 } },
		{ { 17, 357 }, { 277, 186 } },
		{ { 336, 355 }, { 245, 190 } },
		{ { 639, 353 }, { 210, 197 } },
		{ { 937, 350 }, { 170, 200 } },
		{ { 1213, 355 }, { 207, 195 } },
		{ { 1478, 359 }, { 279, 184 } },
		{ { 17, 693 }, { 277, 168 } },
		{ { 320, 656 }, { 263, 196 } },
		{ { 609, 631 }, { 265, 183 } },
		{ { 903, 616 }, { 261, 176 } },
		{ { 1200, 643 }, { 261, 184 } },
		{ { 1496, 688 }, { 267, 173 } },
		{ { 17, 912 }, { 277, 186 } }
	}};

	for (std::size_t i = 0; i < frames.size(); ++i) {

		images[DINOSAUR_RUN_BEGIN + i] = sf::Image(sf::Vector2u(frames[i].size), sf::Color::Transparent);

		(void)images[DINOSAUR_RUN_BEGIN + i].copy(sheet, {}, frames[i]);
	}

	for (int i = 0; i < 4; ++i) {
		images[DINOSAUR_WING_BEGIN + i] = sf::Image({ 272u, 362u }, sf::Color::Transparent);
		(void)images[DINOSAUR_WING_BEGIN + i].copy(sheet, {}, { { i * 272, 1183 }, { 272, 362 } });
	}

	const QDir directory(root.filePath("chunks"));

	const auto names = directory.entryList({ "*.txt" }, QDir::Files, QDir::Name);

	for (const auto& name : names) {

		QFile file(directory.filePath(name));

		file.open(QIODevice::ReadOnly);

		chunks.push_back(file.readAll().toStdString());
	}
}
