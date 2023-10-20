#include <iostream>
#include <opencv2/opencv.hpp>

using namespace cv;
using namespace std;

void highlightTemplateMatch(cv::Mat* img, cv::Mat* templ);
void annotate_and_display_video(const std::string& video_path);

void highlightTemplateMatch(cv::Mat* img, cv::Mat* templ)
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
	double threshold = 0.9;

	// Loop to find all matching templates
	while (true) {
		cv::minMaxLoc(result, &minVal, &maxVal, &minLoc, &maxLoc);

		// Check if the maximum value is above a threshold
		if (maxVal < threshold) {
			break;
		}

		cv::Point matchLoc = (match_method == cv::TM_SQDIFF || match_method == cv::TM_SQDIFF_NORMED) ? minLoc : maxLoc;

		cv::rectangle(*img, matchLoc, cv::Point(matchLoc.x + templ->cols, matchLoc.y + templ->rows), cv::Scalar(0, 255, 0), 2, 8, 0);

		// Annotate the match value
		std::string matchValueStr = (match_method == cv::TM_SQDIFF || match_method == cv::TM_SQDIFF_NORMED) ? std::to_string(minVal) : std::to_string(maxVal);
		cv::putText(*img, matchValueStr, cv::Point(matchLoc.x, matchLoc.y - 10), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(0, 0, 255), 1, 8, false);

		// Suppress the detected area and its neighborhood in the result image
		int suppression_radius = std::max(templ->cols, templ->rows);
		cv::rectangle(result, cv::Point(matchLoc.x - suppression_radius / 2, matchLoc.y - suppression_radius / 2),
			cv::Point(matchLoc.x + templ->cols + suppression_radius / 2, matchLoc.y + templ->rows + suppression_radius / 2), cv::Scalar(0), -1);
	}
}

void annotate_and_display_video(const std::string& video_path) {

	cv::Mat spade = cv::imread("cards/spade.jpg", cv::IMREAD_COLOR);
	cv::Mat heart = cv::imread("cards/heart.jpg", cv::IMREAD_COLOR);
	cv::Mat diamond = cv::imread("cards/diamond.jpg", cv::IMREAD_COLOR);
	cv::Mat club = cv::imread("cards/club.jpg", cv::IMREAD_COLOR);

	cv::VideoCapture cap(video_path);
	if (!cap.isOpened()) {
		std::cerr << "Error: Could not open video." << std::endl;
		return;
	}

	int frame_number = 0;
	int frame_to_process = 10; // Process every 10th frame

	int save_frame_number = 100;

	while (true) {
		cv::Mat frame;
		cap >> frame;

		if (frame.empty()) {
			std::cout << "End of video." << std::endl;
			break;
		}

		// PRINT OUT FRAMES - used for getting proper templates
		//std::stringstream ss;
		//ss << "captures/frame_" << frame_number << ".jpg";
		//std::cout << ss.str() << std::endl;
		//cv::imwrite(ss.str(), frame);
		//std::cout << "Saved frame number " << frame_number << std::endl;


		if (frame_number % frame_to_process == 0) {

			highlightTemplateMatch(&frame, &spade);
			highlightTemplateMatch(&frame, &heart);
			highlightTemplateMatch(&frame, &diamond);
			highlightTemplateMatch(&frame, &club);

			// Annotating frame number onto the frame
			std::string frame_num_str = "Frame: " + std::to_string(frame_number);
			cv::putText(frame,
				frame_num_str,
				cv::Point(10, 30),     // Position
				cv::FONT_HERSHEY_SIMPLEX, // Font
				1,                      // Font size
				cv::Scalar(0, 255, 0),  // Color
				2);                     // Line width

			cv::imshow("Annotated Video", frame);

			if (cv::waitKey(1) == 27) {
				break;
			}
		}

		frame_number++;
	}

	cap.release();
	cv::destroyAllWindows();
}

int main() {
	std::string video_path = "recordings/sample.mkv";  // Replace with your video path
	annotate_and_display_video(video_path);
	return 0;
}
