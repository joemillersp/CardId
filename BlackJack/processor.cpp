#include "processor.h"

std::map<boost::uuids::uuid, cv::Point> cardsOnTable;

bool matchLocExistsInValues(const std::map<boost::uuids::uuid, cv::Point>& cardsOnTable, const cv::Point& matchLoc) {
	for (const auto& pair : cardsOnTable) {
		if (pair.second == matchLoc) {
			return true;  // matchLoc found in the values of the map
		}
	}
	return false;  // matchLoc not found in the values
}

void highlightTemplateMatch(cv::Mat* img, cv::Mat* templ, string* fileName)
{
	if (!img || !templ || img->empty() || templ->empty())
	{
		std::cout << "Error: Invalid or empty images provided!" << std::endl;
		return;
	}

	// Create a copy of the original image for annotations
	cv::Mat annotatedImage = img->clone();

	cv::Mat result;
	int match_method = cv::TM_CCOEFF_NORMED;

	cv::matchTemplate(*img, *templ, result, match_method);

	double minVal, maxVal;
	cv::Point minLoc, maxLoc;

	double threshold = .85;

	std::ostringstream oss;

	while (true) {
		cv::minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc);

		if (maxVal < threshold) {
			break;
		}

		cv::Point matchLoc = maxLoc;

		cv::circle(annotatedImage, maxLoc, 5, cv::Scalar(0, 0, 255), -1);

		cv::Point adjustedTopLeft2(matchLoc.x - 15, matchLoc.y - 30);
		cv::Point adjustedBottomRight2(matchLoc.x + templ->cols - 5, matchLoc.y + templ->rows - 30);

		cv::Rect roiRect(adjustedTopLeft2, adjustedBottomRight2);
		cv::Mat rankImage = (*img)(roiRect);  // Use the original image for extraction


		if (!matchLocExistsInValues(cardsOnTable, matchLoc)) {
			Card card = Card(*fileName);
			card.setRank(rankImage);
			std::cout << "New match found for: " << card.getRank() << " of " << card.getSuit() << " with ID of: " << card.getId() << endl;
			cardsOnTable[card.getId()] = matchLoc;

			cv::rectangle(annotatedImage, matchLoc, cv::Point(matchLoc.x + templ->cols, matchLoc.y + templ->rows), cv::Scalar(0, 255, 0), 2, 8, 0);

			double matchValue = maxVal;

			oss.str("");
			oss.clear();
			oss << std::fixed << std::setprecision(2) << matchValue;
			string matchValueStr = oss.str();

			oss.str("");
			oss.clear();
			oss << card.getRank() << " of " << fileName->c_str() << " (" << matchValueStr << ")";
			cv::putText(annotatedImage, oss.str(), cv::Point(matchLoc.x, matchLoc.y - 10), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), .5, 8, false);
		}

		int suppression_radius = std::max(templ->cols, templ->rows);
		cv::rectangle(result, cv::Point(matchLoc.x - suppression_radius / 2, matchLoc.y - suppression_radius / 2),
			cv::Point(matchLoc.x + templ->cols + suppression_radius / 2, matchLoc.y + templ->rows + suppression_radius / 2), cv::Scalar(0), -1);

		cv::rectangle(annotatedImage, cv::Point(matchLoc.x - suppression_radius / 2, matchLoc.y - suppression_radius / 2),
			cv::Point(matchLoc.x + templ->cols + suppression_radius / 2, matchLoc.y + templ->rows + suppression_radius / 2), cv::Scalar(0, 255, 0), 2);

	}

	// Copy the annotatedImage back to the pointer img so that the caller sees the updates
	*img = annotatedImage.clone();
}


void captureAndDisplayDesktop() {
	Gdiplus::GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

	int frame_number = 0;
	cv::Rect roiTable;
	cv::Rect roiDealer;
	cv::Rect roiPlayer;

	std::vector<std::pair<cv::Mat, std::string>> templates = {
{cv::imread("cards/_Clubs.png", cv::IMREAD_GRAYSCALE), "Clubs"},
{cv::imread("cards/_Diamonds.png", cv::IMREAD_GRAYSCALE), "Diamonds"},
{cv::imread("cards/_Hearts.png", cv::IMREAD_GRAYSCALE), "Hearts"},
{cv::imread("cards/_Spades.png", cv::IMREAD_GRAYSCALE), "Spades"},
	};

	std::ostringstream oss;

	while (true) {

		// Capture the left 50% of the desktop screenshot
		HDC hScreenDC = GetDC(NULL);
		HDC hMemoryDC = CreateCompatibleDC(hScreenDC);
		int captureWidth = GetSystemMetrics(SM_CXSCREEN) / 2;  // Capture only left 50%
		int captureHeight = GetSystemMetrics(SM_CYSCREEN) / 2;  // Capture only left 50%

		HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, captureWidth, captureHeight);
		HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMemoryDC, hBitmap);
		BitBlt(hMemoryDC, 0, 0, captureWidth, captureHeight, hScreenDC, 0, 0, SRCCOPY); // Capture left 50%
		cv::Mat desktop(captureHeight, captureWidth, CV_8UC4);
		GetBitmapBits(hBitmap, desktop.total() * desktop.elemSize(), desktop.data);
		SelectObject(hMemoryDC, hOldBitmap);
		DeleteDC(hMemoryDC);
		DeleteObject(hBitmap);
		ReleaseDC(NULL, hScreenDC);

		// Annotating frame number onto the frame
		std::string frame_num_str = "Frame: " + std::to_string(frame_number);
		cv::putText(desktop, frame_num_str, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 255, 0), 2);

		// Preprocessing
		cv::cvtColor(desktop, desktop, cv::COLOR_BGRA2GRAY);
		//GaussianBlur(desktop, desktop, Size(5, 5), 0);

		double threshValue = 155;

		if (frame_number == 0) {
			// Allow user to select a ROI
			roiTable = cv::selectROI("Select Area of Interest", desktop);
			desktop = desktop(roiTable);
			cv::destroyWindow("Select Area of Interest");  // Close the window after selection
		}

		if (frame_number == 0) {
			// Allow user to select a ROI
			roiDealer = cv::selectROI("Select DEALER'S Area of Interest", desktop);
			cv::destroyWindow("Select DEALER'S Area of Interest");  // Close the window after selection

			roiPlayer = cv::selectROI("Select PLAYER'S Area of Interest", desktop);
			cv::destroyWindow("Select PLAYER'S Area of Interest");  // Close the window after selection
		}

		//oss.str("");  // Clear the contents
		//oss.clear();  // Clear any error flags
		//oss << "data/img_" << frame_number << ".png";
		//imwrite(oss.str(), desktop);

		//IMAGE PROCESSING
		for (auto& templ : templates) {
			highlightTemplateMatch(&desktop, &templ.first, &templ.second);
		}

		cv::imshow("Desktop Screenshot", desktop);

		if (cv::waitKey(1) == 27) {
			break;
		}

		frame_number++;
	}

	cv::destroyAllWindows();
	Gdiplus::GdiplusShutdown(gdiplusToken);
}