#include <string>
#include <QLabel>
#include <opencv2/opencv.hpp>

template<typename T>
void updateTextWidget(T* widget, const std::string& text) {
    widget->setText(QString::fromStdString(text));
}

void updateImageFromMat(QLabel* imageLabel, const cv::Mat& mat);
