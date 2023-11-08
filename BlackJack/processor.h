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

// Local project includes
#include "card.h"
#include "person.h"

// Linking directives
#pragma comment(lib, "gdiplus.lib")

using namespace cv;
using namespace std;

class Processor {

private:
	std::vector<Card> dealersHand;
	std::vector<Card> playersHand;
	Mat playersImg;
	Mat dealersImg;

	void printCardsOnTable();
	bool matchLocExistsInList(const std::vector<Card>& cardsVector, const cv::Point& matchLoc);
	bool isTenValueCard(const Rank& rank) const;
	int getSoftTotalExcludingAces() const;
	int computePlayerHandTotal() const;
	bool playerHasBlackjack() const;

public:
	Processor();
	void captureAndDisplayTable();
	std::string getPlayersCardsStr();
	std::string getDealersCardsStr();

	Mat getsPlayersImg() const;
	Mat getsDealersImg() const;
	std::string getActionStr() const;
	std::string getHandTotalDisplay(const Person person);

	void setPlayersImg(Mat img);
	void setDealersImg(Mat img);

	void highlightTemplateMatch(cv::Mat* img, Person person, int frameNum);
	void clearCards();

	bool isSoftPlayerHand() const;
};
