
#include "GameWidget.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonArray>
#include <QKeyEvent>
#include <QVBoxLayout>
#include <QGuiApplication>
#include <QPlatformSurfaceEvent>
#include <QDebug>

#include "Network/NetworkManager.h"

#include "Model/User.h"

#if __has_include("Network/Calendar/Credentials.h")
#include "Network/Calendar/Credentials.h"
#else
    namespace Credentials {
        const char* HighScorePass = "";
};
#endif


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

        if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>();
            click && click->button == sf::Mouse::Button::Left) {
            const auto size = surface.getSize();
            if (size.y) {
                const float scale = 600.f / size.y;
                game.handleClick(sf::Vector2f(click->position) * scale, size.x * scale);
            }
        }

        if (event->is<sf::Event::FocusLost>()) {

            resetInput();
        }

        if (const auto* key =
                event->getIf<sf::Event::KeyPressed>()) {

            switch (key->code) {

            case sf::Keyboard::Key::Up:
                setKey(Qt::Key_Up, true);
                break;
            case sf::Keyboard::Key::Down:
                setKey(Qt::Key_Down, true);
                break;
            case sf::Keyboard::Key::Space:
                setKey(Qt::Key_Space, true);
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

            if (key->code == sf::Keyboard::Key::Up)
                setKey(Qt::Key_Up, false);
            if (key->code == sf::Keyboard::Key::Down)
                setKey(Qt::Key_Down, false);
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
        600.f * pixels.x / pixels.y
    );

    const bool wasDead = game.isDead();

    game.update(seconds, jumpKey, jumpPressed);

    jumpPressed = false;

    if (game.isDead()) {
        if (!wasDead) submitScore();
        game.scrollRanking(seconds, int(downHeld) - int(upHeld));
    }

    if (!wasDead && game.isDead())
        jumpKey = false;

    if (!surface.setActive(true))
        return;

    surface.clear(sf::Color::White);

    game.draw(surface);

    surface.display();

    (void)surface.setActive(false);
}

bool GameWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == renderWindow || watched == container) {

        switch (event->type()) {

        case QEvent::KeyPress:
        case QEvent::KeyRelease: {
            auto* keyEvent = static_cast<QKeyEvent*>(event);
            if (keyEvent->isAutoRepeat() || setKey(keyEvent->key(), event->type() == QEvent::KeyPress))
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

    case Qt::Key_Up:
    case Qt::Key_Down: {
        if (!game.isDead()) return false;
        bool& held = key == Qt::Key_Up ? upHeld : downHeld;
        if (held != pressed) {
            held = pressed;
            // Handle even taps that start and end between two frames.
            game.scrollRanking(0.f, int(downHeld) - int(upHeld));
        }
        return true;
    }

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

            upHeld = downHeld = false;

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
    upHeld = downHeld = false;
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

void GameWidget::submitScore()
{
    const auto score = game.getScore();
    game.leaderboard().showCurrentScore(score);

   const QUrl url("https://api.dinodent.bg");

	auto d = User::doctor();

    const QString lpk = QString::fromStdString(d.LPK);
	const QString firstName = QString::fromStdString(d.fname);
    const QString lastName = QString::fromStdString(d.lname);    

    const QByteArray body =
        "{\"firstName\":\"" + firstName.toUtf8() +
        "\",\"lastName\":\"" + lastName.toUtf8() +
        "\",\"lpk\":\"" + lpk.toUtf8() +
        "\",\"score\":" + QByteArray::number(score) + "}";

    QNetworkRequest request(url.resolved(QUrl("/api/scores")));
    request.setTransferTimeout(10000);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setRawHeader("DinoDent-Key", Credentials::HighScorePass);
    
    const auto network = NetworkManager::getManager();

    auto* reply = network->post(request, body);

    connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);

     connect(reply, &QNetworkReply::finished, this, [this, reply] { readScoreReply(reply); });
}

void GameWidget::readScoreReply(QNetworkReply* reply)
{
    if (!game.isDead()) return;

    if (reply->error() != QNetworkReply::NoError
        || reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200) {
        return;
    }

    auto result = QJsonDocument::fromJson(reply->readAll()).object();
    auto list = result.value("rankings").toArray();
    int rank = result.value("playerRank").toInt();
    auto personalBest = result.value("personalBest");
    
    if (rank < 1 || rank > list.size() || !personalBest.isBool()) return;

    std::vector<std::pair<std::u32string, int>> rows;

    rows.reserve(list.size());

    for (const auto& entry : list) {
        const auto row = entry.toObject();
        const auto firstName = row.value("firstName").toString();
        const auto lastName = row.value("lastName").toString();
        const auto points = row.value("score").toInteger(-1);
        if (firstName.isEmpty() || lastName.isEmpty() || points < 0 || points > 4294967295LL) return;

        // The API uses uint32 scores. Restore the unsigned value when drawing.
        rows.emplace_back(("д-р " + firstName + " " + lastName).toUpper().toStdU32String(), static_cast<int>(points));
    }

    game.leaderboard().show(std::move(rows), rank - 1, personalBest.toBool());
}
