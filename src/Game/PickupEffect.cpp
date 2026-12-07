#include "PickupEffect.h"
#include "GameArt.h"

#include <SFML/Graphics/RectangleShape.hpp>
#include <algorithm>
#include <cmath>
#include <numbers>

PickupEffect::PickupEffect(const GameArt& art, TileType type, sf::FloatRect bounds, std::mt19937& random)
{
	const auto& image = art.getCollectibleImage(type);
	const auto source = image.getSize();
	sf::Vector2f size = bounds.size;
	float scale = 1.f;
	if (source.x && source.y) {
		scale = std::min(size.x / source.x, size.y / source.y);
		size = sf::Vector2f(source) * scale;
	}
	const auto origin = bounds.position + (bounds.size - size) / 2.f;
	std::uniform_real_distribution<float> angle(0.f, 2.f * std::numbers::pi_v<float>);
	std::uniform_real_distribution<float> speed(65.f, 115.f);
	std::uniform_real_distribution<float> lifetime(0.2f, 0.35f);
	for (float y = 2.f; y < size.y; y += 4.f)
		for (float x = 2.f; x < size.x; x += 4.f) {
			const auto color = source.x && source.y
			                       ? image.getPixel({ std::min(source.x - 1, static_cast<unsigned int>(x / scale)),
			                                          std::min(source.y - 1, static_cast<unsigned int>(y / scale)) })
			                       : sf::Color::Yellow;
			if (color.a < 128) continue;
			const float direction = angle(random);
			const float burstSpeed = speed(random);
			pixels.push_back(
			    { origin + sf::Vector2f(x, y),
			      { std::cos(direction) * burstSpeed, std::sin(direction) * burstSpeed }, color, lifetime(random) });
		}
}

void PickupEffect::update(float seconds)
{
	for (auto& pixel : pixels) {
		pixel.position += pixel.velocity * seconds;
		pixel.remaining -= seconds;
	}
	std::erase_if(pixels, [](const Pixel& pixel) { return pixel.remaining <= 0.f; });
}

void PickupEffect::draw(sf::RenderTarget& target) const
{
	sf::RectangleShape square({ 4.f, 4.f });
	square.setOrigin({ 2.f, 2.f });
	for (const auto& pixel : pixels) {
		auto color = pixel.color;
		color.a = 255;
		square.setFillColor(color);
		square.setPosition({ std::round(pixel.position.x), std::round(pixel.position.y) });
		target.draw(square);
	}
}
