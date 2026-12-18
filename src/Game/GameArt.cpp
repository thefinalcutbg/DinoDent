#include "GameArt.h"
#include "PixelFont.h"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <algorithm>
#include <cmath>
#include <string>

namespace
{
    constexpr float fossilScale = 0.5f;
    constexpr std::array<AssetLoader::IMAGE_ID, 3> collectibleIds{
        AssetLoader::TOOTH, AssetLoader::REVERSE, AssetLoader::DOUBLE_JUMP
    };

    // Repeat UV coordinates without stretching a texture over an entire chunk.
    void drawRect(sf::RenderTarget& target, const sf::Texture& texture, sf::FloatRect rect, sf::Vector2f uv,
                  sf::Vector2f uvSize)
    {
        const auto p = rect.position;
        const auto s = rect.size;
        const auto white = sf::Color::White;
        const std::array<sf::Vertex, 6> vertices{
            { { p, white, uv },
              { { p.x + s.x, p.y }, white, { uv.x + uvSize.x, uv.y } },
              { { p.x, p.y + s.y }, white, { uv.x, uv.y + uvSize.y } },
              { { p.x + s.x, p.y }, white, { uv.x + uvSize.x, uv.y } },
              { { p.x + s.x, p.y + s.y }, white, { uv.x + uvSize.x, uv.y + uvSize.y } },
              { { p.x, p.y + s.y }, white, { uv.x, uv.y + uvSize.y } } }
        };
        sf::RenderStates states;
        states.texture = &texture;
        target.draw(vertices.data(), vertices.size(), sf::PrimitiveType::Triangles, states);
    }
}

GameArt::GameArt()
{
    // Keep only the visible bounds; reuse the original fossil textures.
    for (std::size_t id = AssetLoader::FOSSIL_BEGIN; id <= AssetLoader::FOSSIL_FINAL; ++id) {
        const auto imageId = static_cast<AssetLoader::IMAGE_ID>(id);
        const auto& texture = AssetLoader::image(imageId);
        const sf::Vector2i size(texture.getSize());

        const auto image = texture.copyToImage();
        int left = size.x, top = size.y;
        int right = -1, bottom = -1;
        for (int y = 0; y < size.y; ++y)
            for (int x = 0; x < size.x; ++x)
                if (image.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y) }).a >= 128) {
                    left = std::min(left, x);
                    top = std::min(top, y);
                    right = std::max(right, x);
                    bottom = std::max(bottom, y);
                }
        if (right >= left)
            fossils.push_back({imageId, {{left, top}, {right - left + 1, bottom - top + 1}}});
    }

    // Pickup particles sample the sprite colors on the CPU.
    for (std::size_t i = 0; i < collectibleImages.size(); ++i)
        collectibleImages[i] = AssetLoader::image(collectibleIds[i]).copyToImage();
}

void GameArt::drawBackground(sf::RenderTarget& target) const
{
    const auto& background = AssetLoader::image(AssetLoader::BACKGROUND);
    const auto size = background.getSize();
    const auto& view = target.getView();
    const float left = view.getCenter().x - view.getSize().x / 2.f;
    const float top = view.getCenter().y - view.getSize().y / 2.f;
    const float scale = view.getSize().y / size.y;
    const float width = size.x * scale;
    // Crossfade the start of each copy over the previous copy's tail.
    // This joins mismatched image edges without reversing the scenery.
    const float overlap = width * 0.15f;
    const float stride = width - overlap;
    const float firstTile = std::floor(left / stride) * stride - stride;
    sf::RenderStates states;
    states.texture = &background;
    for (float x = firstTile; x < left + view.getSize().x; x += stride) {
        const float bottom = top + view.getSize().y;
        const float uvOverlap = size.x * 0.15f;
        const float uvBottom = static_cast<float>(size.y);
        const sf::Color transparentWhite(255, 255, 255, 0);
        const auto white = sf::Color::White;
        const std::array<sf::Vertex, 6> fade{ { { { x, top }, transparentWhite, { 0.f, 0.f } },
                                                { { x + overlap, top }, white, { uvOverlap, 0.f } },
                                                { { x, bottom }, transparentWhite, { 0.f, uvBottom } },
                                                { { x + overlap, top }, white, { uvOverlap, 0.f } },
                                                { { x + overlap, bottom }, white, { uvOverlap, uvBottom } },
                                                { { x, bottom }, transparentWhite, { 0.f, uvBottom } } } };
        target.draw(fade.data(), fade.size(), sf::PrimitiveType::Triangles, states);
        drawRect(target, background, { { x + overlap, top }, { stride, view.getSize().y } }, { uvOverlap, 0.f },
                 { size.x - uvOverlap, uvBottom });
    }

}

