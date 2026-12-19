#pragma once
#include "PixelFont.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

class RankingOverlay {

    std::vector<std::pair<std::u32string, int>> rows;

    std::u32string titleText;

    enum class Direction { Up = -1, None = 0, Down = 1 };

    int mine = 0;

    int trargetRowIdx = 0;

    Direction held = Direction::None;

    float position=0, 
        
    delay=0;

public:
    void showCurrentScore(unsigned score) {
        rows.clear();
        titleText = U"ТЕКУЩ РЕЗУЛТАТ: " + PixelFont::number(score);
    }
    void show(std::vector<std::pair<std::u32string, int>> entries, int playerIndex, bool personalBest) {

        if (personalBest){

            titleText = U"НОВ ЛИЧЕН РЕКОРД!";

            if(playerIndex < 10) titleText = U"РЕКОРД В ТОП 10!";
        }

        rows=std::move(entries);
        mine = trargetRowIdx = playerIndex;
        position = float(trargetRowIdx);
        held = Direction::None;
    }
    void update(float dt, int input) {
        if (rows.empty()) return;
        const auto direction = input < 0 ? Direction::Up : input > 0 ? Direction::Down : Direction::None;
        delay-=dt;
        if (direction != Direction::None && (direction != held || delay <= 0)) {
            trargetRowIdx = std::clamp(trargetRowIdx + static_cast<int>(direction), 0, int(rows.size()) - 1);
            delay=direction==held ? .105f : .32f;
        }
        held=direction;
        position+=(trargetRowIdx - position)*(1.f-std::exp(-17.f*dt));
    }
    void draw(sf::RenderTarget& target,float width) const {
        const float k=std::min(1.f,width/560.f);
        sf::VertexArray batch(sf::PrimitiveType::Triangles);
        auto text=[&](std::u32string_view s,float x,float y,float size,sf::Color color,float anchor=0.f){
            x=width/2+k*(x-size*(6*s.size()-1)*anchor);
            size*=k;
            PixelFont::append(batch, s, x, y, size, color);
        };
        const sf::Color gold(255,217,64), white=sf::Color::White;
        if (!titleText.empty()) text(titleText,0,106,3.f,white,.5f);
        for (int i=std::max(0,int(position)-4);i<int(rows.size()) && i<position+4;++i) {
            float d=i-position;
            float y=300+40*d;
            auto color=i==mine ? gold : white;
            color.a=static_cast<std::uint8_t>(255*std::clamp(4.f-std::abs(d),0.f,1.f));
            const auto& [name, points] = rows[i];
            const auto rank = PixelFont::number(i + 1) + U".";
            const auto digits = PixelFont::number(static_cast<unsigned>(points));
            constexpr float size = 2.5f, halfWidth = 210.f, minGap = 54.f;
            const float scoreWidth = size * (6.f * digits.size() - 1.f);
            const float nameUnits = std::max(1.f, 6.f * name.size() - 1.f);
            const float nameSize = std::min(size, (2.f * halfWidth - minGap - scoreWidth) / nameUnits);
            const float rankSize = std::min(size, 46.f / (6.f * rank.size() - 1.f));
            text(rank, -halfWidth - 16.f, y, rankSize, color, 1);
            text(name, -halfWidth, y, nameSize, color);
            text(digits, halfWidth, y, size, color, 1);
        }
        if (rows.size()>1) text(U"↑ ↓  ПРЕГЛЕД",0,486,2.5f,white,.5f);
        PixelFont::draw(target, batch);
    }
};

