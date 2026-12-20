#ifndef BATTLESHIPS_FLEETSTRIP_H
#define BATTLESHIPS_FLEETSTRIP_H

#include "types.h"
#include <QWidget>
#include <array>

namespace battleships::visual {

/**
 * @brief Miniature fleet roster: canonical public identities, not coordinates.
 * An enemy icon may only show Public or Sunk; no hidden layout is accepted.
 */
class FleetStrip final : public QWidget
{
    Q_OBJECT
public:
    enum class Status { Available, Placed, Public, Sunk };

    /** @brief Construct a narrow read-only fleet roster. */
    explicit FleetStrip(QWidget *parent = nullptr);

    /** @brief Copy per-identity status values, without game board access. */
    void setStatuses(const std::array<Status, kFleetShipCount> &statuses);

    /** @brief Read the copied statuses for controller/information-flow tests. */
    [[nodiscard]] std::array<Status, kFleetShipCount> statuses() const { return statuses_; }

    /** @brief Return a compact logical size for the board heading area. */
    [[nodiscard]] QSize sizeHint() const override;

    /** @brief Reserve only enough width for five small portraits on VGA. */
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    /** @brief Paint scaled ship portraits with textual-equivalent shape cues. */
    void paintEvent(QPaintEvent *event) override;

private:
    std::array<Status, kFleetShipCount> statuses_{};
};

} // namespace battleships::visual
#endif
