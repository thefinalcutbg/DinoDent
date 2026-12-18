#include "Level.h"
#include "AssetLoader.h"
#include "GameArt.h"

#include <algorithm>

Level::Level(const GameArt& art)
	: art(art),
	  leftChunk(Chunk::StartingIndex, currentChunk.left),
	  rightChunk(Chunk::StartingIndex, currentChunk.right),
	  spawnPosition{ currentChunk.width / 2.f, BottomY - 2.f * Chunk::tileSize }
{
	// Read layouts before the intro so the first jump doesn't wait for file I/O.
	AssetLoader::getChunks();

	for (auto* chunk : { &leftChunk, &currentChunk, &rightChunk })
		chunk->placeFossils(art);
}

void Level::restart()
{
	const int retryChunkIndex = currentChunk.layoutIndex;
	failedRetries = currentChunk.retry ? failedRetries + 1 : 0;
	inIntro = false;
	chunksPassed = 0;
	passedLeft.clear();
	passedRight.clear();
	currentChunk = Chunk();
	currentChunk.placeFossils(art);

	if (retryChunkIndex >= 0 && failedRetries <= 2) {
		rightChunk = Chunk(retryChunkIndex, currentChunk.right);
		rightChunk.retry = true;
		rightChunk.placeFossils(art);
	}
	else {
		if (retryChunkIndex >= 0) passedRight.insert(retryChunkIndex);
		rightChunk = generateNeighbor(false);
		failedRetries = 0;
	}

	leftChunk = generateNeighbor(true);
}

void Level::endIntro(const sf::FloatRect& view)
{
	if (!inIntro) return;
	inIntro = false;
	// Keep any opening terrain the player can already see.
	if (leftChunk.right + 4.f < view.position.x) leftChunk = generateNeighbor(true);
	if (rightChunk.left > view.position.x + view.size.x + 4.f) rightChunk = generateNeighbor(false);
}

void Level::update(float seconds)
{
	for (auto* chunk : { &leftChunk, &currentChunk, &rightChunk })
		chunk->updatePickupEffects(seconds);
}

Chunk Level::generateNeighbor(bool left)
{
	if (inIntro) {
		Chunk chunk(Chunk::StartingIndex, currentChunk.right);
		chunk.placeFossils(art);
		return chunk;
	}

	auto& passed = left ? passedLeft : passedRight;
	// The next chunk is generated one crossing before the player enters it.
	const bool allUnlocked = chunksPassed + currentChunk.wouldPass(left) >= chunksBeforeHard;
	const int count = static_cast<int>(allUnlocked ? AssetLoader::getChunks().size() : AssetLoader::hardChunksBegin());
	std::vector<int> candidates;
	for (int i = 0; i < count; ++i)
		if (i != currentChunk.layoutIndex || count == 1) candidates.push_back(i);

	const auto alreadyPassed = [&](int i) { return passed.contains(i); };
	if (std::ranges::all_of(candidates, alreadyPassed)) passed.clear();
	else std::erase_if(candidates, alreadyPassed);

	std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
	const int index = candidates[pick(randomEngine)];
	Chunk chunk(index, left ? currentChunk.left : currentChunk.right, left);
	chunk.placeFossils(art);
	return chunk;
}

std::vector<Collider> Level::getColliders() const
{
	std::vector<Collider> result;
	for (const auto* chunk : { &leftChunk, &currentChunk, &rightChunk }) {
		const auto colliders = chunk->getColliders();
		result.insert(result.end(), colliders.begin(), colliders.end());
	}
	return result;
}

std::vector<Chunk::Pickup> Level::collect(const sf::FloatRect& playerBounds)
{
	// Advance the active chunks before collecting pickups.
	const float playerX = playerBounds.getCenter().x;
	while (playerX < currentChunk.left || playerX >= currentChunk.right) {
		const bool left = playerX < currentChunk.left;
		if (currentChunk.wouldPass(left)) {
			currentChunk.passed = true;
			++chunksPassed;
			(left ? passedLeft : passedRight).insert(currentChunk.layoutIndex);
			if (currentChunk.retry) {
				passedLeft.insert(currentChunk.layoutIndex);
				currentChunk.retry = false;
			}
		}

		if (left) {
			rightChunk = currentChunk;
			currentChunk = leftChunk;
			leftChunk = generateNeighbor(true);
		}
		else {
			leftChunk = currentChunk;
			currentChunk = rightChunk;
			rightChunk = generateNeighbor(false);
		}
		if (currentChunk.layoutIndex >= 0 && !currentChunk.retry) failedRetries = 0;
	}

	std::vector<Chunk::Pickup> result;
	for (auto* chunk : { &leftChunk, &currentChunk, &rightChunk }) {
		const auto pickups = chunk->collect(playerBounds, art, randomEngine);
		result.insert(result.end(), pickups.begin(), pickups.end());
	}
	return result;
}

void Level::drawTerrain(sf::RenderTarget& target, const sf::FloatRect& view) const
{
	const float cameraLeft = view.position.x;
	const float cameraRight = cameraLeft + view.size.x;
	for (const auto* chunk : { &leftChunk, &currentChunk, &rightChunk }) {
		if (chunk->right >= cameraLeft && chunk->left <= cameraRight)
			chunk->drawTerrain(target, art);
	}

	std::vector<sf::FloatRect> groundTops;
	std::vector<sf::FloatRect> groundBottoms;
	for (const auto* chunk : { &leftChunk, &currentChunk, &rightChunk }) {
		const auto tops = chunk->getGroundTops();
		groundTops.insert(groundTops.end(), tops.begin(), tops.end());
		const auto bottoms = chunk->getGroundBottoms();
		groundBottoms.insert(groundBottoms.end(), bottoms.begin(), bottoms.end());
	}
	// Grass last: neighboring soil must not cover the decorative end overhangs.
	for (const auto* chunk : { &leftChunk, &currentChunk, &rightChunk }) {
		if (chunk->right + 4.f >= cameraLeft && chunk->left - 4.f <= cameraRight)
			chunk->drawGrass(target, art, groundTops, groundBottoms);
	}
}

void Level::drawCollectibles(sf::RenderTarget& target, const sf::FloatRect& view) const
{
	for (const auto* chunk : { &leftChunk, &currentChunk, &rightChunk })
		if (chunk->right + 44.f >= view.position.x &&
		    chunk->left - 44.f <= view.position.x + view.size.x)
			chunk->drawCollectibles(target, art);
}
