#include "processor.h"


// Default Constructor
Processor::Processor() {};

void Processor::printCardsOnTable() {
	std::cout << "Dealers Hand" << dealersHand.size() << std::endl;
	std::cout << "Players Hand" << playersHand.size() << std::endl << std::endl;

	//for (const auto& card : cardsOnTable) {
	//	std::cout << "UUID: " << boost::uuids::to_string(card.getId())
	//		<< ", Point: (" << card.getLoco().x << ", " << card.getLoco().y << ")" << std::endl;
	//}
}

int Processor::getSoftTotalExcludingAces() const {
	int totalExcludingAces = 0;
	int aceCount = 0;

	// First, add up the total of the non-Ace cards and count the Aces.
	for (const Card& card : playersHand) {
		Rank rank = card.getRank();
		if (rank == Rank::ACE) {
			aceCount++; // Count the number of Aces
		}
		else {
			totalExcludingAces += (rank >= Rank::TEN) ? 10 : static_cast<int>(rank);
		}
	}

	// Now check if including an Ace as 11 would make the hand soft
	if (aceCount > 0 && (totalExcludingAces + 11 + (aceCount - 1) <= 21)) {
		// It's a soft hand because including one Ace as 11 does not bust the hand
		return totalExcludingAces;
	}
	else {
		// This error message might not be necessary since we don't have a soft hand here
		std::cerr << "Error: This is not a soft hand." << std::endl;
		return -1; // You may handle this error case as appropriate for your program
	}
}

int Processor::computePlayerHandTotal() const
{
	int total = 0;
	int aceCount = 0;

	// First, add up the total of the non-Ace cards and count the Aces.
	for (const Card& card : playersHand) {
		Rank rank = card.getRank();
		if (rank == Rank::ACE) {
			aceCount++;
		}
		else {
			// Add the value of the card to the total
			total += (rank >= Rank::TEN) ? 10 : static_cast<int>(rank);
		}
	}

	// Now, add the Aces to the total, using 11 for the first Ace if it doesn't bust the hand,
	// and 1 for the rest of the Aces.
	for (int i = 0; i < aceCount; ++i) {
		if (total + 11 > 21) {
			total += 1; // Use Ace as 1 if 11 would bust the hand
		}
		else {
			total += (i == 0) ? 11 : 1; // Use 11 for the first Ace, if possible
		}
	}

	return total;
}

bool Processor::playerHasBlackjack() const
{
	if (playersHand.size() == 2) {
		Rank firstCardRank = playersHand[0].getRank();
		Rank secondCardRank = playersHand[1].getRank();

		return ((firstCardRank == Rank::ACE && isTenValueCard(secondCardRank)) ||
			(secondCardRank == Rank::ACE && isTenValueCard(firstCardRank)));
	}
	return false;
}

// Callback function to enumerate monitors
BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdcMonitor, LPRECT lprcMonitor, LPARAM dwData) {
	MONITORINFOEX mi;
	mi.cbSize = sizeof(MONITORINFOEX);
	GetMonitorInfo(hMonitor, &mi);

	// Check if this is the primary monitor
	if (!(mi.dwFlags & MONITORINFOF_PRIMARY)) {
		// We use the rectangle of the monitor (left, top, right, bottom)
		// Copy the monitor rect to our passed-in LPARAM (which we know is a pointer to RECT)
		CopyRect((LPRECT)dwData, lprcMonitor);
		return FALSE;  // Stop enumeration after second monitor is found
	}

	return TRUE;
}

bool Processor::matchLocExistsInList(const std::vector<Card>& cardsVector, const cv::Point& matchLoc) {
	for (const auto& card : cardsVector) {
		if (card.getLoco() == matchLoc) {
			return true;  // matchLoc found in the vector
		}
	}
	return false;  // matchLoc not found in the vector
}

