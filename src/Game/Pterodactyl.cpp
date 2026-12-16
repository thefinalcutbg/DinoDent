#include "Pterodactyl.h"
#include "GameArt.h"

#include <algorithm>

// Visual correction only. Keep the collision envelope unchanged.
static sf::Vector2f gripOffset(bool left)
{
    return { left ? -3.f : 3.f, 7.f };
}

Pterodactyl::Pterodactyl(float left, float right) : chunkLeft(left), chunkRight(right)
{
	flap();
}

void Pterodactyl::flap()
{
	flapRemaining = 5.f / 12.f;
}

float Pterodactyl::flapTime() const
{
	// Hold the glide pose between player-triggered flaps.
	return flapRemaining > 0.f ? 0.5f - flapRemaining : 2.f / 12.f;
}

void Pterodactyl::update(float seconds, float speed)
{
	if (isCarrying()) {
		flapRemaining = std::max(0.f, flapRemaining - seconds);
		return;
	}

	remaining -= seconds;
	if (state == State::Falling) {
		fallSpeed += 2200.f * seconds;
		position.y += fallSpeed * seconds;
	}
	else {
		const float horizontalSpeed = speed + 160.f;
		position += sf::Vector2f(facingLeft ? -horizontalSpeed : horizontalSpeed, -260.f) * seconds;
		animation += seconds;
	}
}

sf::FloatRect Pterodactyl::getBounds(sf::Vector2f playerPosition)
{
	// Stable flap envelope with 12 pixels of ceiling forgiveness at the top.
	const sf::Vector2f size{ 88.f, 68.f };
	return { playerPosition + offset - size / 2.f, size };
}

void Pterodactyl::applyCollision(const Collision::Result& collision, sf::Vector2f playerPosition, bool left)
{
	if (!isCarrying()) return;
	if (collision.blockedX || (collision.blockedY && !collision.grounded))
		state = State::Falling;
	else if (collision.grounded || playerPosition.x <= chunkLeft || playerPosition.x >= chunkRight)
		state = State::FlyingAway;
	else return;

	// Once detached, the bird moves independently of the dinosaur.
	position = playerPosition + offset + gripOffset(left);
	facingLeft = left;
	animation = flapTime();
}

void Pterodactyl::draw(sf::RenderTarget& target, const GameArt& art, sf::Vector2f playerPosition, bool left) const
{
	if (isCarrying())
		art.drawPterodactyl(target, playerPosition + offset + gripOffset(left), left, flapTime());
	else
		art.drawPterodactyl(target, position, facingLeft, animation, state == State::Falling);
}