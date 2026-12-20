#include "sessionstore.h"
#include "jsonfile.h"
#include "preferences.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <QUuid>

#include <locale>
#include <sstream>

namespace battleships::persistence {
namespace {

constexpr int schema = 1;
constexpr std::array<PlayerSide, 2> sides{{PlayerSide::Human, PlayerSide::Computer}};

/** @brief Serialize standard engine state using a locale-independent stream. */
QString rngText(const std::mt19937 &rng)
{
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << rng;
    return QString::fromStdString(stream.str());
}

/**
 * @brief Parse a bounded MT19937 textual state, rejecting truncated, invalid
 *        and incompatible representations before they enter live gameplay.
 * The stream format may vary among standard-library implementations.
 */
bool restoreRng(const QJsonValue &value, std::mt19937 &rng)
{
    const auto input = value.toString();
    if (input.isEmpty() || input.size() > 8000) return false;
    static const QRegularExpression shape(QStringLiteral("^[0-9]+(?: [0-9]+)*$"));
    if (!shape.match(input).hasMatch()) return false;
    const auto words = input.split(u' ');
    if (words.size() != 624 && words.size() != 625) return false;
    bool nonzero = false;
    for (qsizetype i = 0; i < words.size(); ++i) {
        bool ok = false;
        const auto word = words[i].toULongLong(&ok);
        if (!ok || word > 4294967295ULL || (i == 624 && word > 624)) return false;
        if (i < 624 && word != 0) nonzero = true;
    }
    if (!nonzero) return false;
    std::istringstream stream(input.toStdString());
    stream.imbue(std::locale::classic());
    std::mt19937 candidate;
    if (!(stream >> candidate)) return false;
    stream >> std::ws;
    if (!stream.eof() || rngText(candidate) != input) return false;
    rng = candidate;
    return true;
}

/** @brief Extract only original fleet placements; damage is always replayed. */
QJsonArray fleetJson(const Board &board)
{
    QJsonArray fleet;
    for (const auto &definition : kFleetDefinitions) {
        if (const auto *ship = board.shipOfType(definition.type)) {
            fleet.append(QJsonArray{static_cast<int>(definition.type),
                ship->origin().row, ship->origin().column, static_cast<int>(ship->orientation())});
        }
    }
    return fleet;
}

/** @brief Rebuild a fleet through the existing overlap/boundary validation. */
bool restoreFleet(GameEngine &game, PlayerSide side, const QJsonValue &value)
{
    if (!value.isArray() || value.toArray().size() > static_cast<qsizetype>(kFleetShipCount))
        return false;
    for (const auto item : value.toArray()) {
        const auto data = item.toArray();
        if (data.size() != 4) return false;
        const int type = data[0].toInt(-1), row = data[1].toInt(-1),
            column = data[2].toInt(-1), orientation = data[3].toInt(-1);
        if (type < 0 || type >= static_cast<int>(kFleetShipCount) || orientation < 0 || orientation > 1)
            return false;
        if (game.placeShip(side, static_cast<ShipType>(type), {row, column},
            static_cast<Orientation>(orientation)) != PlacementResult::Success) return false;
    }
    return true;
}

} // namespace

QString newSessionId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

bool validSessionId(const QString &id)
{
    const QUuid uuid(id);
    return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces) == id;
}

