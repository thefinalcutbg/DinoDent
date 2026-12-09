#include "GameWidget.h"

#include <QApplication>
#include <QMainWindow>

int main(int argc, char* argv[])
{
	QApplication app(argc, argv);

	QMainWindow window;
	window.setWindowTitle("DinoGame");
	auto* game = new GameWidget(&window);
	window.setCentralWidget(game);
//	QObject::connect(game, &GameWidget::exitRequested, &window, &QWidget::close);
	window.resize(800, 600);
	window.show();

	return app.exec(); // Qt handles events and calls the widget's timer/paint functions.
}
