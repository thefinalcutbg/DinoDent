#include "Collision.h"

#include <algorithm>

Collision::Result Collision::move(sf::FloatRect previous, sf::Vector2f movement, std::span<const Collider> terrain,
                                  bool atJumpPeak)
{
	constexpr float landingTolerance = 8.f;
	Result result{ previous };
	float dx = movement.x;
	// Sweep to the nearest solid side, including moves larger than a tile.
	for (const auto& collider : terrain) {
		const auto& wall = collider.bounds;
		if (collider.oneWay || previous.position.y >= wall.position.y + wall.size.y ||
		    previous.position.y + previous.size.y <= wall.position.y)
			continue;
		if (movement.x > 0.f && previous.position.x + previous.size.x <= wall.position.x)
			dx = std::min(dx, wall.position.x - previous.position.x - previous.size.x);
		else if (movement.x < 0.f && previous.position.x >= wall.position.x + wall.size.x)
			dx = std::max(dx, wall.position.x + wall.size.x - previous.position.x);
	}
	result.bounds.position.x += dx;
	result.blockedX = dx != movement.x;

	float dy = movement.y;
	for (const auto& collider : terrain) {
		const auto& floor = collider.bounds;
		if (result.bounds.position.x >= floor.position.x + floor.size.x ||
		    result.bounds.position.x + previous.size.x <= floor.position.x)
			continue;
		const float tolerance = atJumpPeak && collider.oneWay ? landingTolerance : 0.f;
		if (movement.y >= 0.f && previous.position.y + previous.size.y <= floor.position.y + tolerance) {
			const float distance = floor.position.y - previous.position.y - previous.size.y;
			// A small lift onto a platform must still leave room under solid ceilings.
			if (distance < 0.f) {
				auto lifted = result.bounds;
				lifted.position.y += distance;
				if (std::any_of(terrain.begin(), terrain.end(), [&](const Collider& other) {
					    return !other.oneWay && lifted.findIntersection(other.bounds);
				    }))
					continue;
			}
			if (distance <= dy) {
				dy = distance;
				result.grounded = true;
			}
		}
		else if (movement.y < 0.f && !collider.oneWay && previous.position.y >= floor.position.y + floor.size.y)
			dy = std::max(dy, floor.position.y + floor.size.y - previous.position.y);
	}
	result.bounds.position.y += dy;
	result.blockedY = dy != movement.y;
	return result;
}
