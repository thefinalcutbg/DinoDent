#include "GameWidget.h"

#include <QKeyEvent>
#include <algorithm>

GameWidget::GameWidget(QWidget* parent) : QWidget(parent)
{
	setAttribute(Qt::WA_NativeWindow);
	setAttribute(Qt::WA_PaintOnScreen);
	setAttribute(Qt::WA_NoSystemBackground);
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(400, 300);

	timer.setTimerType(Qt::PreciseTimer);
	timer.setInterval(16);
	connect(&timer, &QTimer::timeout, this, [this] {
		// Avoid a large physics step after a pause or dragging the window.
		const float seconds = std::min(static_cast<float>(clock.restart()) / 1000.f, 0.05f);
		if (height() > 0) game.setViewWidth(600.f * static_cast<float>(width()) / height());
		const bool wasDead = game.isDead();
		game.update(seconds, jumpKey, jumpPressed);
		jumpPressed = false;
		if (!wasDead && game.isDead()) {
			jumpKey = false;
		}

		update(); // Schedule paintEvent through Qt.
	});

}

GameWidget::~GameWidget()
{
	timer.stop();
	surface.close(); // Detach SFML before QWidget destroys the native window.
}

QPaintEngine* GameWidget::paintEngine() const
{
	return nullptr;
}

void GameWidget::showEvent(QShowEvent* event)
{
	QWidget::showEvent(event);

	if (!surface.isOpen()) surface.create(reinterpret_cast<sf::WindowHandle>(winId()));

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
	if (!surface.isOpen() || width() <= 0 || height() <= 0) return;

	// Keep 600 world units vertically; wider widgets reveal more horizontally.
	const auto pixelWidth = static_cast<unsigned int>(width() * devicePixelRatioF());
	const auto pixelHeight = static_cast<unsigned int>(height() * devicePixelRatioF());
	const sf::Vector2u pixels{ pixelWidth, pixelHeight };
	if (surface.getSize() != pixels) surface.setSize(pixels);
	game.setViewWidth(600.f * static_cast<float>(width()) / height());
	surface.clear(sf::Color::White);
	game.draw(surface);
	surface.display();
}

bool GameWidget::setKey(int key, bool pressed)
{

	switch (key) {
		case Qt::Key_Space:
			// Preserve quick release/press events between simulation ticks.
			if (pressed && !jumpKey) jumpPressed = true;
			jumpKey = pressed;
			return true;
		default:
			return false;
	}
}

void GameWidget::keyPressEvent(QKeyEvent* event)
{
	if (event->isAutoRepeat()) { event->accept(); return; }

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

	if (setKey(event->key(), true)) event->accept();
	else QWidget::keyPressEvent(event);


}

void GameWidget::keyReleaseEvent(QKeyEvent* event)
{
	if (event->isAutoRepeat()) return;
	if (setKey(event->key(), false)) event->accept();
	else QWidget::keyReleaseEvent(event);
}

void GameWidget::focusOutEvent(QFocusEvent* event)
{
	jumpKey = false; // Releasing keys outside the widget must not leave movement stuck.
	jumpPressed = false;
	QWidget::focusOutEvent(event);
}
