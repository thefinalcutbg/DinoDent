#include "GameArt.h"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <algorithm>
#include <cmath>
#include <string>

namespace
{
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

    sf::IntRect visibleBounds(const sf::Image& image, sf::IntRect region)
    {
        int left = region.position.x + region.size.x, top = region.position.y + region.size.y;
        int right = -1, bottom = -1;
        for (int y = region.position.y; y < region.position.y + region.size.y; ++y)
            for (int x = region.position.x; x < region.position.x + region.size.x; ++x)
                if (image.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y) }).a >= 128) {
                    left = std::min(left, x);
                    top = std::min(top, y);
                    right = std::max(right, x);
                    bottom = std::max(bottom, y);
                }
        if (right < left || bottom < top) return {};
        return { { left, top }, { right - left + 1, bottom - top + 1 } };
    }
}

GameArt::GameArt()
{
    // Keep only the visible bounds; reuse the original fossil textures.
    for (std::size_t id = AssetLoader::FOSSIL_BEGIN; id <= AssetLoader::FOSSIL_FINAL; ++id) {
        const auto imageId = static_cast<AssetLoader::IMAGE_ID>(id);
        const auto& texture = AssetLoader::image(imageId);
        const auto size = texture.getSize();
        if (!size.x || !size.y) continue;

        const auto image = texture.copyToImage();
        const auto bounds = visibleBounds(image, {{0, 0}, sf::Vector2i(size)});
        if (bounds.size.x > 0 && bounds.size.y > 0)
            fossils.push_back({imageId, bounds});
    }

    // Collision code still needs CPU-side pixel access. Read back once.
    for (std::size_t i = 0; i < collectibleImages.size(); ++i) {
        const auto& texture = AssetLoader::image(collectibleIds[i]);
        const auto size = texture.getSize();
        if (size.x && size.y)
            collectibleImages[i] = texture.copyToImage();
    }
}

