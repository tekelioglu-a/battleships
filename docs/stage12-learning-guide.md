# Stage 12 — Audiovisual enhancements

**Learning objective:** Qt resources, custom painting, animation, multimedia,
nonblocking event-driven programming, and persistent accessibility preferences.

## Why separate presentation from the engine?

A placement or shot is validated and committed by GameEngine exactly as in
Stage 11. Only then does MainWindow send its public result to the relevant
BoardWidget and SoundManager. No animation or audio callback changes the
board, decides a shot, consumes an engine RNG, or schedules the computer turn.
This makes the treatment of a legal shot independent of graphic/audio fidelity.

```text
Mouse click or AI target
       |
       v
GameEngine::fire  ---- rejected ----> status + optional invalid cue
       |
     accepted
       |
       +--> refresh read-only board snapshots and public history
       +--> BoardWidget::showShot --> VisualEffects --> QPainter
       +--> SoundManager::acceptedShot --> QSoundEffect / QTimer
       +--> existing computer-turn scheduling (independent)
```

## Where the new code lives

| Module | Responsibility |
|---|---|
| resources/audiovisual.qrc | Compile original PNG and WAV files into Qt resources. |
| tools/generate_audiovisual_assets.py | Reproduce the original procedural artwork and synthesized audio. |
| src/gui/visualassets.* | Cache artwork once and derive darkened sunk hulls. |
| src/gui/visualeffects.* | Drive short interpolations with QVariantAnimation; limit simultaneous effects. |
| src/gui/fleetstrip.* | Draw the canonical fleet portraits and deployment/sunk states. |
| src/gui/soundmanager.* | Reuse QSoundEffect instances, handle mute, output changes and delayed cues. |
| src/gui/audiovisualdialog.* | Edit preferences in one modal dialog; cancellation leaves settings untouched. |
| src/persistence/preferences.* | Store the four independent preferences in QSettings. |
| src/gui/boardwidget.* | Paint the cached artwork, rotate ship hulls, preserve permanent marks. |
| src/gui/mainwindow.* | Dispatch accepted game events, manage presentation lifecycle. |

## Painting and timing

A QPixmap is decoded once instead of reading a PNG at every repaint.
The painter scales the sprite into the placed cells. For a vertical ship
it rotates the same sprite by 90 degrees; there is no second artwork set.
The enemy view still receives only a TargetingView until final reveal.
Roster icons show only public identities and announced losses.

QVariantAnimation emits valueChanged as time passes, scheduling QWidget
updates without sleeping on the GUI thread. Placement fade lasts 200 ms.
Shot animations include a 200 ms targeting pulse, followed by a miss
splash (600 ms total), hit impact (700 ms), or sinking smoke (1100 ms).
Final victory/defeat badges last 1200 ms. The gold latest-shot brackets,
white miss dots, orange hit crosses and white sunk crosses are permanent.
At most 12 effects per board remain active; old effects can be dropped
without losing the authoritative result. Reduced motion disables effects,
not game feedback.

## Sound and persistence

Qt Multimedia's QSoundEffect is suitable for short reusable WAV clips.
The controller requests cannon fire immediately after an accepted shot,
the corresponding result at 200 ms, and a turn or final cue when applicable.
The ambient loop is independently optional and uses 22% of master volume.
If no device is available, or a cue has not loaded, gameplay continues.

The preference dialog temporarily pauses the existing AI timer and stops
transient effects. Closing or replacing a session invalidates outstanding
audio requests; old shots are never replayed on resume. A generation counter
lets delayed timers harmlessly discard outdated callbacks.

The same per-user INI format from Stage 11 receives:
```ini
[audio]
enabled=true
volume=70
ambient=false

[visual]
animations=true
```
The existing language and difficulty groups are untouched. Presentation
preferences are global to the user and not placed in saved game JSON.

## Exercises for the learning programmer

1. Locate the accepted-shot branch and trace the data path from the engine
   to the sound and animation controllers.
2. Disable animation and compare a seeded match's saved RNG states and shot
   history. They are identical to a match played with animation.
3. Switch languages and inspect the audio/visual dialog. Add an ID to both
   TS catalogs, rebuild, and run the catalog regression.
4. Set the sound level to zero; verify that legal shots continue and that
   the audio manager emits no new cue requests.
5. Build the isolated model with `BATTLESHIPS_BUILD_GUI=OFF`; no Qt
   Multimedia or graphical resources are required.

Stage 12 is one release, not a sequence of independent substages.
