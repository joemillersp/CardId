#include "card.h"


// Default constructor
Card::Card() : id(boost::uuids::random_generator()()), suit(Suit::UNKNOWN), rank(Rank::UNKNOWN) {}

// Initializing on recognition constructor
Card::Card(std::string filename, cv::Point loco) : suit(Suit::UNKNOWN), rank(Rank::UNKNOWN), loco(loco) {
	id = (boost::uuids::random_generator()());

	if (filename == "Hearts") { suit = Suit::Hearts; }
	else if (filename == "Diamonds") { suit = Suit::Diamonds; }
	else if (filename == "Clubs") { suit = Suit::Clubs; }
	else if (filename == "Spades") { suit = Suit::Spades; }
	else { std::cout << "Suit not found!" << std::endl; }
}

// Destructor
Card::~Card() {
	// Cleanup code if needed (this example does not require any cleanup)
}

void Card::setRank(cv::Mat rankImg)
{
	std::vector<std::pair<cv::Mat, std::string>> templates;

	if (suit == Suit::Diamonds || suit == Suit::Hearts) {
		templates = {
			{cv::imread("cards/red_a.png", cv::IMREAD_GRAYSCALE), "A"},
			{cv::imread("cards/red_2.png", cv::IMREAD_GRAYSCALE), "2"},
			{cv::imread("cards/red_3.png", cv::IMREAD_GRAYSCALE), "3"},
			{cv::imread("cards/red_4.png", cv::IMREAD_GRAYSCALE), "4"},
			{cv::imread("cards/red_5.png", cv::IMREAD_GRAYSCALE), "5"},
			{cv::imread("cards/red_6.png", cv::IMREAD_GRAYSCALE), "6"},
			{cv::imread("cards/red_7.png", cv::IMREAD_GRAYSCALE), "7"},
			{cv::imread("cards/red_8.png", cv::IMREAD_GRAYSCALE), "8"},
			{cv::imread("cards/red_9.png", cv::IMREAD_GRAYSCALE), "9"},
			{cv::imread("cards/red_10.png", cv::IMREAD_GRAYSCALE), "10"},
			{cv::imread("cards/red_j.png", cv::IMREAD_GRAYSCALE), "J"},
			{cv::imread("cards/red_q.png", cv::IMREAD_GRAYSCALE), "Q"},
			{cv::imread("cards/red_k.png", cv::IMREAD_GRAYSCALE), "K"},
		};
	}
	else {
		templates = {
			{cv::imread("cards/black_a.png", cv::IMREAD_GRAYSCALE), "A"},
			{cv::imread("cards/black_2.png", cv::IMREAD_GRAYSCALE), "2"},
			{cv::imread("cards/black_3.png", cv::IMREAD_GRAYSCALE), "3"},
			{cv::imread("cards/black_4.png", cv::IMREAD_GRAYSCALE), "4"},
			{cv::imread("cards/black_5.png", cv::IMREAD_GRAYSCALE), "5"},
			{cv::imread("cards/black_6.png", cv::IMREAD_GRAYSCALE), "6"},
			{cv::imread("cards/black_7.png", cv::IMREAD_GRAYSCALE), "7"},
			{cv::imread("cards/black_8.png", cv::IMREAD_GRAYSCALE), "8"},
			{cv::imread("cards/black_9.png", cv::IMREAD_GRAYSCALE), "9"},
			{cv::imread("cards/black_10.png", cv::IMREAD_GRAYSCALE), "10"},
			{cv::imread("cards/black_j.png", cv::IMREAD_GRAYSCALE), "J"},
			{cv::imread("cards/black_q.png", cv::IMREAD_GRAYSCALE), "Q"},
			{cv::imread("cards/black_k.png", cv::IMREAD_GRAYSCALE), "K"},
		};
	}

	highlightRankMatch(rankImg, templates);
}

void Card::setLoco(cv::Point l)
{
	loco = l;
}

// Getters
boost::uuids::uuid Card::getId() const {
	return id;
}

Rank Card::getRank() const
{
	return rank;
}

std::string Card::getRankStr() const
{
	if (rank == Rank::ACE) { return "Ace"; }
	else if (rank == Rank::TWO) { return "Two"; }
	else if (rank == Rank::THREE) { return "Three"; }
	else if (rank == Rank::FOUR) { return "Four"; }
	else if (rank == Rank::FIVE) { return "Five"; }
	else if (rank == Rank::SIX) { return "Six"; }
	else if (rank == Rank::SEVEN) { return "Seven"; }
	else if (rank == Rank::EIGHT) { return "Eight"; }
	else if (rank == Rank::NINE) { return "Nine"; }
	else if (rank == Rank::TEN) { return "Ten"; }
	else if (rank == Rank::JACK) { return "Jack"; }
	else if (rank == Rank::QUEEN) { return "Queen"; }
	else if (rank == Rank::KING) { return "King"; }
	else { return "UNKNOWN"; }
}

Suit Card::getSuit() const
{
	return suit;
}

std::string Card::getSuitStr() const
{
	if (suit == Suit::Spades) { return "Spades"; }
	else if (suit == Suit::Diamonds) { return "Diamonds"; }
	else if (suit == Suit::Clubs) { return "Clubs"; }
	else if (suit == Suit::Hearts) { return "Hearts"; }
	else { return "UNKNOWN"; }
}

cv::Point Card::getLoco() const
{
	return loco;
}

void Card::highlightRankMatch(cv::Mat rankImg, const std::vector<std::pair<cv::Mat, std::string>>& templates)
{
	double maxValAll = 0; // Variable to store the max value among all templates
	std::string bestMatchTemplateName; // Variable to store the name of the best match template

	// Iterate through the templates
	for (const auto& templatePair : templates) {
		cv::Mat result;
		cv::matchTemplate(rankImg, templatePair.first, result, cv::TM_CCOEFF_NORMED);

		double minVal, maxVal;
		cv::Point minLoc, maxLoc;
		cv::minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc);

		// Check if the maximum value from the match exceeds the best found so far
		if (maxVal > maxValAll) {
			maxValAll = maxVal; // Update the best max value
			bestMatchTemplateName = templatePair.second; // Update the best match template name
		}
	}

	// Now we have the best match, we can print it out and set the rank
	if (maxValAll > 0.6) { // Only accept matches above the threshold
		std::cout << "Best matched with precision: " << maxValAll << " to template: " << bestMatchTemplateName << std::endl;
		setRankByFileName(bestMatchTemplateName);
	}
	else {
		std::cout << "No match found with precision above the threshold." << std::endl;
	}
}

void Card::setRankByFileName(std::string fileName)
{
	if (fileName == "A") { rank = Rank::ACE; }
	else if (fileName == "2") { rank = Rank::TWO; }
	else if (fileName == "3") { rank = Rank::THREE; }
	else if (fileName == "4") { rank = Rank::FOUR; }
	else if (fileName == "5") { rank = Rank::FIVE; }
	else if (fileName == "6") { rank = Rank::SIX; }
	else if (fileName == "7") { rank = Rank::SEVEN; }
	else if (fileName == "8") { rank = Rank::EIGHT; }
	else if (fileName == "9") { rank = Rank::NINE; }
	else if (fileName == "10") { rank = Rank::TEN; }
	else if (fileName == "J") { rank = Rank::JACK; }
	else if (fileName == "Q") { rank = Rank::QUEEN; }
	else if (fileName == "K") { rank = Rank::KING; }

	else { std::cout << "Suit not found!" << std::endl; }
}