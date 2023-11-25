#include "uiFunctions.h"
#include <QImage>
#include <QPixmap>
#include <opencv2/imgproc.hpp>

void updateImageFromMat(QLabel* label, const cv::Mat& mat) {
    if (mat.empty()) { label->clear(); return; }
    cv::Mat rgb;
    if (mat.channels() == 1) cv::cvtColor(mat, rgb, cv::COLOR_GRAY2RGB);
    else if (mat.channels() == 4) cv::cvtColor(mat, rgb, cv::COLOR_BGRA2RGB);
    else cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
    const QImage image(rgb.data, rgb.cols, rgb.rows, static_cast<int>(rgb.step), QImage::Format_RGB888);
    label->setPixmap(QPixmap::fromImage(image).scaled(label->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}
