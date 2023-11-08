// Include guards to prevent double inclusion
#ifndef CARD_H
#define CARD_H

// Standard Library includes
#include <iostream>
#include <string>
#include <vector>

// External library includes
#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>
#include <opencv2/opencv.hpp>

// Local project includes
#include "rank.h"
#include "suit.h"

#pragma comment(lib, "Bcrypt.lib")

class Card {
private:
	boost::uuids::uuid id;
	Suit suit;
	Rank rank;
	cv::Point loco;

	// Internal functions
	void highlightRankMatch(cv::Mat rankImg, const std::vector<std::pair<cv::Mat, std::string>>& templates);
	void setRankByFileName(std::string fileName);

public:
	// Constructors
	Card();  // Default constructor
	Card(std::string filename, cv::Point loco);

	// Destructor
	~Card();

	// Setters (or mutators)
	void setRank(cv::Mat rankImg);
	void setLoco(cv::Point l);

	// Getters (or accessors)
	boost::uuids::uuid getId() const;

	int getRankNumeric() const;
	Rank getRank() const;
	std::string getRankStr() const;

	Suit getSuit() const;
	std::string getSuitStr() const;

	cv::Point getLoco() const;
};

#endif  // CARD_H
