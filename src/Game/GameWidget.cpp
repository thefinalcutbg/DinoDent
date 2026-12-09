#include "GameWidget.h"

#include <QKeyEvent>
#include <QPainter>
#include <QImage>
#include <algorithm>

GameWidget::GameWidget(QWidget* parent) : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(400, 300);

    timer.setTimerType(Qt::PreciseTimer);
    timer.setInterval(16);

    connect(&timer, &QTimer::timeout, this, [this] {

        const float seconds = std::min(
            static_cast<float>(clock.restart()) / 1000.f,
            0.05f
            );

        if (height() > 0)
            game.setViewWidth(
                600.f * static_cast<float>(width()) / height()
                );

        const bool wasDead = game.isDead();

        game.update(seconds, jumpKey, jumpPressed);

        jumpPressed = false;

        if (!wasDead && game.isDead())
            jumpKey = false;

        update();
    });
}

GameWidget::~GameWidget()
{
    timer.stop();
}

void GameWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);

    clock.start();
    timer.start();

    setFocus();
}

void GameWidget::hideEvent(QHideEvent* event)
{
    timer.stop();

    jumpKey = false;
    jumpPressed = false;

    QWidget::hideEvent(event);
}

void GameWidget::paintEvent(QPaintEvent*)
{
    if (width() <= 0 || height() <= 0)
        return;

    const sf::Vector2u pixels{
        static_cast<unsigned int>(width()),
        static_cast<unsigned int>(height())
    };

    if (surface.getSize() != pixels) {

        if (!surface.resize(pixels))
            return;
    }

    game.setViewWidth(
        600.f * static_cast<float>(width()) / height()
        );

    surface.clear(sf::Color::White);

    game.draw(surface);

    surface.display();

    const auto frame = surface.getTexture().copyToImage();

    const QImage image(
        frame.getPixelsPtr(),
        width(),
        height(),
        QImage::Format_RGBA8888
        );

    QPainter painter(this);

    painter.drawImage(rect(), image);
}

bool GameWidget::setKey(int key, bool pressed)
{
    switch (key) {

    case Qt::Key_Space:

        if (pressed && !jumpKey)
            jumpPressed = true;

        jumpKey = pressed;

        return true;

    default:

        return false;
    }
}

void GameWidget::keyPressEvent(QKeyEvent* event)
{
    if (event->isAutoRepeat()) {

        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Space && game.isDead()) {

        game.restart();

        jumpKey = false;
        jumpPressed = false;

        clock.restart();

        update();

        event->accept();
        return;
    }

    if (event->key() == Qt::Key_Escape) {

        game.pauseGame();

        emit exitRequested();

        return;
    }

    if (event->key() == Qt::Key_P) {

        game.pauseGame();

        return;
    }

    if (setKey(event->key(), true))
        event->accept();
    else
        QWidget::keyPressEvent(event);
}

void GameWidget::keyReleaseEvent(QKeyEvent* event)
{
    if (event->isAutoRepeat())
        return;

    if (setKey(event->key(), false))
        event->accept();
    else
        QWidget::keyReleaseEvent(event);
}

void GameWidget::focusOutEvent(QFocusEvent* event)
{
    jumpKey = false;
    jumpPressed = false;

    QWidget::focusOutEvent(event);
}
