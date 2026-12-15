#include "Chunk.h"
#include "AssetLoader.h"
#include "GameArt.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <sstream>
#include <random>
#include <string>

namespace
{
	sf::FloatRect grassClearance(const sf::FloatRect& edge, bool underside = false)
	{
		const float above = underside ? 28.f : 23.f;
		return { edge.position - sf::Vector2f(14.f, above), { edge.size.x + 28.f, 51.f } };
	}

	std::optional<TileType> pickupType(char tile)
	{
		switch (tile) {
		case 't': return TileType::TOOTH;
		case 'r': return TileType::REVERSE_ARROW;
		case 'j': return TileType::DOUBLE_JUMP;
		case 'p': return TileType::PTERODACTYL;
		default: return std::nullopt;
		}
	}

	sf::FloatRect collectibleBounds(TileType type, sf::Vector2f cellPosition)
	{
		const float size = type == TileType::PTERODACTYL ? 88.f : (type == TileType::TOOTH ? 24.f : 36.f);
		const float inset = (Chunk::tileSize - size) / 2.f;
		return { cellPosition + sf::Vector2f(inset, inset), { size, size } };
	}
}

Chunk::Chunk(int index, float edgeX, bool mirrored)
	: layoutIndex(index), runningLeft(mirrored)
{
	std::istringstream text(index == StartingIndex ? AssetLoader::startingChunk : AssetLoader::getChunks().at(index));
	std::size_t columns = 0;

	for (std::string line; std::getline(text, line);) {
		if (line.empty()) continue;
		if (line.back() == '\r') line.pop_back();
		columns = std::max(columns, line.size());
		rows.push_back(line);
	}

	for (auto& row : rows) {
		row.resize(columns, '.');
		if (mirrored) std::reverse(row.begin(), row.end());
	}

	width = columns * tileSize;
	height = rows.size() * tileSize;
	left = mirrored ? edgeX - width : edgeX;
	right = mirrored ? edgeX : edgeX + width;
}

Chunk::TileRange Chunk::tilesIn(const sf::FloatRect& bounds) const
{
	const auto start = bounds.position - sf::Vector2f(left, BottomY - height);
	const auto end = start + bounds.size;
	return { static_cast<int>(std::floor(start.y / tileSize)), static_cast<int>(std::ceil(end.y / tileSize)),
	         static_cast<int>(std::floor(start.x / tileSize)), static_cast<int>(std::ceil(end.x / tileSize)) };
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
	const auto tiles = tilesIn(searchBounds);
	for (int row = std::max(0, tiles.firstRow); row < tiles.endRow && row < rows.size(); ++row)
		for (int column = std::max(0, tiles.firstColumn); column < tiles.endColumn && column < rows[row].size(); ++column) {
			const auto type = pickupType(rows[row][column]);
			if (!type) continue;
			const sf::Vector2f cellPosition{ left + column * tileSize, topY + row * tileSize };
			const sf::FloatRect hitbox = type == TileType::PTERODACTYL
			    ? collectibleBounds(*type, cellPosition)
			    : sf::FloatRect(cellPosition, { tileSize, tileSize });
			if (!playerBounds.findIntersection(hitbox)) continue;
			result.push_back({ *type, left, right, runningLeft });
			if (type != TileType::PTERODACTYL) pickupEffects.emplace_back(art, *type,
			    collectibleBounds(*type, cellPosition), random);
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
		for (std::size_t column = 0; column < rows[row].size(); ++column) {
			const auto type = pickupType(rows[row][column]);
			if (!type) continue;

			const auto bounds = collectibleBounds(*type, { left + column * tileSize, topY + row * tileSize });
			if (type == TileType::PTERODACTYL)
				art.drawPterodactyl(target, bounds.getCenter(), runningLeft, collectibleAnimation);
			else art.drawCollectible(target, *type, bounds);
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
			art.drawSoil(target, bounds);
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
		art.drawGrass(target, bounds, leftCap, rightCap, underside);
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
	fossils.clear();
	const auto variantCount = art.getFossilCount();
	if (variantCount == 0) return;

	std::vector<sf::Vector2f> soil;
	std::vector<sf::FloatRect> obstacles;
	for (const auto& surface : getColliders()) {
		if (surface.oneWay) {
			obstacles.push_back(grassClearance(surface.bounds));
			continue;
		}
		for (int i = 0; i < surface.bounds.size.x / tileSize; ++i)
			soil.push_back(surface.bounds.position + sf::Vector2f(i * tileSize, 0.f));
	}
	if (soil.empty()) return;
	for (const auto& top : getGroundTops()) obstacles.push_back(grassClearance(top));
	for (const auto& bottom : getGroundBottoms()) obstacles.push_back(grassClearance(bottom, true));

	std::mt19937 random{ std::random_device{}() };
	std::uniform_int_distribution<std::size_t> chooseTile(0, soil.size() - 1);
	std::uniform_real_distribution<float> offset(0.f, tileSize);

	// Average one fossil per 60 soil tiles, with up to 100 attempts per requested fossil.
	const auto desiredCount = std::poisson_distribution<std::size_t>(soil.size() / 60.0)(random);
	for (std::size_t attempt = 0; attempt < desiredCount * 100 && fossils.size() < desiredCount; ++attempt) {
		const auto& tile = soil[chooseTile(random)];
		const auto center = tile + sf::Vector2f(offset(random), offset(random));

		// Try every shape at this point, starting with a random one.
		const auto first = random() % variantCount;
		for (std::size_t i = 0; i < variantCount; ++i) {
			const auto variant = static_cast<unsigned int>((first + i) % variantCount);
			const auto size = art.getFossilSize(variant);
			const sf::FloatRect bounds{ center - size / 2.f, size };
			if (std::ranges::any_of(obstacles, [&](const auto& obstacle) {
				return bounds.findIntersection(obstacle).has_value();
			})) continue;

			// Require eight pixels of soil on every side, including pit edges.
			const auto tiles = tilesIn({ bounds.position - sf::Vector2f(8.f, 8.f), size + sf::Vector2f(16.f, 16.f) });
			bool buried = true;
			for (int row = tiles.firstRow; buried && row < tiles.endRow; ++row)
				for (int col = tiles.firstColumn; buried && col < tiles.endColumn; ++col)
					buried = tileAt(row, col) == '#';
			if (!buried) continue;

			fossils.push_back({ center, variant });
			obstacles.push_back(bounds);
			break;
		}
	}
}