void GameArt::drawSoil(sf::RenderTarget& target, const sf::FloatRect& bounds) const
{
    const auto& soil = AssetLoader::image(AssetLoader::SOIL);
    const float scale = 128.f / soil.getSize().x;
    drawRect(target, soil, bounds, bounds.position / scale, bounds.size / scale);
}

void GameArt::drawGrass(sf::RenderTarget& target, const sf::FloatRect& bounds, bool leftCap, bool rightCap,
                        bool underside) const
{
    const auto& left = AssetLoader::image(AssetLoader::GRASS_LEFT);
    const auto& middle = AssetLoader::image(AssetLoader::GRASS_MIDDLE);
    const auto& right = AssetLoader::image(AssetLoader::GRASS_RIGHT);
    const float scale = 30.f / middle.getSize().y;
    const float height = underside ? -30.f : 30.f;
    const float y = bounds.position.y - height * 0.42f;
    const float leftWidth = leftCap ? std::min(bounds.size.x / 2.f, left.getSize().x * scale) : 0.f;
    const float rightWidth = rightCap ? std::min(bounds.size.x / 2.f, right.getSize().x * scale) : 0.f;
    const float x = bounds.position.x + leftWidth;
    const float width = bounds.size.x - leftWidth - rightWidth;
    // Keep the pattern anchored to world space when neighboring chunks add or remove caps.
    if (width > 0.f)
        drawRect(target, middle, { { x, y }, { width, height } }, { x / scale, 0.f },
                 { width / scale, static_cast<float>(middle.getSize().y) });
    if (leftCap)
        drawRect(target, left, { { bounds.position.x - 4.f, y }, { leftWidth + 4.f, height } }, {},
                 sf::Vector2f(left.getSize()));
    if (rightCap)
        drawRect(target, right,
                 { { bounds.position.x + bounds.size.x - rightWidth, y }, { rightWidth + 4.f, height } }, {},
                 sf::Vector2f(right.getSize()));
}

sf::Vector2f GameArt::getFossilSize(unsigned int variant) const
{
    return sf::Vector2f(fossils[variant].bounds.size) * fossilScale;
}

void GameArt::drawFossil(sf::RenderTarget& target, unsigned int variant, sf::Vector2f position,
                         const sf::FloatRect& soilBounds) const
{
    const auto& fossil = fossils[variant];
    const auto& texture = AssetLoader::image(fossil.id);
    const auto size = sf::Vector2f(fossil.bounds.size) * fossilScale;
    const sf::Vector2f topLeft = position - size / 2.f;
    const sf::FloatRect fullBounds{ topLeft, size };
    if (const auto visible = fullBounds.findIntersection(soilBounds))
        drawRect(target, texture, *visible,
                 sf::Vector2f(fossil.bounds.position) + (visible->position - topLeft) / fossilScale,
                 visible->size / fossilScale);
}

void GameArt::drawIntroHelp(sf::RenderTarget& target, const sf::FloatRect& playerOnScreen) const
{
    const auto& introHelp = AssetLoader::image(AssetLoader::INTRO_KEYBOARD);
    const auto size = sf::Vector2f(introHelp.getSize());
    const float viewWidth = target.getView().getSize().x;
    const float width = std::min(820.f, viewWidth - 24.f);
    if (width <= 0.f) return;
    const float scale = width / size.x;
    const float x = std::clamp(playerOnScreen.position.x + playerOnScreen.size.x / 2.f - width / 2.f,
                               12.f, viewWidth - width - 12.f);
    const float y = std::max(58.f, playerOnScreen.position.y - size.y * scale - 55.f);
    sf::Sprite help(introHelp);
    help.setScale({ scale, scale });
    help.setPosition({ x, y });
    target.draw(help);
}

void GameArt::drawDeathSummary(sf::RenderTarget& target,
                               unsigned int teeth) const
{
    const auto& view = target.getView();

    const auto& collectedTeethTitle = AssetLoader::image(AssetLoader::COLLECTED_TEETH);
    const auto size = sf::Vector2f(collectedTeethTitle.getSize());

    const float width = std::min(560.f, view.getSize().x - 32.f);
    if (width <= 0.f) return;

    const float scale = width / size.x;
    const auto position = view.getCenter() - size * scale / 2.f;

    sf::Sprite title(collectedTeethTitle);
    title.setPosition(position);
    title.setScale({scale, scale});
    target.draw(title);

    const auto scorePosition = position + sf::Vector2f(
        size.x * 0.63f,
        size.y * 0.30f
    ) * scale;

    drawScore(target, teeth, scorePosition, 1.5f);
}

