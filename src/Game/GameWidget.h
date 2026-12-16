
#pragma once

#include "Game.h"

#include <QWidget>
#include <QWindow>
#include <QTimer>
#include <QElapsedTimer>

#include <SFML/Graphics/RenderWindow.hpp>

class QNetworkReply;

class GameWidget : public QWidget
{
    Q_OBJECT

    Game game;

    void submitScore();
    void readScoreReply(QNetworkReply* reply);

    bool jumpKey = false;
    bool jumpPressed = false;
    bool spaceDown = false;
    bool upHeld = false;
    bool downHeld = false;

    QWindow* renderWindow = nullptr;
    QWidget* container = nullptr;

    sf::RenderWindow surface;

    QTimer timer;
    QElapsedTimer clock;

    void renderFrame();
    void resetInput();

    bool setKey(int key, bool pressed);

public:

    explicit GameWidget(QWidget* parent = nullptr);
    ~GameWidget() override;

signals:

    void exitRequested();

protected:

    bool eventFilter(QObject* watched, QEvent* event) override;

    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
};
