#include <iostream>
#include "processor.h"
#include <opencv2/opencv.hpp>

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QTimer>
#include <QDateTime>
#include <QScrollArea>
#include <QHBoxLayout> 
#include <QLineEdit>  
#include <QTabWidget>
#include "uiFunctions.h"
#include <QComboBox>

using namespace cv;
using namespace std;

int main(int argc, char** argv) {
	QApplication app(argc, argv);
	Processor processor = Processor();

	QWidget mainWidget;
	mainWidget.setWindowTitle("Counter");
	mainWidget.resize(1600, 800);

	QVBoxLayout* layout = new QVBoxLayout(&mainWidget);

	QTabWidget* tabWidget = new QTabWidget(&mainWidget);
	layout->addWidget(tabWidget);

	/*
	* MAIN TAB
	*/
	QWidget* mainTab = new QWidget();
	QVBoxLayout* mainTabLayout = new QVBoxLayout(mainTab);
	tabWidget->addTab(mainTab, "Main");

	QLabel* actionLabel = new QLabel("Action:", &mainWidget);
	mainTabLayout->addWidget(actionLabel);
	QLineEdit* actionTextBox = new QLineEdit(&mainWidget);
	mainTabLayout->addWidget(actionTextBox);

	QLabel* countDataLabel = new QLabel("Count Info:", &mainWidget);
	mainTabLayout->addWidget(countDataLabel);
	QLineEdit* countDataTextBox = new QLineEdit(&mainWidget);
	mainTabLayout->addWidget(countDataTextBox);

	QLabel* halvesCountLabel = new QLabel("Halves Count:", &mainWidget);
	mainTabLayout->addWidget(halvesCountLabel);
	QLineEdit* halvesCountTextBox = new QLineEdit(&mainWidget);
	mainTabLayout->addWidget(halvesCountTextBox);

	QLabel* halvesTrueCountLabel = new QLabel("Halves True Count:", &mainWidget);
	mainTabLayout->addWidget(halvesTrueCountLabel);
	QLineEdit* halvesTrueCountTextBox = new QLineEdit(&mainWidget);
	mainTabLayout->addWidget(halvesTrueCountTextBox);

	QHBoxLayout* imageAndHandLayout = new QHBoxLayout;
	imageAndHandLayout->setAlignment(Qt::AlignTop);
	mainTabLayout->addLayout(imageAndHandLayout);

	QLabel* playerImg = new QLabel(&mainWidget);
	imageAndHandLayout->addWidget(playerImg);

	QLabel* playersLabel = new QLabel("Player's Hand:", &mainWidget);
	QVBoxLayout* playersLayout = new QVBoxLayout;
	playersLayout->addWidget(playersLabel);
	QScrollArea* playersScrollArea = new QScrollArea(&mainWidget);
	QLabel* playersHand = new QLabel();
	playersHand->setWordWrap(true);
	playersScrollArea->setWidget(playersHand);
	playersScrollArea->setWidgetResizable(true);
	playersScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	playersScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	playersLayout->addWidget(playersScrollArea);
	imageAndHandLayout->addLayout(playersLayout);

	QLabel* dealerImg = new QLabel(&mainWidget);
	imageAndHandLayout->addWidget(dealerImg);

	QLabel* dealersLabel = new QLabel("Dealer's Hand:", &mainWidget);
	QVBoxLayout* dealersLayout = new QVBoxLayout;
	dealersLayout->addWidget(dealersLabel);
	QScrollArea* dealersScrollArea = new QScrollArea(&mainWidget);
	QLabel* dealersHand = new QLabel();
	dealersHand->setWordWrap(true);
	dealersScrollArea->setWidget(dealersHand);
	dealersScrollArea->setWidgetResizable(true);
	dealersScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	dealersScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	dealersLayout->addWidget(dealersScrollArea);
	imageAndHandLayout->addLayout(dealersLayout);

	QLabel* overallCardsLabel = new QLabel("Overall Cards:", &mainWidget);
	mainTabLayout->addWidget(overallCardsLabel);
	QScrollArea* overallCardsScrollArea = new QScrollArea(&mainWidget);
	QLabel* overallCards = new QLabel();
	overallCards->setWordWrap(true);
	overallCardsScrollArea->setWidget(overallCards);
	overallCardsScrollArea->setWidgetResizable(true);
	overallCardsScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	overallCardsScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	mainTabLayout->addWidget(overallCardsScrollArea);

	QPushButton* begin = new QPushButton("Start Processing", &mainWidget);
	QObject::connect(begin, &QPushButton::clicked, [&processor]() {
		processor.execute();
		});
	mainTabLayout->addWidget(begin);

	QPushButton* clearHands = new QPushButton("Clear Hands", &mainWidget);
	QObject::connect(clearHands, &QPushButton::clicked, [&processor]() {
		processor.clearHands();
		});
	mainTabLayout->addWidget(clearHands);

	QPushButton* clearTable = new QPushButton("Clear Table", &mainWidget);
	QObject::connect(clearTable, &QPushButton::clicked, [&processor]() {
		processor.startShoeCount();
		});
	mainTabLayout->addWidget(clearTable);

	// Set up the timer and the update function
	QTimer* updateTimer = new QTimer(&mainWidget);
	QObject::connect(updateTimer, &QTimer::timeout, [&]() {
		updateTextWidget(overallCards, processor.getOverallCardsStr());
		updateTextWidget(actionTextBox, processor.getActionStr());
		updateTextWidget(countDataTextBox, processor.getCountData());
		updateTextWidget(halvesCountTextBox, processor.getHalvesCountStr());
		updateTextWidget(halvesTrueCountTextBox, processor.getHalvesTrueCountStr());

		playersLabel->setText("Player's Hand: (" + QString::fromStdString(processor.getHandTotalDisplay(Person::PLAYER)) + ")");
		dealersLabel->setText("Dealer's Hand: (" + QString::fromStdString(processor.getHandTotalDisplay(Person::DEALER)) + ")");

		updateTextWidget(playersHand, processor.getPlayersCardsStr());
		updateTextWidget(dealersHand, processor.getDealersCardsStr());

		updateImageFromMat(playerImg, processor.getsPlayersImg());
		updateImageFromMat(dealerImg, processor.getsDealersImg());
		});
	updateTimer->start(400);



	/*
	* SETTINGS TAB
	*/
	QWidget* settingsTab = new QWidget();
	QVBoxLayout* settingsLayout = new QVBoxLayout(settingsTab);
	tabWidget->addTab(settingsTab, "Settings");

	// DAS Settings
	QHBoxLayout* dasLayout = new QHBoxLayout();
	QLabel* dasLabel = new QLabel("Select DAS:");
	QComboBox* dasSelect = new QComboBox();
	dasSelect->addItem("Double After Split Not Allowed");
	dasSelect->addItem("Double After Split Allowed");
	dasLayout->addWidget(dasLabel);
	dasLayout->addWidget(dasSelect);
	settingsLayout->addLayout(dasLayout);

	QObject::connect(dasSelect, QOverload<int>::of(&QComboBox::currentIndexChanged),
		[&](int index) {
			processor.saveDas(index);
		});

	// Deck Size Settings
	QHBoxLayout* deckLayout = new QHBoxLayout();
	QLabel* deckLabel = new QLabel("Select Deck Size:");
	QComboBox* deckSelect = new QComboBox();
	deckSelect->addItem("416 (8 Decks)");
	deckSelect->addItem("364 (7 Decks)");
	deckSelect->addItem("312 (6 Decks)");
	deckSelect->addItem("260 (5 Decks)");
	deckSelect->addItem("208 (4 Decks)");
	deckSelect->addItem("156 (3 Decks)");
	deckSelect->addItem("104 (2 Decks)");
	deckSelect->addItem("52 (1 Deck)");
	deckLayout->addWidget(deckLabel);
	deckLayout->addWidget(deckSelect);
	settingsLayout->addLayout(deckLayout);

	QObject::connect(deckSelect, QOverload<int>::of(&QComboBox::currentIndexChanged),
		[&](int index) {
			// Replace with appropriate function call
		});

	// Dealer 17 Settings
	QHBoxLayout* dealer17Layout = new QHBoxLayout();
	QLabel* dealer17Label = new QLabel("Select Dealer on 17");
	QComboBox* dealer17Select = new QComboBox();
	dealer17Select->addItem("Dealer Hits on 17");
	dealer17Select->addItem("Dealer Stands on 17");
	dealer17Layout->addWidget(dealer17Label);
	dealer17Layout->addWidget(dealer17Select);
	settingsLayout->addLayout(dealer17Layout);

	QObject::connect(dealer17Select, QOverload<int>::of(&QComboBox::currentIndexChanged),
		[&](int index) {
			// Replace with appropriate function call
		});

	// Ensure the settings layout does not stretch vertically beyond the required widgets
	settingsLayout->addStretch();


	/*
	* DISPLAY
	*/
	mainWidget.show();
	return app.exec();
}