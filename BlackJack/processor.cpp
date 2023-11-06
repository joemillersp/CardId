#include "processor.h"


// Default Constructor
Processor::Processor() {}

void Processor::printCardsOnTable() {
	cout << "Dealers Hand" << dealersHand.size() << endl;
	cout << "Players Hand" << playersHand.size() << endl << endl;

	//for (const auto& card : cardsOnTable) {
	//	std::cout << "UUID: " << boost::uuids::to_string(card.getId())
	//		<< ", Point: (" << card.getLoco().x << ", " << card.getLoco().y << ")" << std::endl;
	//}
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

void Processor::setPlayersImg(Mat p)
{
	playersImg = p;
}

void Processor::setDealersImg(Mat d)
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

	std::vector<std::pair<cv::Mat, std::string>> templates = {
{cv::imread("cards/_Clubs.png", cv::IMREAD_GRAYSCALE), "Clubs"},
{cv::imread("cards/_Diamonds.png", cv::IMREAD_GRAYSCALE), "Diamonds"},
{cv::imread("cards/_Hearts.png", cv::IMREAD_GRAYSCALE), "Hearts"},
{cv::imread("cards/_Spades.png", cv::IMREAD_GRAYSCALE), "Spades"},
	};

	for (auto& templ : templates) {

		Mat* temp = &templ.first;
		string* fileName = &templ.second;

		// Create a copy of the original image so we can annotate displayed image
		cv::Mat pureImage = img->clone();

		// Initialization and setup
		int match_method = cv::TM_CCOEFF_NORMED;
		cv::Mat result;
		double minVal, maxVal;
		cv::Point minLoc, maxLoc;
		double threshold = .85;
		std::ostringstream oss;


		cv::matchTemplate(*img, *temp, result, match_method);


		while (true) {
			cv::minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc);

			if (maxVal < threshold) {
				break;
			}

			cv::Point matchLoc = maxLoc;

			cv::Point adjustedTopLeft2(matchLoc.x - 15, matchLoc.y - 30);
			cv::Point adjustedBottomRight2(matchLoc.x + temp->cols - 5, matchLoc.y + temp->rows - 30);
			cv::Rect roiRect(adjustedTopLeft2, adjustedBottomRight2);
			cv::Mat rankImage = (*img)(roiRect);  // Use the original (non-annotated) image for extraction

			if (!matchLocExistsInList((person == Person::DEALER ? dealersHand : playersHand), matchLoc)) {
				Card card(*fileName, matchLoc);
				card.setRank(rankImage);
				std::cout << "New match found for: " << card.getRankStr() << " of " << card.getSuitStr() << " with ID of: " << boost::uuids::to_string(card.getId()) << endl << endl;
				(person == Person::DEALER ? dealersHand : playersHand).push_back(card);

				if (person == Person::DEALER) {
					imwrite("data/__img_" + to_string(frameNum) + ".png", pureImage);
				}

				cv::rectangle(pureImage, matchLoc, cv::Point(matchLoc.x + temp->cols, matchLoc.y + temp->rows), cv::Scalar(0, 255, 0), 2, 8, 0);

				// Create precision strnig
				oss.str("");
				oss.clear();
				oss << std::fixed << std::setprecision(2) << maxVal;
				string matchValueStr = oss.str();

				oss.str("");
				oss.clear();
				oss << card.getRankStr() << " of " << fileName->c_str() << " (" << matchValueStr << ")";
				cv::putText(pureImage, oss.str(), cv::Point(matchLoc.x, matchLoc.y - 10), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), .5, 8, false);
			}

			// Create supression radius to avoid duplicate matches
			int suppression_radius = std::max(temp->cols, temp->rows);
			cv::rectangle(result, cv::Point(matchLoc.x - suppression_radius / 2, matchLoc.y - suppression_radius / 2), cv::Point(matchLoc.x + temp->cols + suppression_radius / 2, matchLoc.y + temp->rows + suppression_radius / 2), cv::Scalar(0), -1);
		}

		// Copy the pureImage back to the pointer img so that the caller sees the updates
		*img = pureImage.clone();
	}
}

