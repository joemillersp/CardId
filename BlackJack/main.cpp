#include <iostream>
#include "processor.h"
#include <opencv2/opencv.hpp>

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QTimer>
#include <QScrollArea>

using namespace cv;
using namespace std;

int main(int argc, char** argv) {
	QApplication app(argc, argv);
	Processor processor = Processor();

	// Create main widget
	QWidget mainWidget;
	mainWidget.setWindowTitle("Simple Qt Example");
	mainWidget.resize(300, 200);
	QVBoxLayout* layout = new QVBoxLayout(&mainWidget);

	// Create labels for the player's and dealer's hands
	QLabel* playersLabel = new QLabel("Player's Hand:", &mainWidget);
	QLabel* dealersLabel = new QLabel("Dealer's Hand:", &mainWidget);

	// Create scroll areas for the cards
	QScrollArea* playersScrollArea = new QScrollArea(&mainWidget);
	QLabel* playersHand = new QLabel();
	playersHand->setWordWrap(true);
	playersScrollArea->setWidget(playersHand);
	playersScrollArea->setWidgetResizable(true);
	playersScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	playersScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

	QScrollArea* dealersScrollArea = new QScrollArea(&mainWidget);
	QLabel* dealersHand = new QLabel();
	dealersHand->setWordWrap(true);
	dealersScrollArea->setWidget(dealersHand);
	dealersScrollArea->setWidgetResizable(true);
	dealersScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	dealersScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

	// Create a button that will print to the console when clicked
	QPushButton* clearTable = new QPushButton("Clear Table", &mainWidget);
	QObject::connect(clearTable, &QPushButton::clicked, [&processor]() {
		processor.clearCards();
		});

	// Initialize the labels with the current value of cards
	playersHand->setText(QString::fromStdString(processor.getPlayersCardsStr()));
	dealersHand->setText(QString::fromStdString(processor.getDealersCardsStr()));

	// Set up a QTimer to periodically check for updates
	QTimer* timer = new QTimer(&mainWidget);
	QObject::connect(timer, &QTimer::timeout, [&processor, playersHand, dealersHand]() {
		playersHand->setText(QString::fromStdString(processor.getPlayersCardsStr()));
		dealersHand->setText(QString::fromStdString(processor.getDealersCardsStr()));
		});
	timer->start(1000); // Update every 1000 milliseconds (1 second)

	QLabel* imageLabel = new QLabel(&mainWidget);
	layout->addWidget(imageLabel);

	QPushButton* begin = new QPushButton("Start Processing", &mainWidget);
	QObject::connect(begin, &QPushButton::clicked, [&processor]() {
		processor.captureAndDisplayTable();
		});



	// Add the static labels and the scroll areas to the layout
	layout->addWidget(playersLabel);
	layout->addWidget(playersScrollArea);
	layout->addWidget(dealersLabel);
	layout->addWidget(dealersScrollArea);
	layout->addWidget(begin);
	layout->addWidget(clearTable);

	mainWidget.show();

	return app.exec();
}
