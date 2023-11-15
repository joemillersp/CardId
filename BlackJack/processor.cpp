#include "processor.h"
#include "procHelpers.h"
#include "strategies.h"

// Default Constructor
Processor::Processor() : deckSize(312), standOn17(false), dasOffered(false) {};

bool Processor::matchLocExistsInList(const std::vector<Card>& cardsVector, const cv::Point& matchLoc) {
	for (const auto& card : cardsVector) {
		if (card.getLoco() == matchLoc) {
			return true;  // matchLoc found in the vector
		}
	}
	return false;  // matchLoc not found in the vector
}

void Processor::setPlayersImg(cv::Mat p)
{
	playersImg = p;
}

void Processor::setDealersImg(cv::Mat d)
{
	dealersImg = d;
}

void Processor::highlightTemplateMatch(cv::Mat* img, Person person, int frameNum)
{
	if (!img || img->empty())
	{
		std::cout << "Error: Invalid or empty images provided!" << std::endl;
		return;
	}

	cv::Mat clubs = cv::imread("cards/_Clubs.png", cv::IMREAD_GRAYSCALE);
	cv::Mat diamonds = cv::imread("cards/_Diamonds.png", cv::IMREAD_GRAYSCALE);
	cv::Mat hearts = cv::imread("cards/_Hearts.png", cv::IMREAD_GRAYSCALE);
	cv::Mat spades = cv::imread("cards/_Spades.png", cv::IMREAD_GRAYSCALE);

	//cv::Mat clubs90;
	//cv::rotate(clubs, clubs90, cv::ROTATE_90_CLOCKWISE);
	//cv::Mat diamonds90;
	//cv::rotate(diamonds, diamonds90, cv::ROTATE_90_CLOCKWISE);
	//cv::Mat hearts90;
	//cv::rotate(hearts, hearts90, cv::ROTATE_90_CLOCKWISE);
	//cv::Mat spades90;
	//cv::rotate(spades, spades90, cv::ROTATE_90_CLOCKWISE);

	std::vector<std::pair<cv::Mat, std::string>> templates = {
		{clubs, "Clubs"},
		{diamonds, "Diamonds"},
		{hearts, "Hearts"},
		{spades, "Spades"},
		//{clubs90, "Clubs90"},
		//{diamonds90, "Diamonds90"},
		//{hearts90, "Hearts90"},
		//{spades90, "Spades90"},
	};

	// Determine which hand we're dealing with based on the person
	std::vector<Card>& handRef = (person == Person::DEALER) ? dealersHand :
		(person == Person::PLAYER) ? playersHand : tableCards;

	for (auto& templ : templates) {
		cv::Mat* temp = &templ.first;
		std::string* fileName = &templ.second;

		// Create a copy of the original image so we can annotate displayed image
		cv::Mat pureImage = img->clone();

		// Initialization and setup
		int match_method = cv::TM_CCOEFF_NORMED;
		cv::Mat result;
		double minVal, maxVal;
		cv::Point minLoc, maxLoc;
		double threshold = .85;
		bool rankFound = false;

		cv::matchTemplate(*img, *temp, result, match_method);

		while (true) {
			cv::minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc);

			if (maxVal >= threshold) {

				cv::Point matchLoc = maxLoc;

				cv::Point adjustedTopLeft2(matchLoc.x - 15, matchLoc.y - 30);
				cv::Point adjustedBottomRight2(matchLoc.x + temp->cols - 5, matchLoc.y + temp->rows - 30);
				cv::Rect roiRect(adjustedTopLeft2, adjustedBottomRight2);
				cv::Mat rankImage = (*img)(roiRect);  // Use the original (non-annotated) image for extraction

				std::vector<Card> hand;

				if (!matchLocExistsInList(handRef, matchLoc)) {
					Card card(*fileName, matchLoc);
					card.setRank(rankImage);
					handRef.push_back(card);

					cv::rectangle(pureImage, matchLoc, cv::Point(matchLoc.x + temp->cols, matchLoc.y + temp->rows), cv::Scalar(0, 255, 0), 2, 8, 0);

					// Create precision strnig
					oss.str("");
					oss.clear();
					oss << std::fixed << std::setprecision(2) << maxVal;
					std::string matchValueStr = oss.str();

					oss.str("");
					oss.clear();
					oss << card.getRankStr() << " of " << fileName->c_str() << " (" << matchValueStr << ")";
					cv::putText(pureImage, oss.str(), cv::Point(matchLoc.x, matchLoc.y - 10), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), .5, 8, false);
				}

				// Create supression radius to avoid duplicate matches
				int suppression_radius = std::max(temp->cols, temp->rows);
				cv::rectangle(result, cv::Point(matchLoc.x - suppression_radius / 2, matchLoc.y - suppression_radius / 2), cv::Point(matchLoc.x + temp->cols + suppression_radius / 2, matchLoc.y + temp->rows + suppression_radius / 2), cv::Scalar(0), -1);
			}
			else {
				break;  // No match at or above threshold
			}
		}

		// Copy the pureImage back to the pointer img so that the caller sees the updates
		*img = pureImage.clone();
	}
}

