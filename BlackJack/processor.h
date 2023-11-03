#pragma once

// Standard Library includes
#include <iostream>
#include <tchar.h>
#include <thread>
#include <vector>

// Windows-specific includes
#include <Windows.h>
#include <gdiplus.h>

// External library includes
#include <leptonica/allheaders.h>
#include <opencv2/opencv.hpp>
#include <opencv2/text/ocr.hpp>
#include <tesseract/baseapi.h>
// Qt
#include <QImage>
#include <QPixmap>
#include <stdexcept> // For std::logic_error
#include <QVector>
#include <QRgb>

// Local project includes
#include "card.h"
#include "person.h"

// Linking directives
#pragma comment(lib, "gdiplus.lib")

using namespace cv;
using namespace std;

class Processor {
private:
    std::list<Card> dealersHand;
    std::list<Card> playersHand;

    QImage matToQImage(const cv::Mat& mat);
    void printCardsOnTable();
    bool matchLocExistsInList(const std::list<Card>& cardsList, const cv::Point& matchLoc);

public:
    Processor();
    void captureAndDisplayTable();
    std::string getPlayersCardsStr();
    std::string getDealersCardsStr();
    void highlightTemplateMatch(cv::Mat* img, Person person);
    void clearCards();
};