void Processor::clearCards()
{
	dealersHand.clear();
	playersHand.clear();
}

void Processor::captureAndDisplayTable()
{
	// Initialization and setup
	Gdiplus::GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
	int frame_number = 0;
	cv::Rect roiTable, roiDealer, roiPlayer, roiBlackout;
	std::ostringstream oss;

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
		cv::putText(table, frame_num_str, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2);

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
				//roiBlackout = cv::selectROI("Select BLACKOUT Area of Interest", table);
				//cv::destroyWindow("Select BLACKOUT Area of Interest");  // Close the window after selection
		}
		dealer = table(roiDealer);
		player = table(roiPlayer);


		// Black out regions on the table to avoid counting multiples
		//table(roiDealer).setTo(cv::Scalar(0, 0, 0));
		//table(roiPlayer).setTo(cv::Scalar(0, 0, 0));
		//table(roiBlackout).setTo(cv::Scalar(0, 0, 0));

		//oss.str("");  // Clear the contents
		//oss.clear();  // Clear any error flags
		//oss << "data/img_" << frame_number << ".png";
		//imwrite(oss.str(), table);

		//IMAGE PROCESSING


		/*
		* Very important portion when integrating counting logic but not needed while implementing basic strategy recs.
		*
		*
		//highlightTemplateMatch(&table);
		//cv::imshow("Table Screenshot", table);
		*/

		highlightTemplateMatch(&player, Person::PLAYER, frame_number);
		cv::imshow("Player Screenshot", player);
		setPlayersImg(player);

		highlightTemplateMatch(&dealer, Person::DEALER, frame_number);
		cv::imshow("Dealer Screenshot", dealer);
		setDealersImg(dealer);

		printCardsOnTable();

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
	std::ostringstream oss;
	oss << endl;
	for (const auto& card : playersHand) {
		oss << card.getRankStr() << " of " << card.getSuitStr() << " (" << boost::uuids::to_string(card.getId()).substr(0, 4) << ")"
			<< std::endl;
	}
	return oss.str();
}

std::string Processor::getDealersCardsStr()
{
	std::ostringstream oss;
	oss << endl;
	for (const auto& card : dealersHand) {
		oss << card.getRankStr() << " of " << card.getSuitStr() << " (" << boost::uuids::to_string(card.getId()).substr(0, 4) << ")"
			<< std::endl;
	}
	return oss.str();
}

Mat Processor::getsPlayersImg() const
{
	return playersImg;
}

Mat Processor::getsDealersImg() const
{
	return dealersImg;
}

std::string Processor::getActionStr() const
{
	// Starting with just basic strategy:

	/*
	* Check if enough cards are down to begin decision making
	*/
	if (dealersHand.size() < 1 || playersHand.size() < 2) {
		return "Hand is immature";
	}

	/*
	* Check if spliting is an option
	*/
	if (playersHand.size() == 2 && playersHand[0].getRank() == playersHand[0].getRank()) {

		// Always split aces and 8s
		if (playersHand[0].getRank() == Rank::ACE || playersHand[0].getRank() == Rank::EIGHT) {
			return "SPLIT";
		}

		/*
		* A pair of 9’s splits against dealer 2 through 9, except for 7, otherwise stand.
		*/
		if (playersHand[0].getRank() == Rank::NINE /*&& dealer's card is 2->9 except 7*/) {
			return "SPLIT";
		}

		/*
		* A pair of 7’s splits against dealer 2 through 7, otherwise hit.
		*/
		if (playersHand[0].getRank() == Rank::SEVEN) {
			return "SPLIT";
		}

		/*
		* A pair of 6’s splits against dealer 2 through 6, otherwise hit.
		*/

		/*
		* A pair of 5’s doubles against dealer 2 through 9, otherwise hit.
		*/
		// double 5s should just be treated as a hard 10, defer

		/*
		* A pair of 4’s splits against dealer 5 and 6, otherwise hit.
		*/

		/*
		* A pair of 3’s splits against dealer 2 through 7, otherwise hit.
		*/

		/*
		* A pair of 2’s splits against dealer 2 through 7, otherwise hit.
		*/
	}


	return string();
}