void Processor::clearHands()
{
	dealersHand.clear();
	playersHand.clear();
}

void Processor::startShoeCount()
{
	dealersHand.clear();
	playersHand.clear();
	tableCards.clear();
}

void Processor::execute()
{
	// Initialization and setup
	Gdiplus::GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
	int frame_number = 0;
	cv::Rect roiTable, roiDealer, roiPlayer, roiBlackout;

	while (true) {
		// Find dimensions of the second monitor
		RECT secondMonitorRect{};
		EnumDisplayMonitors(NULL, NULL, MonitorEnumProc, (LPARAM)&secondMonitorRect);
		int captureWidth = secondMonitorRect.right - secondMonitorRect.left;
		int captureHeight = secondMonitorRect.bottom - secondMonitorRect.top;

		// Create a DC for the second monitor
		HDC hScreenDC = GetDC(NULL);
		HDC hMemoryDC = CreateCompatibleDC(hScreenDC);

		// Create a compatible bitmap for the second monitor size
		HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, captureWidth, captureHeight);
		HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemoryDC, hBitmap);

		// Capture the second monitor by offsetting to its top-left corner
		BitBlt(hMemoryDC, 0, 0, captureWidth, captureHeight, hScreenDC, secondMonitorRect.left, secondMonitorRect.top, SRCCOPY);


		BITMAPINFOHEADER bi = { 0 };
		bi.biSize = sizeof(BITMAPINFOHEADER);
		bi.biWidth = captureWidth;
		bi.biHeight = -captureHeight;  // negative because Mat data is top-down
		bi.biPlanes = 1;
		bi.biBitCount = 32;
		bi.biCompression = BI_RGB;

		cv::Mat table(captureHeight, captureWidth, CV_8UC4), dealer, player;;  // Create a 4-channel Mat
		GetDIBits(hMemoryDC, hBitmap, 0, captureHeight, table.data, (BITMAPINFO*)&bi, DIB_RGB_COLORS);

		// Release resources
		SelectObject(hMemoryDC, hOldBitmap);
		DeleteDC(hMemoryDC);
		DeleteObject(hBitmap);
		ReleaseDC(NULL, hScreenDC);

		// Preprocessing
		cv::cvtColor(table, table, cv::COLOR_BGRA2GRAY);

		double threshValue = 155;

		if (frame_number == 0) {
			// Allow user to select a ROI
			roiTable = cv::selectROI("Select Area of Interest", table);
			cv::destroyWindow("Select Area of Interest");  // Close the window after selection
		}

		table = table(roiTable);

		if (frame_number == 0) {
			// Allow user to select a ROI
			roiDealer = cv::selectROI("Select DEALER'S Area of Interest", table);
			cv::destroyWindow("Select DEALER'S Area of Interest");  // Close the window after selection

			roiPlayer = cv::selectROI("Select PLAYER'S Area of Interest", table);
			cv::destroyWindow("Select PLAYER'S Area of Interest");  // Close the window after selection

			// This is for the portion that displays the players hand redundantly above the dealers box
			roiBlackout = cv::selectROI("Select BLACKOUT Area of Interest", table);
			cv::destroyWindow("Select BLACKOUT Area of Interest");  // Close the window after selection
		}
		dealer = table(roiDealer).clone();
		player = table(roiPlayer).clone();

		table(roiBlackout).setTo(cv::Scalar(0, 0, 0));


		//IMAGE PROCESSING

		highlightTemplateMatch(&table, Person::TABLE, frame_number);
		cv::imshow("Table Screenshot", table);

		highlightTemplateMatch(&player, Person::PLAYER, frame_number);
		setPlayersImg(player);

		highlightTemplateMatch(&dealer, Person::DEALER, frame_number);
		setDealersImg(dealer);


		if (cv::waitKey(1) == 2) {
			break;
		}

		frame_number++;
	}

	cv::destroyAllWindows();
	Gdiplus::GdiplusShutdown(gdiplusToken);
}

std::string Processor::getPlayersCardsStr()
{
	oss.str("");
	oss.clear();
	oss << std::endl;
	for (const auto& card : playersHand) {
		oss << card.getRankStr() << " of " << card.getSuitStr() << " (" << boost::uuids::to_string(card.getId()).substr(0, 4) << ")"
			<< std::endl;
	}
	return oss.str();
}

