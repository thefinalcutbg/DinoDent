#pragma once

#include "Game.h"
#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <SFML/Graphics/RenderTexture.hpp>

class GameWidget : public QWidget
{
    Q_OBJECT

    bool setKey(int key, bool pressed);

    Game game;

    bool jumpKey = false;
    bool jumpPressed = false;

    sf::RenderTexture surface;

    QTimer timer;
    QElapsedTimer clock;

public:

    explicit GameWidget(QWidget* parent = nullptr);
    ~GameWidget() override;

signals:

    void exitRequested();

protected:

    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
};