void GameArt::drawBackground(sf::RenderTarget& target) const
{
    const auto& background = AssetLoader::image(AssetLoader::BACKGROUND);
    const auto size = background.getSize();
    if (size.x == 0 || size.y == 0) return;
    const auto view = target.getView();
    const float left = view.getCenter().x - view.getSize().x / 2.f;
    const float top = view.getCenter().y - view.getSize().y / 2.f;
    const float scale = view.getSize().y / size.y;
    const float width = size.x * scale;
    // Crossfade the start of each copy over the previous copy's tail.
    // This joins mismatched image edges without reversing the scenery.
    const float overlap = width * 0.15f;
    const float stride = width - overlap;
    constexpr float backgroundScrollFactor = 1.f; // 1 matches camera scrolling; lower values slow the background.
    const float backgroundLeft = left * backgroundScrollFactor;
    const float firstTile = left - backgroundLeft + std::floor(backgroundLeft / stride) * stride - stride;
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

bool GameArt::drawSoil(sf::RenderTarget& target, const sf::FloatRect& bounds) const
{
    const auto& soil = AssetLoader::image(AssetLoader::SOIL);
    if (soil.getSize().x == 0) return false;
    const float scale = 128.f / soil.getSize().x;
    drawRect(target, soil, bounds, bounds.position / scale, bounds.size / scale);
    return true;
}

bool GameArt::drawGrass(sf::RenderTarget& target, const sf::FloatRect& bounds, bool leftCap, bool rightCap,
                        bool underside) const
{
    const auto& left = AssetLoader::image(AssetLoader::GRASS_LEFT);
    const auto& middle = AssetLoader::image(static_cast<AssetLoader::IMAGE_ID>(AssetLoader::GRASS_LEFT + 1));
    const auto& right = AssetLoader::image(static_cast<AssetLoader::IMAGE_ID>(AssetLoader::GRASS_LEFT + 2));
    if (!left.getSize().x || !left.getSize().y ||
        !middle.getSize().x || !middle.getSize().y ||
        !right.getSize().x || !right.getSize().y) return false;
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
    return true;
}

sf::Vector2f GameArt::getFossilSize(unsigned int variant) const
{
    if (fossils.empty()) return {};
    return sf::Vector2f(fossils[variant % fossils.size()].bounds.size) * 0.5f;
}

void GameArt::drawFossil(sf::RenderTarget& target, unsigned int variant, sf::Vector2f position,
                         const sf::FloatRect& soilBounds) const
{
    if (fossils.empty()) return;
    const auto& fossil = fossils[variant % fossils.size()];
    const auto& texture = AssetLoader::image(fossil.id);
    constexpr float fossilScale = 0.5f;
    const auto size = getFossilSize(variant);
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
    if (size.x == 0.f) return;
    const float viewWidth = target.getView().getSize().x;
    const float width = std::min(420.f, viewWidth - 24.f);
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
    const auto view = target.getView();
    const auto center = view.getCenter();

    const auto& collectedTeethTitle = AssetLoader::image(AssetLoader::COLLECTED_TEETH);
    const auto size = sf::Vector2f(collectedTeethTitle.getSize());
    if (size.x == 0.f) return;

    const float width = std::min(560.f, view.getSize().x - 32.f);
    if (width <= 0.f) return;

    const float scale = width / size.x;
    const auto position = center - size * scale / 2.f;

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

void GameArt::drawScore(sf::RenderTarget& target, unsigned int score, sf::Vector2f position, float scale) const
{
    // A small built-in pixel font keeps the HUD independent of system fonts.
    constexpr const char* digits[] = { "111101101101111", "010110010010111", "111001111100111", "111001111001111",
                                       "101101111001001", "111100111001111", "111100111101111", "111001001001001",
                                       "111101111101111", "111101111001111" };
    drawCollectible(target, TileType::TOOTH, { position, { 30.f * scale, 30.f * scale } });
    sf::RectangleShape pixel({ 4.f * scale, 4.f * scale });
    float x = position.x + 40.f * scale;
    for (char digit : std::to_string(score)) {
        for (int pass = 0; pass < 2; ++pass)
            for (int row = 0; row < 5; ++row)
                for (int col = 0; col < 3; ++col)
                    if (digits[digit - '0'][row * 3 + col] == '1') {
                        const float offset = pass == 0 ? 2.f * scale : 0.f;
                        pixel.setFillColor(pass == 0 ? sf::Color(30, 45, 65) : sf::Color::White);
                        pixel.setPosition({ x + col * 4.f * scale + offset, position.y + (5.f + row * 4.f) * scale + offset });
                        target.draw(pixel);
                    }
        x += 16.f * scale;
    }
}

void GameArt::drawCollectible(sf::RenderTarget& target, TileType type, const sf::FloatRect& bounds, float animation) const
{
    if (type == TileType::PTERODACTYL) {
        drawPterodactyl(target, bounds.position + bounds.size / 2.f, false, animation);
        return;
    }
    const auto index = static_cast<std::size_t>(type) - 1;
    if (index >= collectibleIds.size()) return;
    const auto& texture = AssetLoader::image(collectibleIds[index]);
    const auto size = sf::Vector2f(texture.getSize());
    if (size.x == 0.f || size.y == 0.f) {
        sf::RectangleShape fallback(bounds.size);
        fallback.setPosition(bounds.position);
        fallback.setFillColor(sf::Color::Yellow);
        target.draw(fallback);
        return;
    }
    const float scale = std::min(bounds.size.x / size.x, bounds.size.y / size.y);
    sf::Sprite sprite(texture);
    sprite.setScale({ scale, scale });
    sprite.setPosition(bounds.position + (bounds.size - size * scale) / 2.f);
    target.draw(sprite);
}

void GameArt::drawPterodactyl(sf::RenderTarget& target, sf::Vector2f center, bool left, float animation,
                              float scale, bool upsideDown) const
{
    const int frame = static_cast<int>(std::fmod(std::max(0.f, animation) * 12.f, 6.f));
    const auto& texture = AssetLoader::image(static_cast<AssetLoader::IMAGE_ID>(AssetLoader::PTERODACTYL_BEGIN + frame));
    const auto size = texture.getSize();
    if (size.x == 0 || size.y == 0) return;
    sf::Sprite sprite(texture);
    // All six 512 x 512 cells share this attachment pivot.
    sprite.setOrigin({ 240.f, 310.f });
    const float pixelScale = 0.19f * scale;
    sprite.setScale({ left ? -pixelScale : pixelScale, upsideDown ? -pixelScale : pixelScale });
    sprite.setPosition(center);
    target.draw(sprite);
}
void GameArt::drawDinosaurWing(sf::RenderTarget& target, unsigned int frame, sf::Vector2f shoulder, bool left, bool farWing) const
{
    if (frame >= 4) return;
    const auto& texture = AssetLoader::image(static_cast<AssetLoader::IMAGE_ID>(AssetLoader::DINOSAUR_WING_BEGIN + frame));
    if (!texture.getSize().x) return;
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

bool GameArt::drawDinosaur(sf::RenderTarget& target, AssetLoader::IMAGE_ID frame, sf::Vector2f feet, bool left) const
{
    if (frame < AssetLoader::DINOSAUR_RUN_BEGIN || frame > AssetLoader::DINOSAUR_IDLE_CLOSED) return false;
    const auto& texture = AssetLoader::image(frame);
    if (!texture.getSize().x) return false;
    const auto size = sf::Vector2f(AssetLoader::dinosaurFrameSize);
    sf::Sprite sprite(texture);
    // Every pose is padded to the same cell and bottom-aligned at its feet.
    sprite.setOrigin({ size.x / 2.f, size.y });
    sprite.setPosition(feet);
    sprite.setScale({ left ? -dinosaurScale : dinosaurScale, dinosaurScale });
    target.draw(sprite);
    return true;
}
