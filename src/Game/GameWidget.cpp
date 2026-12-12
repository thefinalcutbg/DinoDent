
#include "GameWidget.h"

#include <QKeyEvent>
#include <QVBoxLayout>
#include <QGuiApplication>
#include <QPlatformSurfaceEvent>
#include <QDebug>

#include <SFML/Window/Event.hpp>

#include <algorithm>

GameWidget::GameWidget(QWidget* parent) : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(400, 300);

    renderWindow = new QWindow;
    renderWindow->setSurfaceType(QSurface::OpenGLSurface);

    container = QWidget::createWindowContainer(
        renderWindow, this
    );

    container->setFocusPolicy(Qt::StrongFocus);

    auto* layout = new QVBoxLayout(this);

    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(container);

    renderWindow->installEventFilter(this);
    container->installEventFilter(this);

    timer.setTimerType(Qt::PreciseTimer);
    timer.setInterval(16);

    connect(&timer, &QTimer::timeout,
            this, &GameWidget::renderFrame);
}

GameWidget::~GameWidget()
{
    timer.stop();

    renderWindow->removeEventFilter(this);
    container->removeEventFilter(this);
    AssetLoader::cleanup();
    surface.close();
}

void GameWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);

#ifdef Q_OS_LINUX
    if (QGuiApplication::platformName().startsWith("wayland")) {
        qWarning() << "SFML requires the X11 backend.";
        return;
    }
#endif

    clock.start();
    timer.start();

    container->setFocus();
    renderWindow->requestActivate();
}

void GameWidget::hideEvent(QHideEvent* event)
{
    timer.stop();

    resetInput();

    QWidget::hideEvent(event);
}

void GameWidget::renderFrame()
{
    if (!isVisible() || !renderWindow->isExposed()) {
        clock.restart();
        return;
    }

    if (!surface.isOpen()) {

#ifdef Q_OS_LINUX
        surface.create(
            static_cast<sf::WindowHandle>(
                renderWindow->winId()
            )
        );
#else
        surface.create(
            reinterpret_cast<sf::WindowHandle>(
                renderWindow->winId()
            )
        );
#endif

        if (!surface.isOpen()) {
            qWarning() << "Failed to create SFML surface";
            timer.stop();
            return;
        }

        surface.setVerticalSyncEnabled(false);
        surface.setKeyRepeatEnabled(false);

        clock.restart();
    }

    // Process native SFML events.
    // Qt remains responsible for the application event loop.

    while (const auto event = surface.pollEvent()) {

        if (event->is<sf::Event::FocusLost>()) {

            resetInput();
        }

        if (const auto* key =
                event->getIf<sf::Event::KeyPressed>()) {

            switch (key->code) {

            case sf::Keyboard::Key::Space:
                setKey(Qt::Key_Space, true);
                break;

            case sf::Keyboard::Key::Escape:
                setKey(Qt::Key_Escape, true);
                break;

            case sf::Keyboard::Key::P:
                setKey(Qt::Key_P, true);
                break;

            default:
                break;
            }
        }

        if (const auto* key =
                event->getIf<sf::Event::KeyReleased>()) {

            if (key->code == sf::Keyboard::Key::Space)
                setKey(Qt::Key_Space, false);
        }

        if (!isVisible() || !surface.isOpen())
            return;
    }

    const auto pixels = surface.getSize();

    if (pixels.x == 0 || pixels.y == 0) {
        clock.restart();
        return;
    }

    const float seconds = std::min(
        static_cast<float>(clock.restart()) / 1000.f,
        0.05f
    );

    game.setViewWidth(
        600.f * static_cast<float>(pixels.x) / pixels.y
    );

    const bool wasDead = game.isDead();

    game.update(seconds, jumpKey, jumpPressed);

    jumpPressed = false;

    if (!wasDead && game.isDead())
        jumpKey = false;

    if (!surface.setActive(true))
        return;

    surface.clear(sf::Color::White);

    game.draw(surface);

    surface.display();

    surface.setActive(false);
}

bool GameWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == renderWindow || watched == container) {

        switch (event->type()) {

        case QEvent::KeyPress: {

            auto* keyEvent = static_cast<QKeyEvent*>(event);

            if (keyEvent->isAutoRepeat())
                return true;

            if (setKey(keyEvent->key(), true))
                return true;

            break;
        }

        case QEvent::KeyRelease: {

            auto* keyEvent = static_cast<QKeyEvent*>(event);

            if (keyEvent->isAutoRepeat())
                return true;

            if (setKey(keyEvent->key(), false))
                return true;

            break;
        }

        case QEvent::FocusOut:

            resetInput();
            break;

        case QEvent::PlatformSurface: {

            if (watched == renderWindow) {

                auto* surfaceEvent =
                    static_cast<QPlatformSurfaceEvent*>(event);

                if (surfaceEvent->surfaceEventType() ==
                    QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed) {

                    surface.close();
                }
            }

            break;
        }

        default:
            break;
        }
    }

    return QWidget::eventFilter(watched, event);
}

bool GameWidget::setKey(int key, bool pressed)
{
    switch (key) {

    case Qt::Key_Space:

        if (!pressed) {

            spaceDown = false;
            jumpKey = false;

            return true;
        }

        if (spaceDown)
            return true;

        spaceDown = true;

        if (game.isDead()) {

            game.restart();

            jumpKey = false;
            jumpPressed = false;

            clock.restart();

            return true;
        }

        jumpPressed = true;
        jumpKey = true;

        return true;

    case Qt::Key_Escape:

        if (pressed && isVisible()) {

            game.pauseGame();

            resetInput();

            emit exitRequested();
        }

        return true;

    case Qt::Key_P:

        if (pressed)
            game.pauseGame();

        return true;

    default:

        return false;
    }
}

void GameWidget::resetInput()
{
    jumpKey = false;
    jumpPressed = false;
    spaceDown = false;
}

void GameWidget::keyPressEvent(QKeyEvent* event)
{
    if (event->isAutoRepeat()) {

        event->accept();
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
    resetInput();

    QWidget::focusOutEvent(event);
}
