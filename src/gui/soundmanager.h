#ifndef BATTLESHIPS_SOUNDMANAGER_H
#define BATTLESHIPS_SOUNDMANAGER_H

#include "preferences.h"
#include "types.h"
#include <QObject>
#include <array>
#include <cstdint>

class QSoundEffect;
class QMediaDevices;

namespace battleships::visual {

/**
 * @brief Own preloaded, reusable Qt Multimedia cues and an optional ocean loop.
 *
 * Missing audio devices and loading errors must never delay or prevent a
 * legal move. Delayed audio is invalidated on reset/mute/pause/shutdown.
 */
class SoundManager final : public QObject
{
    Q_OBJECT
public:
    /** @brief Presentation-only cue identifiers, independent of locale. */
    enum class Cue { Cannon, Splash, Explosion, Sinking, Sonar, Placement, Invalid,
                     Victory, Defeat, Ocean, Count };
    Q_ENUM(Cue)

    /** @brief Construct a silent controller; devices are queried only when enabled. */
    explicit SoundManager(QObject *parent = nullptr);

    /** @brief Apply master volume, enable/disable and optional ambience preferences. */
    void setPreferences(const preferences::AudioVisual &value);

    /** @brief Suppress/restore playback during modal management dialogs. */
    void setSuspended(bool suspended);

    /** @brief Cancel delayed cues and stop all one-shot audio, retaining ambience. */
    void clearTransient();

    /** @brief Play a short cue, if enabled; absence of hardware is harmless. */
    void play(Cue cue);

    /** @brief Present a legal shot with cannon, delayed outcome and optional final cue. */
    void acceptedShot(ShotOutcome outcome, std::optional<PlayerSide> winner, bool humanTurnNext);

    /** @brief Stop all effects permanently during window closure. */
    void shutdown();

    /** @brief Return true if a default audio output was detected. */
    [[nodiscard]] bool hasOutput() const noexcept { return output_; }

    /** @brief Return the currently applied preferences. */
    [[nodiscard]] preferences::AudioVisual currentPreferences() const noexcept { return settings_; }

signals:
    /**
     * @brief Report a requested audible cue (even if no device is available).
     * Used to verify event routing without assuming a physical sound device.
     */
    void cueRequested(Cue cue);

private:
    /** @brief Allocate and set sources once after detecting an audio device. */
    void ensureEffects();

    /** @brief Refresh device availability after hardware changes. */
    void refreshDevice();

    /** @brief Start/stop the ambient ocean loop according to current settings. */
    void updateAmbient();

    /** @brief Queue a cancellable visual-only sound request; never advances combat. */
    void later(int milliseconds, Cue cue);

    /** @brief Return true when playback is allowed by preferences and lifecycle. */
    [[nodiscard]] bool enabled() const noexcept;

    preferences::AudioVisual settings_{false,70,false,true};
    std::array<QSoundEffect *, static_cast<std::size_t>(Cue::Count)> effects_{};
    QMediaDevices *devices_ = nullptr;
    std::uint64_t generation_ = 0;
    bool suspended_ = false;
    bool closed_ = false;
    bool output_ = false;
};

} // namespace battleships::visual
#endif
