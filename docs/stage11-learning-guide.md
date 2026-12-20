# Stage 11 — Benchmarking and game management

## Experimental design

The benchmark uses the production strategy factory, not duplicated AI
algorithms. A strategy sees the same public TargetingView as normal play.
The headless executable can run thousands of games without UI delays.
Every shot is validated and every duel terminates on the normal rules.
Matching seed layouts and swapping player slots reduces confounding from
the deployment generator and first turn. Independent solo fleet trials
measure shots to sink a whole fleet, without stopping because a rival wins.

The Sample accumulator applies Welford's online mean and variance method.
Measure strategy calls using a monotonic steady clock; compute recorded
mean times by dividing accumulated times by the number of decisions.
The two-game paired blocks are used for the approximate confidence interval.
A benchmark should not be a brittle correctness test based on elapsed
time or a strategy's expected win rate; its smoke test checks invariants.
Review stage11-benchmark-report.md for measured results and limitations.

## JSON serialisation and validation

Saving the in-memory representation of a C++ class directly is fragile:
object layout, private internals and pointers are not a portable file format.
Instead the versioned JSON session contains ship types, origins and directions
for both fleets; each accepted shot's side and coordinate; current phase,
difficulty, match ID and completion timestamp; and textual MT19937 states.
The user-selected file is atomic via QSaveFile: write a temporary file and
commit on success, rather than truncating the last good checkpoint.

On resume, read into a separate candidate; reject unsupported schema, invalid
geometry, repeated/out-of-turn/after-win shots, inconsistent phase, unknown
difficulty and invalid RNG state. The normal GameEngine placement and fire
APIs recreate damage, winner, next turn and public history. The live game
is replaced only when the candidate is valid. Do not render the saved
opponent's entire fleet during combat. The CPU's last-decision view is
reconstructed by observing the candidate before the latest accepted AI shot.

The RNG stream states are saved so an unfinished computer turn continues
from the correct state on the same standard-library implementation.
The C++ standard library textual format and random distribution mapping
may differ between toolchains; incompatible states are rejected instead of
silently reseeding. Same-fleet restart clears history and damage, creates
a fresh attempt ID, and continues the separate RNG stream. Transient hover
preview, selected ship, tooltips and open inspector windows are not saved.
The pending turn is resumed with the normal delay, not the prior remaining
milliseconds.

## Preferences and statistics

Per-user settings use QSettings INI format; the last explicitly chosen
difficulty is stored alongside the existing language setting. Resuming a
game restores its own immutable difficulty without overwriting that
preferred difficulty. New Game retains the current level, as before.

The separate history JSON, beside the settings file, stores records only
for completed games, derived from accepted shot history. A unique ID ensures
that resuming an older save of the same attempt cannot count repeated
completions. Restart and New Game create new IDs. The first recorded result
for an attempt remains authoritative even if an earlier checkpoint is
later replayed to a different result. A process lock protects the
read-modify-write operation across application instances; a malformed file
is not overwritten. Aggregate statistics are calculated from the records
rather than maintaining redundant counters. Blank statistics mean there
is no denominator (no games or no wins).

Files are bounded at 8 MiB to avoid unbounded input. Save files include
hidden fleet placement information and are intended for trusted local
play, not anti-cheat or tamper-proof storage. This stage implements explicit
Save/Resume, not crash autosave. If saving a history result fails, retry
by reopening the History dialog while the completed match remains active,
or by reopening a previously saved finished match.

## Further exercises

1. Save a partially placed fleet, choose New Game and resume it.
2. Save an active battle and close/reopen the program; check the current
   turn and previous moves.
3. Try malformed JSON and check that existing game state is retained.
4. Restart a battle and verify both original fleet geometries and zero shots.
5. Run the benchmark on the target computer and compare Release and Debug.
6. Examine how the paired-block analysis differs from comparing unpaired
   win rates, and design an ML experiment with held-out layouts.
