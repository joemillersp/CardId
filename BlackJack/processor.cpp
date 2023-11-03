#include "processor.h"


// Default Constructor
Processor::Processor() {}

QImage matToQImage(const cv::Mat& mat) {
	switch (mat.type()) {
		// 8-bit, 4 channel
	case CV_8UC4: {
		QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_ARGB32);
		return image.copy(); // Necessary to prevent using invalid memory
	}
				// 8-bit, 3 channel
	case CV_8UC3: {
		QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
		return image.rgbSwapped();
	}
				// 8-bit, 1 channel
	case CV_8UC1: {
		static QVector<QRgb> sColorTable;
		// only create our color table once
		if (sColorTable.isEmpty()) {
			for (int i = 0; i < 256; ++i)
				sColorTable.push_back(qRgb(i, i, i));
		}
		QImage image(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Indexed8);
		image.setColorTable(sColorTable);
		return image;
	}
	default:
		throw std::logic_error("matToQImage() - cv::Mat image type not handled in switch:");
	}
}


void Processor::printCardsOnTable() {
	cout << "Dealers Hand" << dealersHand.size() << endl;
	cout << "Players Hand" << playersHand.size() << endl << endl;

	//for (const auto& card : cardsOnTable) {
	//	std::cout << "UUID: " << boost::uuids::to_string(card.getId())
	//		<< ", Point: (" << card.getLoco().x << ", " << card.getLoco().y << ")" << std::endl;
	//}
}

bool Processor::matchLocExistsInList(const std::list<Card>& cardsList, const cv::Point& matchLoc) {
	for (const auto& card : cardsList) {
		if (card.getLoco() == matchLoc) {
			return true;  // matchLoc found in the list
		}
	}
	return false;  // matchLoc not found in the list
}

void Processor::highlightTemplateMatch(cv::Mat* img, Person person)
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
				std::cout << "New match found for: " << card.getRank() << " of " << card.getSuit() << " with ID of: " << boost::uuids::to_string(card.getId()) << endl << endl;
				(person == Person::DEALER ? dealersHand : playersHand).push_back(card);

				cv::rectangle(pureImage, matchLoc, cv::Point(matchLoc.x + temp->cols, matchLoc.y + temp->rows), cv::Scalar(0, 255, 0), 2, 8, 0);

				// Create precision strnig
				oss.str("");
				oss.clear();
				oss << std::fixed << std::setprecision(2) << maxVal;
				string matchValueStr = oss.str();

				oss.str("");
				oss.clear();
				oss << card.getRank() << " of " << fileName->c_str() << " (" << matchValueStr << ")";
				cv::putText(pureImage, oss.str(), cv::Point(matchLoc.x, matchLoc.y - 10), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), .5, 8, false);
			}

			// Create supression radius to avoid duplicate matches
			int suppression_radius = std::max(temp->cols, temp->rows);
			cv::rectangle(result, cv::Point(matchLoc.x - suppression_radius / 2, matchLoc.y - suppression_radius / 2), cv::Point(matchLoc.x + temp->cols + suppression_radius / 2, matchLoc.y + temp->rows + suppression_radius / 2), cv::Scalar(0), -1);

			// Show supression region
			cv::rectangle(pureImage, cv::Point(matchLoc.x - suppression_radius / 2, matchLoc.y - suppression_radius / 2), cv::Point(matchLoc.x + temp->cols + suppression_radius / 2, matchLoc.y + temp->rows + suppression_radius / 2), cv::Scalar(0, 255, 0), 2);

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

		// Capture the left 50% of the table screenshot
		HDC hScreenDC = GetDC(NULL);
		HDC hMemoryDC = CreateCompatibleDC(hScreenDC);
		int captureWidth = GetSystemMetrics(SM_CXSCREEN) / 2;  // Capture only left 50%
		int captureHeight = GetSystemMetrics(SM_CYSCREEN);  // Capture only left 50%


		HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, captureWidth, captureHeight);
		HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemoryDC, hBitmap);
		BitBlt(hMemoryDC, 0, 0, captureWidth, captureHeight, hScreenDC, 0, 0, SRCCOPY);

		BITMAPINFOHEADER bi = { 0 };
		bi.biSize = sizeof(BITMAPINFOHEADER);
		bi.biWidth = captureWidth;
		bi.biHeight = -captureHeight;  // negative because Mat data is top-down
		bi.biPlanes = 1;
		bi.biBitCount = 32;
		bi.biCompression = BI_RGB;

		cv::Mat table(captureHeight, captureWidth, CV_8UC4), dealer, player;;  // Create a 4-channel Mat
		GetDIBits(hMemoryDC, hBitmap, 0, captureHeight, table.data, (BITMAPINFO*)&bi, DIB_RGB_COLORS);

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

		*/
		//highlightTemplateMatch(&table);
		//cv::imshow("Table Screenshot", table);

		highlightTemplateMatch(&player, Person::PLAYER);
		cv::imshow("Player Screenshot", player);

		highlightTemplateMatch(&dealer, Person::DEALER);
		cv::imshow("Dealer Screenshot", dealer);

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
		oss << card.getRank() << " of " << card.getSuit() << " (" << boost::uuids::to_string(card.getId()).substr(0, 4) << ")"
			<< std::endl;
	}
	return oss.str();
}

std::string Processor::getDealersCardsStr()
{
	std::ostringstream oss;
	oss << endl;
	for (const auto& card : dealersHand) {
		oss << card.getRank() << " of " << card.getSuit() << " (" << boost::uuids::to_string(card.getId()).substr(0, 4) << ")"
			<< std::endl;
	}
	return oss.str();
}
