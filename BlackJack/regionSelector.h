#pragma once
#include <QRectF>
#include <QPixmap>
#include <QString>
#include <optional>
class QWidget;

// Select a normalized rectangle in a frozen screenshot. Cancellation changes nothing.
std::optional<QRectF> selectRegion(QWidget* parent, const QPixmap& screenshot, const QString& title);