bool Processor::isTenValueCard(const Rank& rank) const
{
	return rank == Rank::TEN || rank == Rank::JACK || rank == Rank::QUEEN || rank == Rank::KING;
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
					std::cout << "FILENAME of new card: " << *fileName << std::endl;
					Card card(*fileName, matchLoc);
					card.setRank(rankImage);
					std::cout << "New match found for: " << card.getRankStr() << " of " << card.getSuitStr()
						<< " with ID of: " << boost::uuids::to_string(card.getId()) << std::endl << std::endl;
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

void Processor::stopProcess()
{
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


		// Annotating frame number onto the frame
		std::string frame_num_str = "Frame: " + std::to_string(frame_number);
		//cv::putText(table, frame_num_str, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2);

		// Preprocessing
		cv::cvtColor(table, table, cv::COLOR_BGRA2GRAY);
		//GaussianBlur(table, table, Size(5, 5), 0);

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

		/*
		* Temporary solution to getting full count while also being able to clear cards, just collect everything for table (except black out zone)
		*/
		// Black out regions on the table to avoid counting multiples
		//table(roiDealer).setTo(cv::Scalar(0, 0, 0));
		//table(roiPlayer).setTo(cv::Scalar(0, 0, 0));
		table(roiBlackout).setTo(cv::Scalar(0, 0, 0));


		//IMAGE PROCESSING

		highlightTemplateMatch(&table, Person::TABLE, frame_number);
		cv::imshow("Table Screenshot", table);

		highlightTemplateMatch(&player, Person::PLAYER, frame_number);
		//cv::imshow("Player Screenshot", player);
		setPlayersImg(player);

		highlightTemplateMatch(&dealer, Person::DEALER, frame_number);
		//cv::imshow("Dealer Screenshot", dealer);
		setDealersImg(dealer);

		//printCardsOnTable();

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

	Rank dealerUpCard = dealersHand[0].getRank();

	if (playerHasBlackjack()) {
		return "BLACKJACK";
	}

	int playerTotal = computePlayerHandTotal();

	// Surrender if applicable
	if (playerTotal == 16 && (dealerUpCard == Rank::NINE && isTenValueCard(dealerUpCard) || dealerUpCard == Rank::ACE)) {
		return "SURRENDER (Hit if cannot)";
	}
	if (playerTotal == 15 && isTenValueCard(dealerUpCard)) {
		return "SURRENDER (Hit if cannot)";
	}

	// Check if splitting is an option (both cards are the same rank).
	if (playersHand.size() == 2 && playersHand[0].getRank() == playersHand[1].getRank()) {
		Rank rank = playersHand[0].getRank();

		// Always split aces and eights
		if (rank == Rank::ACE || rank == Rank::EIGHT) {
			return "SPLIT";
		}

		// Never split tens

		// A pair of 9’s splits against dealer 2 through 9, except for 7; otherwise, stand
		if (rank == Rank::NINE && dealerUpCard != Rank::SEVEN && dealerUpCard >= Rank::TWO && dealerUpCard <= Rank::NINE) {
			return "SPLIT";
		}

		// A pair of 7’s splits against dealer 2 through 7; otherwise, hit
		if (rank == Rank::SEVEN && dealerUpCard >= Rank::TWO && dealerUpCard <= Rank::SEVEN) {
			return "SPLIT";
		}

		// A pair of 6’s splits against dealer 2 through 6; otherwise, hit
		if (rank == Rank::SIX && dealerUpCard >= Rank::TWO && dealerUpCard <= Rank::SIX) {
			return "SPLIT";
		}

		// A pair of 5’s doubles against dealer 2 through 9; otherwise, hit

		// A pair of 4’s splits against dealer 5 and 6; otherwise, hit
		if (rank == Rank::FOUR && (dealerUpCard == Rank::FIVE || dealerUpCard == Rank::SIX)) {
			return "SPLIT only if 'DAS' is offered (hit otherwise)";
		}

		// A pair of 3’s splits against dealer 2 through 7; otherwise, hit
		if (rank == Rank::THREE) {
			if (dealerUpCard >= Rank::FOUR && dealerUpCard <= Rank::SEVEN) {
				return "SPLIT";
			}
			else if (dealerUpCard == Rank::TWO || dealerUpCard == Rank::THREE) {
				return "SPLIT only if 'DAS' is offered (hit otherwise)";
			}
		}

		// A pair of 2’s splits against dealer 2 through 7; otherwise, hit
		if (rank == Rank::TWO) {
			if (dealerUpCard >= Rank::FOUR && dealerUpCard <= Rank::SEVEN) {
				return "SPLIT";
			}
			else if (dealerUpCard == Rank::TWO || dealerUpCard == Rank::THREE) {
				return "SPLIT only if 'DAS' is offered (hit otherwise)";
			}
		}
	}

	// Soft hands 
	if (isSoftPlayerHand()) {
		int softTotalExcludingAces = getSoftTotalExcludingAces();

		// Soft 13 (A,2) && Soft 14 (A,3) doubles against dealer 5 through 6, otherwise hit.
		if (softTotalExcludingAces == 2 || softTotalExcludingAces == 3) {
			if (dealerUpCard == Rank::FIVE || dealerUpCard == Rank::SIX) { return "DOUBLE IF ALLOWED, OTHERWISE HIT"; }
			else { return "HIT"; }
		}

		// Soft 15 (A,4) & Soft 16 (A,5) doubles against dealer 4 through 6, otherwise hit.
		if (softTotalExcludingAces == 4 || softTotalExcludingAces == 5) {
			if (dealerUpCard >= Rank::FOUR && dealerUpCard <= Rank::SIX) { return "DOUBLE IF ALLOWED, OTHERWISE HIT"; }
			else { return "HIT"; }
		}

		// Soft 17 (A,6) doubles against dealer 3 through 6, otherwise hit.
		if (softTotalExcludingAces == 6) {
			if (dealerUpCard >= Rank::THREE && dealerUpCard <= Rank::SIX) { return "DOUBLE IF ALLOWED, OTHERWISE HIT"; }
			else { return "HIT"; }
		}

		// Soft 18 (A,7) doubles against dealer 2 through 6, and hits against 9 through Ace, otherwise stand.
		if (softTotalExcludingAces == 7) {

			if (dealerUpCard >= Rank::TWO && dealerUpCard <= Rank::SIX) { return "DOUBLE IF ALLOWED, OTHERWISE STAND"; }
			else if (dealerUpCard == Rank::SEVEN || dealerUpCard == Rank::EIGHT) { return "STAND"; }
			else { return "HIT"; }
		}

		// Soft 19 (A,8) doubles against dealer 6, otherwise stand.
		if (softTotalExcludingAces == 8) {

			if (dealerUpCard == Rank::SIX) { return "DOUBLE IF ALLOWED, OTHERWISE STAND"; }
			else { return "STAND"; }
		}

		// Soft 20 (A,9) always stands.
		if (softTotalExcludingAces == 9) {
			return "STAND";
		}
	}

	// Hard hands
	if (!isSoftPlayerHand()) // This 'if' is absolutely not necessary, just trying to compartmentalize
	{
		//  17 and up always stands.
		if (playerTotal >= 17) {
			return "STAND";
		}

		//  16, 14, 15 and 16 stands against dealer 2 through 6, otherwise hit.
		if (playerTotal == 13 || playerTotal == 14 || playerTotal == 15 || playerTotal == 16) {
			if (dealerUpCard <= Rank::SIX) { return "STAND"; }
			else { "HIT"; }
		}

		//  12 stands against dealer 4 through 6, otherwise hit.
		if (playerTotal == 12) {
			if (dealerUpCard >= Rank::FOUR && dealerUpCard <= Rank::SIX) { return "STAND"; }
			else { return "HIT"; }
		}

		//  11 always doubles.
		if (playerTotal == 11) {
			return "DOUBLE IF ALLOWED, OTHERWISE HIT";
		}

		//  10 doubles against dealer 2 through 9 otherwise hit.
		if (playerTotal == 10) {
			if (dealerUpCard <= Rank::NINE) { return "DOUBLE IF ALLOWED, OTHERWISE HIT"; }
			else { return "HIT"; }
		}

		//  9 doubles against dealer 3 through 6 otherwise hit.
		if (playerTotal == 9) {
			if (dealerUpCard >= Rank::THREE && dealerUpCard <= Rank::SIX) { return "DOUBLE IF ALLOWED, OTHERWISE HIT"; }
			else { return "HIT"; }
		}

		//  8 always hits.
		if (playerTotal <= 8) { return "HIT"; }
	}

	return "DECISION NOT IMPLEMENTED YET";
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

std::string Processor::generateCardShortHandName(const Card& card) {
	std::string rank;
	std::string suit;

	switch (card.getRank()) {
	case Rank::ACE:  rank = "A-"; break;
	case Rank::JACK: rank = "J-"; break;
	case Rank::QUEEN: rank = "Q-"; break;
	case Rank::KING: rank = "K-"; break;
	default: rank = std::to_string(static_cast<int>(card.getRank())) + "-";
	}

	switch (card.getSuit()) {
	case Suit::Hearts:   suit = "Hearts"; break;
	case Suit::Diamonds: suit = "Diamonds"; break;
	case Suit::Clubs:    suit = "Clubs"; break;
	case Suit::Spades:   suit = "Spades"; break;
	}

	return rank + suit;
}


bool Processor::isSoftPlayerHand() const {
	int sum = 0;
	bool hasAce = false;
	for (const auto& card : playersHand) {
		Rank rank = card.getRank();
		if (rank == Rank::ACE) {
			hasAce = true; // Found an Ace
			sum += 11; // Optimistically count Ace as 11
		}
		else {
			// Add the value of the card to the sum
			sum += (rank >= Rank::TEN) ? 10 : static_cast<int>(rank);
		}
	}
	// If the total is over 21 and there's an Ace in the hand, count the Ace as 1 instead
	if (sum > 21 && hasAce) {
		sum -= 10; // Adjusting Ace value from 11 to 1
	}
	// A soft hand contains an Ace counted as 11 without busting
	return hasAce && sum <= 21;
}