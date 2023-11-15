#pragma once

// Standard Library includes
#include <iostream>
#include <vector>
#include <thread>
#include <Windows.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#include <opencv2/opencv.hpp>
#include <opencv2/text/ocr.hpp>
#include <tesseract/baseapi.h>
#include "card.h"
#include "person.h"
#include "dealerPosition.h"
#include "playerPosition.h"


class Processor {
private:
	std::vector<Card> dealersHand;
	std::vector<Card> playersHand;
	std::vector<Card> tableCards;

	cv::Mat playersImg;
	cv::Mat dealersImg;

	std::ostringstream oss;

	// Settings 
	int deckSize;
	bool standOn17;
	bool dasOffered;

	// Functions
	bool matchLocExistsInList(const std::vector<Card>& cardsVector, const cv::Point& matchLoc);
	void highlightTemplateMatch(cv::Mat* img, Person person, int frameNum);

public:
	Processor();

	void execute();

	std::string getPlayersCardsStr();
	std::string getDealersCardsStr();
	cv::Mat getsPlayersImg() const;
	cv::Mat getsDealersImg() const;
	std::string getActionStr() const;
	std::string getHandTotalDisplay(const Person person);
	std::string getCountData();
	double getHalvesCount();
	std::string getHalvesCountStr();
	std::string getHalvesTrueCountStr();

	std::string getOverallCardsStr();

	void saveDas(int i);

	void setPlayersImg(cv::Mat img);
	void setDealersImg(cv::Mat img);

	void clearHands();
	void startShoeCount();
};
