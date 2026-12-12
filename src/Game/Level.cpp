#include "Level.h"
#include "AssetLoader.h"
#include "GameArt.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
	constexpr char startingChunk[] = "................................................\n"
	                                 "................................................\n"
	                                 "................................................\n"
	                                 "................................................\n"
	                                 "################################################\n"
	                                 "################################################\n";
}

Level::Level(const GameArt& art) : art(art), chunkLayouts(AssetLoader::getChunks()) {}

std::optional<sf::Vector2f> Level::restart(sf::Vector2f playerSize, std::optional<float> deathX)
{
	const float playerWidth = playerSize.x;
	std::optional<std::string> restartLayout;
	if (deathX && !chunks.empty()) {
		// Use horizontal position even when the player has fallen below the chunk.
		const Chunk* deathChunk = nullptr;
		float nearest = std::numeric_limits<float>::max();
		for (const auto& chunk : chunks) {
			const float left = chunk.getRight() - chunk.getWidth();
			const float distance = std::abs(*deathX - std::clamp(*deathX, left, chunk.getRight()));
			if (!deathChunk || distance < nearest) {
				deathChunk = &chunk;
				nearest = distance;
			}
			if (*deathX >= left && *deathX < chunk.getRight()) {
				deathChunk = &chunk;
				break;
			}
		}
		restartLayout = deathChunk->getOriginalLayout();

        const float chunkLeft =
            deathChunk->getRight() - deathChunk->getWidth();

        if (*restartLayout == startingChunk)
            retryChunkCount = 0;
        else if (chunkLeft == 48 * Chunk::tileSize)
            ++retryChunkCount;
        else
            retryChunkCount = 1;

        if (retryChunkCount >= 3) {

            auto candidates = chunkLayouts;

            std::erase(candidates, *restartLayout);

            if (!candidates.empty()) {
                restartLayout = candidates[
                    std::uniform_int_distribution<std::size_t>(
                        0, candidates.size() - 1
                        )(randomEngine)
                ];
            }

            retryChunkCount = 0;
        }
	}
	chunks.clear();
	repeatStartingChunk = !restartLayout;
	rightRotation = { std::vector<std::size_t>(chunkLayouts.size()), 0 };
	leftRotation = { std::vector<std::size_t>(chunkLayouts.size()), 0 };
	if (restartLayout) {
		const auto layout = std::find(chunkLayouts.begin(), chunkLayouts.end(), *restartLayout);
		if (layout != chunkLayouts.end()) {
			const auto index = static_cast<std::size_t>(layout - chunkLayouts.begin());
			// The restart already plays this layout, even if the player reverses later.
			for (auto* rotation : { &rightRotation, &leftRotation }) {
				rotation->firstInCycle = index;
				rotation->lastUsed[index] = ++rotation->generatedCount;
			}
		}
	}
	previousChunkX = 0.f;
	chunks.emplace_back(startingChunk);
	chunks.back().placeFossils(art);
	nextChunkX = chunks.back().getRight();

	const auto tops = chunks.front().getGroundTops();
	const float halfWidth = playerWidth / 2.f;
	const sf::FloatRect* spawnGround = nullptr;
	float spawnX = chunks.front().getRight() - chunks.front().getWidth() / 2.f;
	for (const auto& top : tops) {
		if (top.position.x <= spawnX - halfWidth && top.position.x + top.size.x >= spawnX + halfWidth &&
		    (!spawnGround || top.position.y < spawnGround->position.y))
			spawnGround = &top;
	}
	// If the middle has a hole, find another full-width foothold.
	if (!spawnGround)
		for (const auto& top : tops)
			if (top.size.x >= halfWidth * 2.f) {
				spawnGround = &top;
				spawnX = top.position.x + top.size.x / 2.f;
				break;
			}
	if (spawnGround) {
		const sf::Vector2f spawn(spawnX, spawnGround->position.y);
		// Replay the authored layout to the right, even after a mirrored run.
		if (restartLayout) {
			chunks.emplace_back(*restartLayout, nextChunkX);
			chunks.back().placeFossils(art);
			nextChunkX = chunks.back().getRight();
		}
		return spawn;
	}
	return std::nullopt;
}

void Level::startRun(const sf::FloatRect& view)
{
	const bool hadPreviewChunks = repeatStartingChunk;
	repeatStartingChunk = false;
	// Replace only unseen preview terrain; keep the visible ground continuous.
	while (hadPreviewChunks && chunks.size() > 1 &&
	       chunks.back().getRight() - chunks.back().getWidth() > view.position.x + view.size.x + 4.f) {
		nextChunkX = chunks.back().getRight() - chunks.back().getWidth();
		chunks.pop_back();
	}
	ensureView(view, false);
}

void Level::update(float seconds)
{
	for (auto& chunk : chunks) chunk.updatePickupEffects(seconds);
}

void Level::updateView(const sf::FloatRect& view, bool runningLeft, bool cameraMovingLeft)
{
	const float cameraLeft = view.position.x;
	const float viewWidth = view.size.x;
	// Remove terrain as soon as it leaves the trailing screen edge, including
	// the grass overhang. During a turn, wait for the camera to match the new
	// running direction so cleanup cannot remove terrain we are turning toward.
	while (!runningLeft && !cameraMovingLeft && !chunks.empty() && chunks.front().getRight() + 4.f < cameraLeft) {
		previousChunkX = chunks.front().getRight();
		chunks.pop_front();
	}
	while (runningLeft && cameraMovingLeft && !chunks.empty() &&
	       chunks.back().getRight() - chunks.back().getWidth() - 4.f > cameraLeft + viewWidth) {
		// Resume forward generation at the newly exposed boundary on the next turn.
		nextChunkX = chunks.back().getRight() - chunks.back().getWidth();
		chunks.pop_back();
	}
	ensureView(view, runningLeft);
}