void GameArt::drawSpeaker(sf::RenderTarget& target, sf::FloatRect bounds, bool enabled) const
{
    // Build both pixel icons once on a transparent background.
    static const auto makeIcon = [](bool on) {
        sf::Image image({16, 16}, sf::Color::Transparent);
        const sf::Color light(255, 247, 215);

        for (unsigned x = 3; x <= 7; ++x) {
            const unsigned top = x <= 5 ? 6 : 11 - x;
            for (unsigned y = top; y < 16 - top; ++y)
                image.setPixel({x, y}, light);
        }
        for (unsigned i = 0; i < 4; ++i) {
            if (on) {
                image.setPixel({9, 6 + i}, light);
                const unsigned x = i == 0 ? 11 : 12;
                image.setPixel({x, 4 + i}, light);
                image.setPixel({x, 11 - i}, light);
            } else {
                const sf::Color red(255, 109, 96);
                image.setPixel({9 + i, 6 + i}, red);
                image.setPixel({9 + i, 9 - i}, red);
            }
        }
        return sf::Texture(image);
    };
    static const sf::Texture muted = makeIcon(false);
    static const sf::Texture audible = makeIcon(true);
    sf::Sprite icon(enabled ? audible : muted);
    icon.setPosition(bounds.position);
    icon.setScale(bounds.size / 16.f);
    target.draw(icon);
}

void GameArt::drawScore(sf::RenderTarget& target, unsigned int score, sf::Vector2f position, float scale) const
{
    drawCollectible(target, TileType::TOOTH, { position, { 30.f * scale, 30.f * scale } });
    sf::VertexArray batch(sf::PrimitiveType::Triangles);
    PixelFont::append(batch, PixelFont::number(score), position.x + 40.f * scale,
                      position.y + 15.f * scale, 3.f * scale, sf::Color::White);
    PixelFont::draw(target, batch);
}

void GameArt::drawCollectible(sf::RenderTarget& target, TileType type, const sf::FloatRect& bounds) const
{
    const auto index = static_cast<std::size_t>(type) - 1;
    const auto& texture = AssetLoader::image(collectibleIds[index]);
    const auto size = sf::Vector2f(texture.getSize());
    const float scale = std::min(bounds.size.x / size.x, bounds.size.y / size.y);
    sf::Sprite sprite(texture);
    sprite.setScale({ scale, scale });
    sprite.setPosition(bounds.position + (bounds.size - size * scale) / 2.f);
    target.draw(sprite);
}

void GameArt::drawPterodactyl(sf::RenderTarget& target, sf::Vector2f center, bool left, float animation,
                              bool upsideDown) const
{
    const int frame = static_cast<int>(std::fmod(std::max(0.f, animation) * 12.f, 6.f));
    const auto& texture = AssetLoader::image(static_cast<AssetLoader::IMAGE_ID>(AssetLoader::PTERODACTYL_BEGIN + frame));
    sf::Sprite sprite(texture);
    // All six 512 x 512 cells share this attachment pivot.
    sprite.setOrigin({ 240.f, 310.f });
    constexpr float pixelScale = 0.19f;
    sprite.setScale({ left ? -pixelScale : pixelScale, upsideDown ? -pixelScale : pixelScale });
    sprite.setPosition(center);
    target.draw(sprite);
}
void GameArt::drawDinosaurWing(sf::RenderTarget& target, unsigned int frame, sf::Vector2f shoulder, bool left, bool farWing) const
{
    const auto& texture = AssetLoader::image(static_cast<AssetLoader::IMAGE_ID>(AssetLoader::DINOSAUR_WING_BEGIN + frame));
    // Per-frame roots keep the shoulder fixed as the feather silhouettes change.
    constexpr std::array<sf::Vector2f, 4> roots{{ { 200.f, 175.f }, { 199.f, 175.f }, { 198.f, 175.f }, { 198.f, 175.f } }};
    sf::Sprite sprite(texture);
    sprite.setOrigin(roots[frame]);
    sprite.setPosition(shoulder);
    const float scale = farWing ? 0.187f : 0.22f;
    sprite.setScale({ left ? -scale : scale, scale });
    if (farWing) sprite.setColor(sf::Color(220, 220, 220));
    target.draw(sprite);
}

void GameArt::drawDinosaur(sf::RenderTarget& target, AssetLoader::IMAGE_ID frame, sf::Vector2f feet, bool left) const
{
    const auto& texture = AssetLoader::image(frame);
    const auto size = sf::Vector2f(AssetLoader::dinosaurFrameSize);
    sf::Sprite sprite(texture);
    // Every pose is padded to the same cell and bottom-aligned at its feet.
    sprite.setOrigin({ size.x / 2.f, size.y });
    sprite.setPosition(feet);
    sprite.setScale({ left ? -dinosaurScale : dinosaurScale, dinosaurScale });
    target.draw(sprite);
}
