#include "regionSelector.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>
#include <algorithm>

namespace {
class RegionCanvas final : public QWidget {
public:
    explicit RegionCanvas(const QPixmap& source) : picture(source) {
        picture.setDevicePixelRatio(1);
        setFixedSize(picture.size());
        setCursor(Qt::CrossCursor);
    }
    QRect selection() const { return QRect(start, finish).normalized().intersected(rect()); }
    bool selected = false;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.drawPixmap(0, 0, picture);
        if (selected) {
            painter.setPen(QPen(Qt::green, 2));
            painter.setBrush(QColor(0, 255, 0, 30));
            painter.drawRect(selection());
        }
    }
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) return;
        start = finish = event->pos(); selected = true; update();
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        if (!(event->buttons() & Qt::LeftButton)) return;
        finish = event->pos(); update();
    }
    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() != Qt::LeftButton) return;
        finish = event->pos(); update();
    }
private:
    QPixmap picture;
    QPoint start, finish;
};
}

std::optional<QRectF> selectRegion(QWidget* parent, const QPixmap& screenshot, const QString& title) {
    if (screenshot.isNull()) return std::nullopt;
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    auto* layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel("Drag around the region, then choose OK. Coordinates scale with the display."));
    QPixmap preview = screenshot;
    preview.setDevicePixelRatio(1);
    preview = preview.scaled(1000, 600, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    auto* canvas = new RegionCanvas(preview);
    layout->addWidget(canvas);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted || !canvas->selected) return std::nullopt;
    const auto region = canvas->selection();
    if (region.width() < 3 || region.height() < 3) return std::nullopt;
    return QRectF(double(region.x()) / canvas->width(), double(region.y()) / canvas->height(),
                  double(region.width()) / canvas->width(), double(region.height()) / canvas->height());
}
