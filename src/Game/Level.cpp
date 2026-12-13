#include "Level.h"
#include "AssetLoader.h"
#include "GameArt.h"

Level::Level(const GameArt& art)
	: art(art),
	  leftChunk(Chunk::StartingIndex, currentChunk.left),
	  rightChunk(Chunk::StartingIndex, currentChunk.right),
	  spawnPosition{ currentChunk.width / 2.f, BottomY - 2.f * Chunk::tileSize }
{
	for (auto* chunk : { &leftChunk, &currentChunk, &rightChunk })
		chunk->placeFossils(art);
}

void Level::markAsPassed(int index, bool left)
{
	auto& passed = left ? passedLeft : passedRight;
	passed.insert(index);
	if (passed.size() == AssetLoader::getChunks().size()) passed.clear();
}

void Level::restart()
{
	const int retryChunkIndex = currentChunk.layoutIndex;
	failedRetries = currentChunk.retry ? failedRetries + 1 : 0;
	inIntro = false;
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
		if (retryChunkIndex >= 0) markAsPassed(retryChunkIndex, false);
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

void Level::trackPlayer(float playerX)
{
	while (playerX < currentChunk.left || playerX >= currentChunk.right) {
		const bool left = playerX < currentChunk.left;
		if (currentChunk.layoutIndex >= 0 && !currentChunk.passed && currentChunk.isRunningLeft() == left) {
			currentChunk.passed = true;
			markAsPassed(currentChunk.layoutIndex, left);
			if (currentChunk.retry) {
				markAsPassed(currentChunk.layoutIndex, true);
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
}

Chunk Level::generateNeighbor(bool left)
{
	int index = Chunk::StartingIndex;

	if (inIntro) {
		Chunk chunk(index, currentChunk.right, false);
		chunk.placeFossils(art);
		return chunk;
	}

	// Reserve the current layout without recording a pass.
	const auto& passed = left ? passedLeft : passedRight;
	const bool reserveCurrent = !currentChunk.passed && (currentChunk.isRunningLeft() == left || currentChunk.retry);

	const int count = static_cast<int>(AssetLoader::getChunks().size());
	std::vector<int> candidates;
	for (int i = 0; i < count; ++i) {
		if (passed.contains(i) || (reserveCurrent && i == currentChunk.layoutIndex)) continue;
		candidates.push_back(i);
	}
	if (!candidates.empty()) {
		std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
		index = candidates[pick(randomEngine)];
	}
	else if (count > 0) {
		// The current chunk finishes this cycle, so preview the next one.
		index = std::uniform_int_distribution<int>(0, count - 1)(randomEngine);
	}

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
	trackPlayer(playerBounds.position.x + playerBounds.size.x / 2.f);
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
	const float viewWidth = view.size.x;
	for (const auto* chunk : { &leftChunk, &currentChunk, &rightChunk }) {
		if (chunk->right >= cameraLeft && chunk->left <= cameraLeft + viewWidth)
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
		if (chunk->right + 4.f >= cameraLeft && chunk->left - 4.f <= cameraLeft + viewWidth)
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
