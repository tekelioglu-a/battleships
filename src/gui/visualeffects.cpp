#include "visualeffects.h"
#include "visualassets.h"
#include "localization.h"

#include <QPainter>
#include <QVariantAnimation>
#include <algorithm>
#include <cmath>

namespace battleships::visual {
namespace {
constexpr std::size_t maxEffects = 12; // Bounded even under artificial zero-delay turns.

/** @brief Duration includes a short targeting pulse, then the impact effect. */
int duration(Effect effect)
{
    switch (effect) {
    case Effect::Placement: return 200;
    case Effect::Miss: return 600;
    case Effect::Hit: return 700;
    case Effect::Sunk: return 1100;
    case Effect::Victory:
    case Effect::Defeat: return 1200;
    }
    return 200;
}

/** @brief Draw a soft sprite with adjustable opacity around one target. */
void sprite(QPainter &p, Sprite kind, QPointF center, qreal size, qreal opacity)
{
    const auto &image = effectPixmap(kind);
    if (image.isNull() || opacity <= 0 || size <= 0) return;
    p.save();
    p.setOpacity(std::clamp(opacity, qreal(0), qreal(1)));
    p.drawPixmap(QRectF(center.x()-size/2, center.y()-size/2, size, size),
                 image, QRectF(image.rect()));
    p.restore();
}

/** @brief Draw a short non-flashing animated targeting reticle. */
void reticle(QPainter &p, QPointF center, qreal side, qreal progress)
{
    p.save();
    p.setOpacity(0.85*(1-progress)+0.15);
    p.setPen(QPen(QColor("#ffdc83"), 2.0));
    p.setBrush(Qt::NoBrush);
    const qreal r = side*(0.60-0.30*progress);
    p.drawEllipse(center, r, r);
    for (const QPointF direction : {QPointF(1,0), QPointF(-1,0), QPointF(0,1), QPointF(0,-1)}) {
        p.drawLine(center+direction*(r+side*.14), center+direction*(r-side*.07));
    }
    p.restore();
}

/** @brief Draw a readable, transient result badge, preserving the board beneath. */
void resultBadge(QPainter &p, const QRect &grid, Effect effect, qreal progress)
{
    const bool won = effect == Effect::Victory;
    const qreal fade = std::min({qreal(1), progress*5.0+0.2, (1.0-progress)*3.0});
    p.save();
    p.setOpacity(fade * .84);
    const QRectF panel(grid.left()+grid.width()*.1, grid.center().y()-grid.height()*.12,
        grid.width()*.8, grid.height()*.24);
    // A restrained translucent wash, no full-screen flashing.
    p.fillRect(grid, won ? QColor(17,65,63,56) : QColor(8,20,28,92));
    p.setBrush(won ? QColor("#163c40") : QColor("#252b36"));
    p.setPen(QPen(won ? QColor("#e2c879") : QColor("#819da9"), 2));
    p.drawRoundedRect(panel, 6, 6);
    QFont font = p.font();
    font.setBold(true);
    font.setPixelSize(std::max(14, int(grid.width()*.065)));
    p.setFont(font);
    p.setPen(QColor("#ffffff"));
    p.drawText(panel, Qt::AlignCenter, i18n::text(won ? "av.victory" : "av.defeat"));
    p.restore();
}
} // namespace

VisualEffects::VisualEffects(QObject *parent) : QObject(parent) {}

void VisualEffects::setEnabled(bool enabled)
{
    enabled_ = enabled;
    if (!enabled_) clear();
}

void VisualEffects::start(Effect kind, Coordinate cell)
{
    if (!enabled_ || ((kind != Effect::Victory && kind != Effect::Defeat) && !cell.isValid())) return;
    // Never allocate indefinitely if an automated player fires fast. Oldest
    // transient visuals can be dropped; permanent shot symbols stay visible.
    if (active_.size() >= maxEffects) remove(active_.front().animation);
    auto *animation = new QVariantAnimation(this);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setDuration(duration(kind));
    active_.push_back({kind, cell, animation, 0});
    connect(animation, &QVariantAnimation::valueChanged, this, [this, animation](const QVariant &value) {
        const auto it = std::find_if(active_.begin(), active_.end(),
            [animation](const Active &e) { return e.animation == animation; });
        if (it != active_.end()) {
            it->progress = value.toReal();
            emit changed();
        }
    });
    connect(animation, &QVariantAnimation::finished, this, [this, animation] { remove(animation); });
    animation->start();
    emit changed();
}

void VisualEffects::remove(QVariantAnimation *animation)
{
    const auto it = std::find_if(active_.begin(), active_.end(),
        [animation](const Active &e) { return e.animation == animation; });
    if (it == active_.end()) return;
    active_.erase(it);
    animation->disconnect(this);
    animation->stop();
    animation->deleteLater();
    emit changed();
}

void VisualEffects::clear()
{
    // Stop first, then release later; a queued callback has no matching event.
    for (const auto &e : active_) {
        e.animation->disconnect(this);
        e.animation->stop();
        e.animation->deleteLater();
    }
    active_.clear();
    emit changed();
}

qreal VisualEffects::placementOpacity(Coordinate origin) const
{
    for (auto it = active_.rbegin(); it != active_.rend(); ++it) {
        if (it->kind == Effect::Placement && it->cell == origin) return .35 + .65 * it->progress;
    }
    return 1;
}

void VisualEffects::paint(QPainter &painter, const QRect &grid) const
{
    if (grid.isEmpty() || active_.empty()) return;
    const qreal side = qreal(grid.width())/kBoardColumns;
    painter.save();
    painter.setClipRect(grid);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    for (const auto &effect : active_) {
        if (effect.kind == Effect::Placement) continue; // Hull opacity is applied in drawShip.
        if (effect.kind == Effect::Victory || effect.kind == Effect::Defeat) {
            resultBadge(painter, grid, effect.kind, effect.progress);
            continue;
        }
        const QPointF center(grid.x()+(effect.cell.column+.5)*side,
            grid.y()+(effect.cell.row+.5)*side);
        const qreal aim = 200.0/duration(effect.kind);
        if (effect.progress < aim) {
            reticle(painter, center, side, effect.progress/aim);
            continue;
        }
        const qreal p = (effect.progress-aim)/(1-aim);
        painter.save();
        if (effect.kind == Effect::Miss) {
            sprite(painter, Sprite::Splash, center, side*(.65+1.30*p), 1-p);
            painter.setOpacity(0.8*(1-p));
            painter.setPen(QPen(QColor("#c9eeff"), 1.8));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(center, side*(.25+.85*p), side*(.25+.85*p));
        } else {
            const qreal scale = effect.kind == Effect::Sunk ? 1.65 : 1.15;
            sprite(painter, Sprite::Impact, center, side*scale*(.7+.8*p),
                std::max(qreal(0), 1-p*1.8));
            sprite(painter, Sprite::Smoke, center+QPointF(0,-side*.35*p),
                side*scale*(.65+.65*p), .65*std::sin(p*3.141592653589793));
        }
        painter.restore();
    }
    painter.restore();
}

} // namespace battleships::visual
