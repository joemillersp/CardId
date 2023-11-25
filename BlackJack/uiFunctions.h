#pragma once
#include <QLabel>
#include <opencv2/core.hpp>
void updateImageFromMat(QLabel* imageLabel, const cv::Mat& mat);
