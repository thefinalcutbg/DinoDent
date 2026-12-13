#include "Chunk.h"
#include "AssetLoader.h"
#include "GameArt.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <random>
#include <string>

namespace
{
	sf::FloatRect collectibleBounds(TileType type, sf::Vector2f cellPosition, float cellSize)
	{
		const float size = type == TileType::PTERODACTYL ? 88.f : (type == TileType::TOOTH ? 24.f : 36.f);
		const float inset = (cellSize - size) / 2.f;
		return { cellPosition + sf::Vector2f(inset, inset), { size, size } };
	}

	std::vector<std::string> parseRows(const std::string& layout, bool mirrored)
	{
		std::istringstream text(layout);
		std::vector<std::string> rows;
		std::size_t columns = 0;
		std::string line;
		while (std::getline(text, line)) {
			if (line.empty()) continue;
			if (line.back() == '\r') line.pop_back();
			columns = std::max(columns, line.size());
			rows.push_back(line);
		}
		for (auto& row : rows) {
			row.resize(columns, '.');
			if (mirrored) std::reverse(row.begin(), row.end());
		}
		return rows;
	}
}

Chunk::Chunk(int index, float edgeX, bool mirrored)
	: rows(parseRows(index == StartingIndex ? AssetLoader::getStartingChunk() : AssetLoader::getChunks().at(index), mirrored)),
	  layoutIndex(index),
	  width(rows.empty() ? 0.f : rows.front().size() * tileSize),
	  height(rows.size() * tileSize),
	  left(mirrored ? edgeX - width : edgeX),
	  right(mirrored ? edgeX : edgeX + width),
	  runningLeft(mirrored)
{
}

char Chunk::tileAt(int row, int column) const
{
	if (row < 0 || column < 0 || row >= rows.size() || column >= rows[row].size()) return '.';
	return rows[row][column];
}

std::vector<Chunk::Pickup> Chunk::collect(const sf::FloatRect& playerBounds, const GameArt& art, std::mt19937& random)
{
	std::vector<Pickup> result;

	const float topY = BottomY - height;

	// Large birds extend beyond their authored cell; include neighboring cells.
	const sf::FloatRect searchBounds{ playerBounds.position - sf::Vector2f(44.f, 44.f),
	                                  playerBounds.size + sf::Vector2f(88.f, 88.f) };
	auto overlap = searchBounds.findIntersection({ { left, topY }, { width, height } });

	if (!overlap) return result;

	int rowStart = std::floor((overlap->position.y - topY) / tileSize);
	int rowEnd = std::ceil((overlap->position.y + overlap->size.y - topY) / tileSize);
	int columnStart = std::floor((overlap->position.x - left) / tileSize);
	int columnEnd = std::ceil((overlap->position.x + overlap->size.x - left) / tileSize);

	int firstRow = std::max(0, rowStart);
	int endRow = std::min(static_cast<int>(rows.size()), rowEnd);
	int firstColumn = std::max(0, columnStart);
	int endColumn = std::min(static_cast<int>(rows.front().size()), columnEnd);

	for (int row = firstRow; row < endRow; ++row)
		for (int column = firstColumn; column < endColumn; ++column) {
			TileType type;
			switch (rows[row][column]) {
			case 't': type = TileType::TOOTH; break;
			case 'r': type = TileType::REVERSE_ARROW; break;
			case 'j': type = TileType::DOUBLE_JUMP; break;
			case 'p': type = TileType::PTERODACTYL; break;
			default: continue;
			}
			const sf::Vector2f cellPosition{ left + column * tileSize, topY + row * tileSize };
			const sf::FloatRect hitbox = type == TileType::PTERODACTYL
			    ? collectibleBounds(type, cellPosition, tileSize)
			    : sf::FloatRect(cellPosition, { tileSize, tileSize });
			if (!playerBounds.findIntersection(hitbox)) continue;
			result.push_back({ type, cellPosition, left, right, runningLeft });
			if (type != TileType::PTERODACTYL) pickupEffects.emplace_back(art, type,
			    collectibleBounds(type, result.back().position, tileSize), random);
			rows[row][column] = '.';
		}
	return result;

}

// Find the end of one terrain run without building a tile collection.
int Chunk::terrainRunEnd(int row, int column) const
{
	const char type = rows[row][column];
	const bool exposed = type == '=' || tileAt(row - 1, column) != '#';
	while (column < rows[row].size() && rows[row][column] == type &&
	       (type == '=' || tileAt(row - 1, column) != '#') == exposed) ++column;
	return column;
}

sf::FloatRect Chunk::terrainBounds(int row, int first, int end) const
{
	return { { left + first * tileSize, BottomY - height + row * tileSize },
	         { (end - first) * tileSize, rows[row][first] == '#' ? tileSize : 10.f } };
}

