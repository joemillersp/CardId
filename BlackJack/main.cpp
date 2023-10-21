#include <iostream>
#include "processor.h"
#include <opencv2/opencv.hpp>

using namespace cv;
using namespace std;


int main() {
	std::string video_path = "recordings/sample.mkv";  // Replace with your video path
	captureAndDisplayDesktop();
	return 0;
}
