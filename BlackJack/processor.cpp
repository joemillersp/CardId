#include "processor.h"

std::map<std::string, cv::Point> prevMatchLocations;

void highlightTemplateMatch(cv::Mat* img, cv::Mat* templ, string* fileName)
{
	if (!img || !templ || img->empty() || templ->empty())
	{
		std::cout << "Error: Invalid or empty images provided!" << std::endl;
		return;
	}

	cv::Mat result;
	int match_method = cv::TM_CCOEFF_NORMED;

	cv::matchTemplate(*img, *templ, result, match_method);

	double minVal, maxVal;
	cv::Point minLoc, maxLoc;

	// Use a threshold value to determine which matches are good
	double threshold = 0.95;

	// Loop to find all matching templates
	while (true) {
		cv::minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc);

		// Check if the maximum value is above a threshold
		if (maxVal < threshold) {
			break;
		}

		cv::Point matchLoc = (match_method == cv::TM_SQDIFF || match_method == cv::TM_SQDIFF_NORMED) ? minLoc : maxLoc;

		// Check if this is a new match location
		if (prevMatchLocations.find(*fileName) == prevMatchLocations.end() || prevMatchLocations[*fileName] != matchLoc) {
			// Print the template file name
			std::cout << "New match found for template: " << *fileName << std::endl;
			// Update the previous match location
			prevMatchLocations[*fileName] = matchLoc;
		}


		cv::rectangle(*img, matchLoc, cv::Point(matchLoc.x + templ->cols, matchLoc.y + templ->rows), cv::Scalar(0, 255, 0), 2, 8, 0);

		// Annotate the match value
		std::string matchValueStr = (match_method == cv::TM_SQDIFF || match_method == cv::TM_SQDIFF_NORMED) ? std::to_string(minVal) : std::to_string(maxVal);

		std::ostringstream oss;
		oss << fileName->c_str() << " (" << matchValueStr << ")";

		cv::putText(*img, oss.str(), cv::Point(matchLoc.x, matchLoc.y - 10), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), .5, 8, false);

		// Suppress the detected area and its neighborhood in the result image
		int suppression_radius = std::max(templ->cols, templ->rows);
		cv::rectangle(result, cv::Point(matchLoc.x - suppression_radius / 2, matchLoc.y - suppression_radius / 2),
			cv::Point(matchLoc.x + templ->cols + suppression_radius / 2, matchLoc.y + templ->rows + suppression_radius / 2), cv::Scalar(0), -1);
	}
}

