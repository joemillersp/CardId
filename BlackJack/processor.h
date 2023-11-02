#pragma once

#include <Windows.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#include <iostream>
#include <opencv2/opencv.hpp>
#include <tesseract/baseapi.h>
#include <leptonica/allheaders.h>
#include <opencv2/text/ocr.hpp>
#include <tchar.h>
#include <thread>
#include <vector>
#include "card.h"


using namespace cv;
using namespace std;

void captureAndDisplayDesktop();
void highlightTemplateMatch(cv::Mat* img, cv::Mat* templ, string* fileName);