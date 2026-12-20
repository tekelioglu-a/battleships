#include "visualassets.h"

#include <QImage>
#include <array>

// Q_INIT_RESOURCE must execute at global namespace scope; the explicit
// reference also retains the compiled resource in the static widget library.
static void registerAudiovisualResource()
{
    Q_INIT_RESOURCE(audiovisual);
}

namespace battleships::visual {

void initializeResources()
{
    static const bool registered = [] { registerAudiovisualResource(); return true; }();
    (void)registered;
}

namespace {
/** @brief Load each image once on the GUI thread; no disk IO during repaint. */
struct Assets
{
    QPixmap ocean;
    std::array<QPixmap, kFleetShipCount> ships, sunkShips;
    std::array<QPixmap, 3> effects;
    QPixmap empty;

    Assets()
    {
        initializeResources();
        ocean.load(QStringLiteral(":/av/graphics/ocean.png"));
        constexpr std::array<const char *, kFleetShipCount> files{{
            "carrier", "battleship", "cruiser", "submarine", "destroyer"}};
        for (std::size_t i = 0; i < files.size(); ++i) {
            ships[i].load(QStringLiteral(":/av/graphics/ships/%1.png").arg(QString::fromLatin1(files[i])));
            // Burnt/darkened hull art is derived once, keeping the transparency
            // and precise geometry. Permanent X symbols are drawn separately.
            QImage image = ships[i].toImage().convertToFormat(QImage::Format_ARGB32);
            for (int row = 0; row < image.height(); ++row) {
                auto *pixel = reinterpret_cast<QRgb *>(image.scanLine(row));
                for (int col = 0; col < image.width(); ++col) {
                    const auto p = pixel[col];
                    const int grey = qGray(p);
                    pixel[col] = qRgba(grey * 54 / 100, grey * 39 / 100,
                        grey * 36 / 100, qAlpha(p));
                }
            }
            sunkShips[i] = QPixmap::fromImage(image);
        }
        effects[0].load(QStringLiteral(":/av/graphics/effects/impact.png"));
        effects[1].load(QStringLiteral(":/av/graphics/effects/splash.png"));
        effects[2].load(QStringLiteral(":/av/graphics/effects/smoke.png"));
    }
};

/** @brief GUI-thread lifetime cache shared by the boards and fleet strips. */
const Assets &assets()
{
    static const Assets cache;
    return cache;
}
} // namespace

const QPixmap &shipPixmap(ShipType type, bool sunk)
{
    const auto i = fleetIndex(type);
    const auto &cache = assets();
    return i ? (sunk ? cache.sunkShips[*i] : cache.ships[*i]) : cache.empty;
}

const QPixmap &oceanPixmap()
{
    return assets().ocean;
}

const QPixmap &effectPixmap(Sprite kind)
{
    const auto &cache = assets();
    const auto index = static_cast<std::size_t>(kind);
    return index < cache.effects.size() ? cache.effects[index] : cache.empty;
}

} // namespace battleships::visual