void captureAndDisplayDesktop() {
	Gdiplus::GdiplusStartupInput gdiplusStartupInput;
	ULONG_PTR gdiplusToken;
	Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

	int frame_number = 0;
	cv::Rect roi; // to store region of interest
	bool roi_selected = false;

	while (true) {
		// Capture the left 50% of the desktop screenshot
		HDC hScreenDC = GetDC(NULL);
		HDC hMemoryDC = CreateCompatibleDC(hScreenDC);
		int screenWidth = GetSystemMetrics(SM_CXSCREEN);
		int screenHeight = GetSystemMetrics(SM_CYSCREEN);
		int captureWidth = screenWidth / 2;  // Capture only left 50%
		int captureHeight = screenHeight / 2;  // Capture only left 50%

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
		cv::putText(desktop,
			frame_num_str,
			cv::Point(10, 30),     // Position
			cv::FONT_HERSHEY_SIMPLEX, // Font
			1,                      // Font size
			cv::Scalar(0, 255, 0),  // Color
			2);                     // Line width

		cv::cvtColor(desktop, desktop, cv::COLOR_BGRA2GRAY);

		if (frame_number == 0) {
			// Allow user to select a ROI
			roi = cv::selectROI("Select Area of Interest", desktop);
			roi_selected = true;
		}

		// Crop the image if a ROI was selected
		if (roi_selected) {
			desktop = desktop(roi);
		}

		std::vector<std::pair<cv::Mat, std::string>> templates = {
   {cv::imread("cards/2_Club.jpg", cv::IMREAD_GRAYSCALE), "2_Club"},
   {cv::imread("cards/2_Diamond.jpg", cv::IMREAD_GRAYSCALE), "2_Diamond"},
   {cv::imread("cards/2_Heart.jpg", cv::IMREAD_GRAYSCALE), "2_Heart"},
   {cv::imread("cards/2_Spade.jpg", cv::IMREAD_GRAYSCALE), "2_Spade"},

   {cv::imread("cards/3_Club.jpg", cv::IMREAD_GRAYSCALE), "3_Club"},
   {cv::imread("cards/3_Diamond.jpg", cv::IMREAD_GRAYSCALE), "3_Diamond"},
   {cv::imread("cards/3_Heart.jpg", cv::IMREAD_GRAYSCALE), "3_Heart"},
   {cv::imread("cards/3_Spade.jpg", cv::IMREAD_GRAYSCALE), "3_Spade"},

   {cv::imread("cards/4_Club.jpg", cv::IMREAD_GRAYSCALE), "4_Club"},
   {cv::imread("cards/4_Diamond.jpg", cv::IMREAD_GRAYSCALE), "4_Diamond"},
   {cv::imread("cards/4_Heart.jpg", cv::IMREAD_GRAYSCALE), "4_Heart"},
   {cv::imread("cards/4_Spade.jpg", cv::IMREAD_GRAYSCALE), "4_Spade"},

   {cv::imread("cards/5_Club.jpg", cv::IMREAD_GRAYSCALE), "5_Club"},
   {cv::imread("cards/5_Diamond.jpg", cv::IMREAD_GRAYSCALE), "5_Diamond"},
   {cv::imread("cards/5_Heart.jpg", cv::IMREAD_GRAYSCALE), "5_Heart"},
   {cv::imread("cards/5_Spade.jpg", cv::IMREAD_GRAYSCALE), "5_Spade"},

   {cv::imread("cards/6_Club.jpg", cv::IMREAD_GRAYSCALE), "6_Club"},
   {cv::imread("cards/6_Diamond.jpg", cv::IMREAD_GRAYSCALE), "6_Diamond"},
   {cv::imread("cards/6_Heart.jpg", cv::IMREAD_GRAYSCALE), "6_Heart"},
   {cv::imread("cards/6_Spade.jpg", cv::IMREAD_GRAYSCALE), "6_Spade"},

   {cv::imread("cards/7_Club.jpg", cv::IMREAD_GRAYSCALE), "7_Club"},
   {cv::imread("cards/7_Diamond.jpg", cv::IMREAD_GRAYSCALE), "7_Diamond"},
   {cv::imread("cards/7_Heart.jpg", cv::IMREAD_GRAYSCALE), "7_Heart"},
   {cv::imread("cards/7_Spade.jpg", cv::IMREAD_GRAYSCALE), "7_Spade"},

   {cv::imread("cards/8_Club.jpg", cv::IMREAD_GRAYSCALE), "8_Club"},
   {cv::imread("cards/8_Diamond.jpg", cv::IMREAD_GRAYSCALE), "8_Diamond"},
   {cv::imread("cards/8_Heart.jpg", cv::IMREAD_GRAYSCALE), "8_Heart"},
   {cv::imread("cards/8_Spade.jpg", cv::IMREAD_GRAYSCALE), "8_Spade"},

   {cv::imread("cards/9_Club.jpg", cv::IMREAD_GRAYSCALE), "9_Club"},
   {cv::imread("cards/9_Diamond.jpg", cv::IMREAD_GRAYSCALE), "9_Diamond"},
   {cv::imread("cards/9_Heart.jpg", cv::IMREAD_GRAYSCALE), "9_Heart"},
   {cv::imread("cards/9_Spade.jpg", cv::IMREAD_GRAYSCALE), "9_Spade"},

   {cv::imread("cards/10_Club.jpg", cv::IMREAD_GRAYSCALE), "10_Club"},
   {cv::imread("cards/10_Diamond.jpg", cv::IMREAD_GRAYSCALE), "10_Diamond"},
   {cv::imread("cards/10_Heart.jpg", cv::IMREAD_GRAYSCALE), "10_Heart"},
   {cv::imread("cards/10_Spade.jpg", cv::IMREAD_GRAYSCALE), "10_Spade"},

   {cv::imread("cards/A_Club.jpg", cv::IMREAD_GRAYSCALE), "A_Club"},
   {cv::imread("cards/A_Diamond.jpg", cv::IMREAD_GRAYSCALE), "A_Diamond"},
   {cv::imread("cards/A_Heart.jpg", cv::IMREAD_GRAYSCALE), "A_Heart"},
   {cv::imread("cards/A_Spade.jpg", cv::IMREAD_GRAYSCALE), "A_Spade"},

   {cv::imread("cards/J_Club.jpg", cv::IMREAD_GRAYSCALE), "J_Club"},
   {cv::imread("cards/J_Diamond.jpg", cv::IMREAD_GRAYSCALE), "J_Diamond"},
   {cv::imread("cards/J_Heart.jpg", cv::IMREAD_GRAYSCALE), "J_Heart"},
   {cv::imread("cards/J_Spade.jpg", cv::IMREAD_GRAYSCALE), "J_Spade"},

   {cv::imread("cards/K_Club.jpg", cv::IMREAD_GRAYSCALE), "K_Club"},
   {cv::imread("cards/K_Diamond.jpg", cv::IMREAD_GRAYSCALE), "K_Diamond"},
   {cv::imread("cards/K_Heart.jpg", cv::IMREAD_GRAYSCALE), "K_Heart"},
   {cv::imread("cards/K_Spade.jpg", cv::IMREAD_GRAYSCALE), "K_Spade"},

   {cv::imread("cards/Q_Club.jpg", cv::IMREAD_GRAYSCALE), "Q_Club"},
   {cv::imread("cards/Q_Diamond.jpg", cv::IMREAD_GRAYSCALE), "Q_Diamond"},
   {cv::imread("cards/Q_Heart.jpg", cv::IMREAD_GRAYSCALE), "Q_Heart"},
   {cv::imread("cards/Q_Spade.jpg", cv::IMREAD_GRAYSCALE), "Q_Spade"}
		};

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