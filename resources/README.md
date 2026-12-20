# Stage 12 original audiovisual resources

All artwork and synthesized sound cues in this directory were created for
this project. No commercial game's assets, recordings, logos or third-party
asset downloads were used. The source generator is
`tools/generate_audiovisual_assets.py` (Python 3 with Pillow and NumPy).
It is optional and not required to build or play; the generated assets are
already included. Run from the project root with `python3 tools/generate_audiovisual_assets.py`
if you wish to regenerate the collection.

- `graphics/ocean.png`: subtle water texture.
- `graphics/ships/`: carrier, battleship, cruiser, submarine and destroyer.
  Each transparent PNG has the same height and width proportional to its
  fleet length. The GUI rotates the artwork for vertical placement.
- `graphics/effects/`: splash, impact and smoke textures.
- `sounds/`: ten PCM WAV files (44.1 kHz, signed 16-bit mono), including
  the original optional ambient ocean loop. They contain synthetic cues,
  not recorded real weapon sounds or copyrighted music.

The Qt resource manifest `audiovisual.qrc` embeds all assets in the
desktop application under `:/av/`. There is no external asset path or
play-time dependency on the generator. Resource files should normally stay
in Git together with the manifest and source generator.
