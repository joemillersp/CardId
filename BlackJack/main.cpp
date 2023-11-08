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
#include <QHBoxLayout> // Include QHBoxLayout
#include <QLineEdit>   // Include QLineEdit

using namespace cv;
using namespace std;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    Processor processor = Processor();

    // Create main widget
    QWidget mainWidget;
    mainWidget.setWindowTitle("Simple Qt Example");
    mainWidget.resize(800, 400); // Adjust the window size

    QVBoxLayout* layout = new QVBoxLayout(&mainWidget);

    // Create a label and text box for the new content
    QLabel* actionLabel = new QLabel("Action:", &mainWidget);
    QLineEdit* actionTextBox = new QLineEdit(&mainWidget);

    // Add the new label and text box to the main layout
    layout->addWidget(actionLabel);
    layout->addWidget(actionTextBox);

    // Create a QHBoxLayout for the image and player's hand
    QHBoxLayout* imageAndHandLayout = new QHBoxLayout; // Create a horizontal layout
    layout->addLayout(imageAndHandLayout); // Add the horizontal layout to the main layout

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

    QLabel* playerImgLabel = new QLabel(&mainWidget);
    QLabel* dealerImgLabel = new QLabel(&mainWidget);

    // Set up a QTimer to periodically update all elements
    QTimer* updateTimer = new QTimer(&mainWidget);
    QObject::connect(updateTimer, &QTimer::timeout, [&]() {
        // Update the content of the action label and text box
        std::string actionString = processor.getActionStr();
        QString actionQString = QString::fromStdString(actionString);
        actionTextBox->setText(actionQString);

        // Update the content of the player's and dealer's labels with dynamic totals
        QString playersTotalString = QString::fromStdString(processor.getHandTotalDisplay(Person::PLAYER));
        QString dealersTotalString = QString::fromStdString(processor.getHandTotalDisplay(Person::DEALER));

        playersLabel->setText("Player's Hand: (" + playersTotalString + ")");
        dealersLabel->setText("Dealer's Hand: (" + dealersTotalString + ")");

        // Update the content of the player's and dealer's scroll areas
        playersHand->setText(QString::fromStdString(processor.getPlayersCardsStr()));
        dealersHand->setText(QString::fromStdString(processor.getDealersCardsStr()));

        // Update the images
        Mat playerMat = processor.getsPlayersImg();
        Mat dealerMat = processor.getsDealersImg();

        if (!playerMat.empty() && !dealerMat.empty()) {
            cv::cvtColor(playerMat, playerMat, cv::COLOR_BGR2RGB);
            cv::cvtColor(dealerMat, dealerMat, cv::COLOR_BGR2RGB);

            QImage qPlayerImage(playerMat.data, playerMat.cols, playerMat.rows, playerMat.step, QImage::Format_RGB888);
            QImage qDealerImage(dealerMat.data, dealerMat.cols, dealerMat.rows, dealerMat.step, QImage::Format_RGB888);

            // Display the QImage in the QLabel
            QPixmap pixmapPlayer = QPixmap::fromImage(qPlayerImage);
            playerImgLabel->setPixmap(pixmapPlayer);

            QPixmap pixmapDealer = QPixmap::fromImage(qDealerImage);
            dealerImgLabel->setPixmap(pixmapDealer);
        }
        });    updateTimer->start(1000); // Update every 1000 milliseconds (1 second)

    QPushButton* begin = new QPushButton("Start Processing", &mainWidget);
    QObject::connect(begin, &QPushButton::clicked, [&processor]() {
        processor.captureAndDisplayTable();
        });

    // Create a QVBoxLayout for the player's hand label and scroll area
    QVBoxLayout* playersLayout = new QVBoxLayout;
    playersLayout->addWidget(playersLabel); // Add the player's label
    playersLayout->addWidget(playersScrollArea); // Add the player's scroll area

    // Create a QVBoxLayout for the dealer's hand label and scroll area
    QVBoxLayout* dealersLayout = new QVBoxLayout;
    dealersLayout->addWidget(dealersLabel); // Add the dealer's label
    dealersLayout->addWidget(dealersScrollArea); // Add the dealer's scroll area

    imageAndHandLayout->addWidget(playerImgLabel); // Add the image label to the horizontal layout
    imageAndHandLayout->addLayout(playersLayout); // Add the player's layout to the horizontal layout
    imageAndHandLayout->addWidget(dealerImgLabel); // Add the image label to the horizontal layout
    imageAndHandLayout->addLayout(dealersLayout); // Add the dealer's layout to the horizontal layout

    // Set the alignment of the imageAndHandLayout to align items to the top
    imageAndHandLayout->setAlignment(Qt::AlignTop);

    // Add the remaining widgets to the main layout
    layout->addWidget(begin);
    layout->addWidget(clearTable);

    mainWidget.show();

    return app.exec();
}