void Level::ensureView(const sf::FloatRect& view, bool runningLeft)
{
	auto& rotation = runningLeft ? leftRotation : rightRotation;
	const float cameraLeft = view.position.x;
	const float viewWidth = view.size.x;
	// Prepare terrain beyond the leading screen edge in either direction.
	while (runningLeft ? previousChunkX > cameraLeft - 800.f
	                                        : nextChunkX < cameraLeft + viewWidth + 800.f) {
		const bool fallback = repeatStartingChunk || chunkLayouts.empty();
		std::size_t index = 0;
		if (!fallback) {
			// Start a fresh random cycle once every layout has been used.
			if (std::all_of(rotation.lastUsed.begin(), rotation.lastUsed.end(),
			                [&](std::size_t used) { return used > rotation.cycleStart; }))
				rotation.cycleStart = rotation.generatedCount;
			std::vector<std::size_t> candidates;
			for (std::size_t i = 0; i < rotation.lastUsed.size(); ++i)
				if (rotation.lastUsed[i] <= rotation.cycleStart &&
				    // A different first layout guarantees a different cycle order.
				    !(rotation.generatedCount == rotation.cycleStart && rotation.lastUsed.size() > 1 &&
				      rotation.firstInCycle == i))
					candidates.push_back(i);
			index = candidates[std::uniform_int_distribution<std::size_t>(0, candidates.size() - 1)(randomEngine)];
		}
		const std::string& layout = fallback ? startingChunk : chunkLayouts[index];
		
		if (runningLeft) chunks.emplace_front(layout, previousChunkX, true);
		else chunks.emplace_back(layout, nextChunkX);

		auto& chunk = runningLeft ? chunks.front() : chunks.back();
		if (chunk.getWidth() <= 0.f) {
			if (runningLeft) chunks.pop_front();
			else chunks.pop_back();
			if (!fallback) {
				chunkLayouts.erase(chunkLayouts.begin() + index);
				rightRotation.lastUsed.erase(rightRotation.lastUsed.begin() + index);
				leftRotation.lastUsed.erase(leftRotation.lastUsed.begin() + index);
				for (auto* state : { &rightRotation, &leftRotation }) {
					if (state->firstInCycle == index) state->firstInCycle.reset();
					else if (state->firstInCycle && *state->firstInCycle > index) --*state->firstInCycle;
				}
			}
			continue;
		}
		chunk.placeFossils(art);
		if (!fallback) {
			if (rotation.generatedCount == rotation.cycleStart) rotation.firstInCycle = index;
			rotation.lastUsed[index] = ++rotation.generatedCount;
		}
		if (runningLeft) previousChunkX = chunk.getRight() - chunk.getWidth();
		else nextChunkX = chunk.getRight();
	}
}

std::vector<Collider> Level::getColliders() const
{
	std::vector<Collider> result;
	for (const auto& chunk : chunks) {
		const auto colliders = chunk.getColliders();
		result.insert(result.end(), colliders.begin(), colliders.end());
	}
	return result;
}

std::vector<Chunk::Pickup> Level::collect(const sf::FloatRect& playerBounds)
{
	std::vector<Chunk::Pickup> result;
	for (auto& chunk : chunks) {
		const auto pickups = chunk.collect(playerBounds, art, randomEngine);
		result.insert(result.end(), pickups.begin(), pickups.end());
	}
	return result;
}

void Level::drawTerrain(sf::RenderTarget& target, const sf::FloatRect& view) const
{
	const float cameraLeft = view.position.x;
	const float viewWidth = view.size.x;
	for (const auto& chunk : chunks) {
		if (chunk.getRight() >= cameraLeft && chunk.getRight() - chunk.getWidth() <= cameraLeft + viewWidth)
			chunk.drawTerrain(target, art);
	}

	std::vector<sf::FloatRect> groundTops;
	std::vector<sf::FloatRect> groundBottoms;
	for (const auto& chunk : chunks) {
		const auto tops = chunk.getGroundTops();
		groundTops.insert(groundTops.end(), tops.begin(), tops.end());
		const auto bottoms = chunk.getGroundBottoms();
		groundBottoms.insert(groundBottoms.end(), bottoms.begin(), bottoms.end());
	}
	// Grass last: neighboring soil must not cover the decorative end overhangs.
	for (const auto& chunk : chunks) {
		if (chunk.getRight() + 4.f >= cameraLeft && chunk.getRight() - chunk.getWidth() - 4.f <= cameraLeft + viewWidth)
			chunk.drawGrass(target, art, groundTops, groundBottoms);
	}
}

void Level::drawCollectibles(sf::RenderTarget& target, const sf::FloatRect& view) const
{
	for (const auto& chunk : chunks)
		if (chunk.getRight() + 44.f >= view.position.x &&
		    chunk.getRight() - chunk.getWidth() - 44.f <= view.position.x + view.size.x)
			chunk.drawCollectibles(target, art);
}