void Chunk::updatePickupEffects(float seconds)
{
	collectibleAnimation = std::fmod(collectibleAnimation + seconds, 0.5f);
	for (auto& effect : pickupEffects) effect.update(seconds);
	std::erase_if(pickupEffects, [](const PickupEffect& effect) { return effect.finished(); });
}
void Chunk::drawCollectibles(sf::RenderTarget& target, const GameArt& art) const
{
	const float topY = BottomY - height;

	for (std::size_t row = 0; row < rows.size(); ++row)
		for (auto column = rows[row].find_first_of("trjp"); column != std::string::npos;
		     column = rows[row].find_first_of("trjp", column + 1)) {
			
			TileType type;

			switch (rows[row][column]) {
			case 't': type = TileType::TOOTH; break;
			case 'r': type = TileType::REVERSE_ARROW; break;
			case 'j': type = TileType::DOUBLE_JUMP; break;
			case 'p': type = TileType::PTERODACTYL; break;
			default: continue;
			}

			const auto bounds = collectibleBounds(type, { left + column * tileSize, topY + row * tileSize }, tileSize);
			if (type == TileType::PTERODACTYL)
				art.drawPterodactyl(target, bounds.position + bounds.size / 2.f, runningLeft, collectibleAnimation);
			else art.drawCollectible(target, type, bounds, collectibleAnimation);
		}

	for (const auto& effect : pickupEffects)
		effect.draw(target);
}

std::vector<Collider> Chunk::getColliders() const
{
	std::vector<Collider> result;
	for (int row = 0; row < rows.size(); ++row)
		for (auto column = rows[row].find_first_of("#="); column != std::string::npos;) {
			const int end = terrainRunEnd(row, static_cast<int>(column));
			const auto bounds = terrainBounds(row, static_cast<int>(column), end);
			switch (rows[row][column]) {
			case '#': result.push_back({ bounds, false }); break;
			case '=': result.push_back({ bounds, true }); break;
			}
			column = rows[row].find_first_of("#=", end);
		}
	return result;
}

std::vector<sf::FloatRect> Chunk::getGroundTops() const
{
	std::vector<sf::FloatRect> result;
	for (int row = 0; row < rows.size(); ++row)
		for (auto column = rows[row].find('#'); column != std::string::npos;) {
			const int end = terrainRunEnd(row, static_cast<int>(column));
			if (tileAt(row - 1, static_cast<int>(column)) != '#')
				result.push_back(terrainBounds(row, static_cast<int>(column), end));
			column = rows[row].find('#', end);
		}
	return result;
}

std::vector<sf::FloatRect> Chunk::getGroundBottoms() const
{
	std::vector<sf::FloatRect> result;
	const float topY = BottomY - height;
	for (int row = 0; row + 1 < rows.size(); ++row)
		for (int column = 0; column < rows[row].size();) {
			if (rows[row][column] != '#' || tileAt(row + 1, column) == '#') {
				++column;
				continue;
			}
			const int first = column;
			while (column < rows[row].size() && rows[row][column] == '#' && tileAt(row + 1, column) != '#') ++column;
			result.push_back({ { left + first * tileSize, topY + (row + 1) * tileSize },
			                   { (column - first) * tileSize, 0.f } });
		}
	return result;
}

void Chunk::drawTerrain(sf::RenderTarget& target, const GameArt& art) const
{
	for (int row = 0; row < rows.size(); ++row)
		for (auto column = rows[row].find('#'); column != std::string::npos;) {
			const int end = terrainRunEnd(row, static_cast<int>(column));
			const auto bounds = terrainBounds(row, static_cast<int>(column), end);
			if (!art.drawSoil(target, bounds)) {
				sf::RectangleShape shape(bounds.size);
				shape.setPosition(bounds.position);
				shape.setFillColor(sf::Color(90, 150, 60));
				target.draw(shape);
			}
			for (const auto& fossil : fossils)
				art.drawFossil(target, fossil.variant, fossil.center, bounds);
			column = rows[row].find('#', end);
		}
}

