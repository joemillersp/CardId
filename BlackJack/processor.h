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


class Processor {
private:
	std::vector<Card> dealersHand;
	std::vector<Card> playersHand;
	std::vector<Card> tableCards;

	cv::Mat playersImg;
	cv::Mat dealersImg;

	std::ostringstream oss;
	std::string generateCardShortHandName(const Card& card);

	void printCardsOnTable();
	bool matchLocExistsInList(const std::vector<Card>& cardsVector, const cv::Point& matchLoc);
	bool isTenValueCard(const Rank& rank) const;
	int getSoftTotalExcludingAces() const;
	int computePlayerHandTotal() const;
	bool playerHasBlackjack() const;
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

	void setPlayersImg(cv::Mat img);
	void setDealersImg(cv::Mat img);

	void clearHands();
	void startShoeCount();

	void stopProcess();

	bool isSoftPlayerHand() const;
};
