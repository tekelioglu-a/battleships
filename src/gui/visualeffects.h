#ifndef BATTLESHIPS_VISUALEFFECTS_H
#define BATTLESHIPS_VISUALEFFECTS_H

#include "coordinate.h"
#include <QObject>
#include <QRect>
#include <vector>

class QPainter;
class QVariantAnimation;

namespace battleships::visual {

/** @brief A presentation-only effect with no engine or RNG reference. */
enum class Effect { Placement, Miss, Hit, Sunk, Victory, Defeat };

/**
 * @brief Bounded collection of independent, nonblocking board animations.
 * Each animation owns interpolation only. Snapshot, turn and shot history
 * are authoritative elsewhere and are never modified by a callback.
 */
class VisualEffects final : public QObject
{
    Q_OBJECT
public:
    /** @brief Create the animation controller with the given Qt owner. */
    explicit VisualEffects(QObject *parent = nullptr);

    /** @brief Enable animation or immediately clear all transient effects. */
    void setEnabled(bool enabled);

    /** @brief Return the current reduced-motion preference. */
    [[nodiscard]] bool isEnabled() const noexcept { return enabled_; }

    /**
     * @brief Start an independent interpolation for a publicly visible event.
     * @param kind Accepted placement/shot/result effect.
     * @param cell Valid target or placement origin; result effects need none.
     */
    void start(Effect kind, Coordinate cell = {});

    /** @brief Stop and discard every effect, including pending callbacks. */
    void clear();

    /** @brief Return active animation count, bounded even during rapid play. */
    [[nodiscard]] std::size_t activeCount() const noexcept { return active_.size(); }

    /** @brief Return a newly placed hull's opacity, or full opacity otherwise. */
    [[nodiscard]] qreal placementOpacity(Coordinate origin) const;

    /**
     * @brief Paint current animation overlays clipped to the board grid.
     * @param painter Existing GUI painter.
     * @param grid Playable board rectangle in logical pixels.
     */
    void paint(QPainter &painter, const QRect &grid) const;

signals:
    /** @brief Request a repaint when a presentation interpolation changes. */
    void changed();

private:
    struct Active
    {
        Effect kind;
        Coordinate cell;
        QVariantAnimation *animation;
        qreal progress;
    };

    /** @brief Remove and stop one animation, invalidating its callbacks. */
    void remove(QVariantAnimation *animation);

    bool enabled_ = true;
    std::vector<Active> active_;
};

} // namespace battleships::visual
#endif