void Chunk::drawGrass(sf::RenderTarget& target, const GameArt& art,
                      std::span<const sf::FloatRect> groundTops, std::span<const sf::FloatRect> groundBottoms) const
{
	const auto draw = [&](const sf::FloatRect& bounds, bool platform, bool underside) {
		bool leftCap = true, rightCap = true;
		if (!platform)
			for (const auto& neighbor : underside ? groundBottoms : groundTops) {
				if (std::abs(neighbor.position.y - bounds.position.y) > 0.01f) continue;
				if (std::abs(neighbor.position.x + neighbor.size.x - bounds.position.x) < 0.01f) leftCap = false;
				if (std::abs(bounds.position.x + bounds.size.x - neighbor.position.x) < 0.01f) rightCap = false;
			}
		if (!art.drawGrass(target, bounds, leftCap, rightCap, underside) && platform) {
			sf::RectangleShape shape(bounds.size);
			shape.setPosition(bounds.position);
			shape.setFillColor(sf::Color(150, 100, 50));
			target.draw(shape);
		}
	};
	for (const auto& bounds : getGroundBottoms()) draw(bounds, false, true);
	for (int row = 0; row < rows.size(); ++row)
		for (auto column = rows[row].find_first_of("#="); column != std::string::npos;) {
			const int end = terrainRunEnd(row, static_cast<int>(column));
			const auto bounds = terrainBounds(row, static_cast<int>(column), end);
			switch (rows[row][column]) {
			case '#':
				if (tileAt(row - 1, static_cast<int>(column)) != '#') draw(bounds, false, false);
				break;
			case '=':
				draw(bounds, true, false);
				break;
			}
			column = rows[row].find_first_of("#=", end);
		}
}

void Chunk::placeFossils(const GameArt& art)
{
	const auto bottomGrass = getGroundBottoms();
	const auto terrain = getColliders();
	const auto grass = getGroundTops();
	fossils.clear();
	if (art.getFossilCount() == 0) return;
	// Choose soil regions by area, then random positions within them at any depth.
	std::vector<sf::FloatRect> soilRegions;
	std::vector<float> weights;
	float soilArea = 0.f;
	for (const auto& surface : terrain) {
		if (surface.oneWay) continue;
		const auto& bounds = surface.bounds;
		soilArea += bounds.size.x * bounds.size.y;
		soilRegions.push_back(bounds);
		weights.push_back(bounds.size.x * bounds.size.y);
	}
	if (soilRegions.empty()) return;
	std::mt19937 random{ std::random_device{}() };
	// This is an average frequency, not a quota: a chunk can have zero or several.
	const int desiredCount = std::poisson_distribution<int>(soilArea / (60.f * tileSize * tileSize))(random);
	std::discrete_distribution<std::size_t> chooseRegion(weights.begin(), weights.end());
	std::uniform_real_distribution<float> fraction(0.f, 1.f);
	for (int attempt = 0; attempt < desiredCount * 100; ++attempt) {
		if (fossils.size() >= static_cast<std::size_t>(desiredCount)) break;
		const auto& region = soilRegions[chooseRegion(random)];
		const sf::Vector2f center =
		    region.position + sf::Vector2f(fraction(random) * region.size.x, fraction(random) * region.size.y);
		const auto firstVariant = static_cast<unsigned int>(random());
		for (std::size_t i = 0; i < art.getFossilCount(); ++i) {
			const auto variant =
			    static_cast<unsigned int>((firstVariant % art.getFossilCount() + i) % art.getFossilCount());
			const auto size = art.getFossilSize(variant);
			const sf::FloatRect bounds{ center - size / 2.f, size };
			const bool overlapsFossil = std::any_of(fossils.begin(), fossils.end(), [&](const Fossil& fossil) {
				const auto otherSize = art.getFossilSize(fossil.variant);
				return bounds.findIntersection(sf::FloatRect(fossil.center - otherSize / 2.f, otherSize)).has_value();
			});
			if (overlapsFossil) continue;
			// Eight units of soil around the entire fossil, including pit edges.
			const sf::FloatRect padded{ bounds.position - sf::Vector2f(8.f, 8.f), size + sf::Vector2f(16.f, 16.f) };
			float coveredArea = 0.f;
			bool touchesGrass = false;
			for (const auto& surface : terrain) {
				if (!surface.oneWay)
					if (const auto overlap = padded.findIntersection(surface.bounds))
						coveredArea += overlap->size.x * overlap->size.y;
				if (surface.oneWay && bounds.findIntersection(sf::FloatRect(
				        surface.bounds.position - sf::Vector2f(14.f, 23.f),
				        { surface.bounds.size.x + 28.f, 51.f }))) touchesGrass = true;
			}
			for (const auto& top : grass)
				if (bounds.findIntersection(sf::FloatRect(top.position - sf::Vector2f(14.f, 23.f),
				                                          { top.size.x + 28.f, 51.f }))) touchesGrass = true;
			for (const auto& underside : bottomGrass)
				if (bounds.findIntersection(sf::FloatRect(underside.position - sf::Vector2f(14.f, 28.f),
				                                          { underside.size.x + 28.f, 51.f })))
					touchesGrass = true;
			if (!touchesGrass && coveredArea >= padded.size.x * padded.size.y - 0.1f) {
				fossils.push_back({ center, variant });
				break;
			}
		}
	}
}

