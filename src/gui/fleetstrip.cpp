#include "fleetstrip.h"
#include "visualassets.h"

#include <QPainter>
#include <algorithm>

namespace battleships::visual {

FleetStrip::FleetStrip(QWidget *parent) : QWidget(parent)
{
    setFixedHeight(22);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void FleetStrip::setStatuses(const std::array<Status, kFleetShipCount> &statuses)
{
    if (statuses_ != statuses) {
        statuses_ = statuses;
        update();
    }
}

QSize FleetStrip::sizeHint() const
{
    return {320, 22};
}

// The preferred roster must not impose its full 320-pixel size on each
// board column. An explicit minimum avoids platform-specific interpretations
// of QWidget's default invalid minimumSizeHint and preserves both grids.
QSize FleetStrip::minimumSizeHint() const
{
    return {60, 22};
}

void FleetStrip::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    const qreal stripWidth = std::min(qreal(width()), qreal(340));
    const qreal start = (width()-stripWidth)/2;
    const qreal slot = stripWidth/kFleetShipCount;
    for (std::size_t i = 0; i < statuses_.size(); ++i) {
        const QRectF box(start+i*slot+2, 2, slot-4, height()-4);
        const auto status = statuses_[i];
        const bool sunk = status == Status::Sunk;
        painter.setBrush(QColor("#173a49"));
        painter.setPen(QPen(QColor("#426475"), 1));
        painter.drawRoundedRect(box, 3, 3);
        const auto &image = shipPixmap(kFleetDefinitions[i].type, sunk);
        if (!image.isNull()) {
            painter.save();
            painter.setOpacity(status == Status::Available ? .40 : 1.0);
            const auto scaled = image.size().scaled(box.size().toSize(), Qt::KeepAspectRatio);
            const QRectF target(box.center().x()-scaled.width()/2.0, box.center().y()-scaled.height()/2.0,
                scaled.width(), scaled.height());
            painter.drawPixmap(target, image, QRectF(image.rect()));
            painter.restore();
        }
        // Sunk identity is distinguished by a cross, not just darkness.
        if (sunk) {
            painter.setPen(QPen(QColor("#ffcfb0"), 2, Qt::SolidLine, Qt::RoundCap));
            const auto c = box.center();
            painter.drawLine(c-QPointF(5,5), c+QPointF(5,5));
            painter.drawLine(c-QPointF(5,-5), c+QPointF(5,-5));
        } else if (status == Status::Available) {
            painter.setPen(QPen(QColor("#b6cbd3"),1.5));
            painter.drawLine(box.bottomLeft()+QPointF(5,-3), box.bottomRight()+QPointF(-5,-3));
        }
    }
}

} // namespace battleships::visual
