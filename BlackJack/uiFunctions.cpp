#include "uiFunctions.h"

void updateImageFromMat(QLabel* imageLabel, const cv::Mat& mat) {
	if (!mat.empty()) {
		cv::Mat tempMat;
		cv::cvtColor(mat, tempMat, cv::COLOR_BGR2RGB);
		QImage qImage(tempMat.data, tempMat.cols, tempMat.rows, tempMat.step, QImage::Format_RGB888);
		imageLabel->setPixmap(QPixmap::fromImage(qImage));
	}
}
