#include "soundmanager.h"
#include "visualassets.h"

#include <QAudioDevice>
#include <QMediaDevices>
#include <QSoundEffect>
#include <QTimer>
#include <QUrl>
#include <algorithm>

namespace battleships::visual {
namespace {
constexpr auto index(SoundManager::Cue cue) { return static_cast<std::size_t>(cue); }
constexpr std::array<const char *, index(SoundManager::Cue::Count)> files{{
    "cannon", "splash", "explosion", "sinking", "sonar", "placement", "invalid",
    "victory", "defeat", "ocean"}};
}

SoundManager::SoundManager(QObject *parent) : QObject(parent)
{
    setObjectName(QStringLiteral("soundManager"));
    initializeResources();
}

bool SoundManager::enabled() const noexcept
{
    return settings_.sound && settings_.volume > 0 && !suspended_ && !closed_;
}

void SoundManager::setPreferences(const preferences::AudioVisual &value)
{
    settings_ = value;
    settings_.volume = std::clamp(value.volume, 0, 100);
    if (!enabled()) clearTransient();
    // Do not touch the audio backend in muted/offscreen seeded tests.
    if (enabled() && !devices_) {
        devices_ = new QMediaDevices(this);
        connect(devices_, &QMediaDevices::audioOutputsChanged, this, &SoundManager::refreshDevice);
        refreshDevice();
    } else if (enabled() && output_) {
        ensureEffects();
    }
    for (std::size_t i = 0; i < effects_.size(); ++i) {
        if (effects_[i]) {
            const float master = static_cast<float>(settings_.volume) / 100.0f;
            effects_[i]->setVolume(i == index(Cue::Ocean) ? master * .22f : master);
        }
    }
    updateAmbient();
}

void SoundManager::refreshDevice()
{
    output_ = !QMediaDevices::defaultAudioOutput().isNull();
    if (!output_) {
        clearTransient();
    } else if (enabled()) {
        ensureEffects();
        // Rebind to the current default device after unplug/replug.
        for (auto *effect : effects_) {
            if (effect && effect->audioDevice() != QMediaDevices::defaultAudioOutput())
                effect->setAudioDevice(QMediaDevices::defaultAudioOutput());
        }
    }
    updateAmbient();
}

void SoundManager::ensureEffects()
{
    if (!output_ || effects_.front()) return;
    for (std::size_t i = 0; i < files.size(); ++i) {
        auto *effect = new QSoundEffect(this);
        effect->setObjectName(QString::fromLatin1(files[i]));
        effect->setSource(QUrl(QStringLiteral("qrc:/av/sounds/%1.wav").arg(QString::fromLatin1(files[i]))));
        const bool ocean = i == index(Cue::Ocean);
        const float master = static_cast<float>(settings_.volume) / 100.0f;
        effect->setVolume(ocean ? master * .22f : master);
        effect->setLoopCount(ocean ? QSoundEffect::Infinite : 1);
        effects_[i] = effect;
        if (ocean) {
            // If the optional loop was selected before loading completed,
            // start only after QSoundEffect reports a ready source.
            connect(effect, &QSoundEffect::statusChanged, this, &SoundManager::updateAmbient);
        }
    }
}

void SoundManager::updateAmbient()
{
    auto *ambient = effects_[index(Cue::Ocean)];
    if (!ambient) return;
    if (enabled() && output_ && settings_.ambient && ambient->status() == QSoundEffect::Ready) {
        if (!ambient->isPlaying()) ambient->play();
    } else {
        ambient->stop();
    }
}

void SoundManager::setSuspended(bool suspended)
{
    suspended_ = suspended;
    if (suspended) {
        clearTransient();
        updateAmbient();
    } else {
        setPreferences(settings_);
    }
}

void SoundManager::clearTransient()
{
    ++generation_;
    for (std::size_t i = 0; i < index(Cue::Ocean); ++i)
        if (effects_[i]) effects_[i]->stop();
}

void SoundManager::play(Cue cue)
{
    const auto i = index(cue);
    if (!enabled() || i >= index(Cue::Ocean)) return;
    emit cueRequested(cue);
    auto *effect = effects_[i];
    // A loading/error/no-device state silently drops the short cue rather
    // than playing it late or blocking. No gameplay branch depends on sound.
    if (output_ && effect && effect->status() == QSoundEffect::Ready) effect->play();
}

void SoundManager::later(int milliseconds, Cue cue)
{
    if (!enabled()) return;
    const auto generation = generation_;
    QTimer::singleShot(milliseconds, this, [this, generation, cue] {
        if (generation == generation_) play(cue);
    });
}

void SoundManager::acceptedShot(ShotOutcome outcome, std::optional<PlayerSide> winner, bool humanTurnNext)
{
    Cue result;
    switch (outcome) {
    case ShotOutcome::Miss: result = Cue::Splash; break;
    case ShotOutcome::Hit: result = Cue::Explosion; break;
    case ShotOutcome::Sunk: result = Cue::Sinking; break;
    default: return; // A rejected shot must never sound like a valid shot.
    }
    play(Cue::Cannon);
    later(200, result);
    if (winner) later(600, *winner == PlayerSide::Human ? Cue::Victory : Cue::Defeat);
    else if (humanTurnNext) later(500, Cue::Sonar);
}

void SoundManager::shutdown()
{
    closed_ = true;
    clearTransient();
    updateAmbient();
}

} // namespace battleships::visual