std::string Processor::getDealersCardsStr()
{
	oss.str("");
	oss.clear();
	oss << std::endl;
	for (const auto& card : dealersHand) {
		oss << card.getRankStr() << " of " << card.getSuitStr() << " (" << boost::uuids::to_string(card.getId()).substr(0, 4) << ")"
			<< std::endl;
	}
	return oss.str();
}

cv::Mat Processor::getsPlayersImg() const
{
	return playersImg;
}

cv::Mat Processor::getsDealersImg() const
{
	return dealersImg;
}

std::string Processor::getActionStr() const {

	// Check if ready to analyze.
	if (dealersHand.size() < 1 || playersHand.size() < 2) {
		return "Hand is immature";
	}
	else if (dealersHand.size() > 1) {
		return "... Dealers turn ...";
	}

	DealerPosition dealerPosition = getDealerPosition(dealersHand[0]);
	PlayerPosition playerPosition = getPlayerPosition(playersHand, dasOffered);

	if (playerPosition == PlayerPosition::ERR) { return "PLAYER ERROR"; }
	else if (playerPosition == PlayerPosition::BUST) { return "BUST"; }
	else if (dealerPosition == DealerPosition::ERR) { return "DEALER ERROR"; }

	std::string actionStr = basicStrategyChart[static_cast<int>(playerPosition)][static_cast<int>(dealerPosition)];
	std::string halvesActionStr = standOn17 ? s17StrategyChart[static_cast<int>(playerPosition)][static_cast<int>(dealerPosition)]
		: h17StrategyChart[static_cast<int>(playerPosition)][static_cast<int>(dealerPosition)];

	// Temporary, just easy to see output
	return actionStr + "  -----  " + halvesActionStr;
}

std::string Processor::getHandTotalDisplay(const Person person)
{
	std::vector<Card>& hand = (person == Person::DEALER) ? dealersHand : playersHand;

	int softTotal = 0;  // Total counting Aces as 11
	int hardTotal = 0;  // Total counting Aces as 1
	int aceCount = 0;   // Number of Aces in hand

	for (const auto& card : hand) {
		Rank rank = card.getRank();
		if (rank == Rank::ACE) {
			aceCount++;
			softTotal += 11;  // Count each Ace as 11 for soft total
			hardTotal += 1;   // Count each Ace as 1 for hard total
		}
		else {
			// No need to add 1 anymore since enum values start at 1 for ACE
			int cardValue = (rank >= Rank::TEN) ? 10 : static_cast<int>(rank);
			softTotal += cardValue;
			hardTotal += cardValue;
		}
	}

	// If there are no Aces, or if counting Aces as 11 would bust, return hard total
	if (aceCount == 0 || softTotal > 21) {
		return std::to_string(hardTotal);
	}
	else {
		// If counting Aces as 11 doesn't bust, return soft total and hard total
		return std::to_string(hardTotal) + "/" + std::to_string(softTotal);
	}
}

std::string Processor::getCountData()
{
	if (tableCards.size() > 0) {
		oss.str("");
		oss.clear();
		double percentage = (static_cast<double>(tableCards.size()) / 312) * 100;
		oss << tableCards.size() << " / 312 ( " << percentage << "%)";
		return oss.str();
	}
	else {
		return "No cards read yet";
	}
}

double Processor::getHalvesCount()
{
	double result = 0;
	for (Card& card : tableCards) {
		switch (card.getRank()) {

			// Positives
		case Rank::TWO:  result += 0.5; break;
		case Rank::THREE:  result += 1.0; break;
		case Rank::FOUR:  result += 1.0; break;
		case Rank::FIVE:  result += 1.5; break;
		case Rank::SIX:  result += 1; break;
		case Rank::SEVEN:  result += 0.5; break;

			// Neutral 8
		case Rank::EIGHT:  result += 0.0; break;

			// Negatives
		case Rank::NINE:  result -= 0.5; break;
		case Rank::TEN:  result -= 1; break;
		case Rank::JACK:  result -= 1; break;
		case Rank::QUEEN:  result -= 1; break;
		case Rank::KING:  result -= 1; break;
		case Rank::ACE:  result -= 1; break;
		}
	}
	return result;
}

std::string Processor::getHalvesCountStr()
{
	double halvesCount = getHalvesCount();
	return std::to_string(halvesCount);
}

std::string Processor::getHalvesTrueCountStr() {
	double decksRemaining = (312.0 - tableCards.size()) / 52.0;
	return std::to_string(getHalvesCount() / decksRemaining);
}

std::string Processor::getOverallCardsStr()
{
	oss.str("");
	oss.clear();
	std::string name = std::string();
	for (Card& card : tableCards) {
		name = generateCardShortHandName(card);
		oss << name << ", ";
	}

	return oss.str();
}

void Processor::saveDas(int i)
{
	std::cout << i << std::endl;
}