bool saveSession(const QString &path, const Session &session)
{
    if (!validSessionId(session.id) || preferences::difficultyKey(session.difficulty).isEmpty()
        || ((session.game.phase() == GamePhase::Finished) != session.completedUtc.isValid()))
        return false;
    QJsonArray shots;
    for (std::size_t i = 0; i < session.game.shotCount(); ++i) {
        const auto move = session.game.historyAt(i);
        if (!move) return false;
        shots.append(QJsonArray{static_cast<int>(move->attacker), move->target.row, move->target.column});
    }
    const QJsonObject object{
        {"format", QStringLiteral("battleships-session")}, {"schema", schema},
        {"id", session.id}, {"difficulty", preferences::difficultyKey(session.difficulty)},
        {"phase", static_cast<int>(session.game.phase())},
        {"completedUtc", session.completedUtc.isValid()
            ? session.completedUtc.toUTC().toString(Qt::ISODateWithMs) : QString()},
        {"humanFleet", fleetJson(*session.game.boardForOwner(PlayerSide::Human))},
        {"computerFleet", fleetJson(*session.game.boardForOwner(PlayerSide::Computer))},
        {"shots", shots}, {"placementRng", rngText(session.placementRng)},
        {"targetingRng", rngText(session.targetingRng)}
    };
    return writeJson(path, object);
}

std::optional<Session> loadSession(const QString &path)
{
    const auto object = readJson(path);
    if (!object || object->value("format").toString() != QStringLiteral("battleships-session")
        || object->value("schema").toInt(-1) != schema) return std::nullopt;
    Session session;
    session.id = object->value("id").toString();
    const auto level = preferences::parseDifficulty(object->value("difficulty").toString());
    const int phase = object->value("phase").toInt(-1);
    if (!validSessionId(session.id) || !level || phase < 0 || phase > 2
        || !restoreRng(object->value("placementRng"), session.placementRng)
        || !restoreRng(object->value("targetingRng"), session.targetingRng)
        || !restoreFleet(session.game, PlayerSide::Human, object->value("humanFleet"))
        || !restoreFleet(session.game, PlayerSide::Computer, object->value("computerFleet")))
        return std::nullopt;
    session.difficulty = *level;
    if (!object->value("completedUtc").isString()) return std::nullopt;
    const auto timestamp = object->value("completedUtc").toString();
    if (phase == static_cast<int>(GamePhase::Finished)) {
        session.completedUtc = QDateTime::fromString(timestamp, Qt::ISODateWithMs);
        if (!session.completedUtc.isValid()) return std::nullopt;
    } else if (!timestamp.isEmpty()) return std::nullopt;
    const auto shotsValue = object->value("shots");
    if (!shotsValue.isArray()) return std::nullopt;
    const auto shots = shotsValue.toArray();
    if (shots.size() > static_cast<qsizetype>(GameEngine::kHistoryCapacity)) return std::nullopt;
    if (phase == static_cast<int>(GamePhase::Deployment)) {
        // The live controller deploys the computer only when battle starts.
        if (!shots.isEmpty() || session.game.boardForOwner(PlayerSide::Computer)->deployedShipCount() != 0)
            return std::nullopt;
        return session;
    }
    if (session.game.startBattle() != StartResult::Started) return std::nullopt;
    for (const auto item : shots) {
        const auto move = item.toArray();
        if (move.size() != 3) return std::nullopt;
        const int sideValue = move[0].toInt(-1);
        if (sideValue < 0 || sideValue > 1) return std::nullopt;
        const auto side = static_cast<PlayerSide>(sideValue);
        const Coordinate target{move[1].toInt(-1), move[2].toInt(-1)};
        if (side == PlayerSide::Computer) {
            const auto view = session.game.targetingView(side);
            if (!view) return std::nullopt;
            session.lastDecision = LastDecision{*view, target};
        }
        // Reject repeats, invalid coordinates, illegal turns and post-victory
        // moves. Outcomes, damage, winner and remaining counts are derived.
        if (!session.game.fire(side, target).accepted()) return std::nullopt;
    }
    if (static_cast<int>(session.game.phase()) != phase) return std::nullopt;
    return session;
}

std::optional<GameEngine> restartBattle(const GameEngine &original)
{
    GameEngine restarted;
    for (const auto side : sides) {
        const auto *board = original.boardForOwner(side);
        if (!board || !board->isFleetComplete()
            || !restoreFleet(restarted, side, fleetJson(*board))) return std::nullopt;
    }
    if (restarted.startBattle() != StartResult::Started) return std::nullopt;
    return restarted;
}

} // namespace battleships::persistence
