# Stage 10 — Placement-count targeting heatmap (v0.10.0)

## 1. The objective

Stage 9 implemented Hard's combinatorial targeting strategy. Stage 10
retains the decision policy and makes it observable, adding independent
placement totals and mathematical tests. This distinguishes the rule for
choosing a shot from the presentation that explains its choice.

## 2. Count possible placements before any shots

For an N by N board, a vessel of length L has N(N-L+1) horizontal and
the same number of vertical placements. The count per identity is therefore
2N(N-L+1), provided L is at least two.

For our N = 10 fleet:

| Identity | Length | Possible placements |
|---|---:|---:|
| Aircraft carrier | 5 | 120 |
| Battleship | 4 | 140 |
| Cruiser | 3 | 160 |
| Submarine | 3 | 160 |
| Destroyer | 2 | 180 |
| Total | | 760 |

These are independent hypothetical vessel placements, not 760 arrangements
of the complete five-ship fleet. Cruiser and submarine have the same length
but are distinct identities.

The corner A1 can be covered by two placements per vessel (horizontal and
vertical starting at that corner), so its total count is 10. At central
E5, each length L vessel can occupy the cell in L positions horizontally
and L vertically, giving 2(5+4+3+3+2) = 34. Summing the coverage over every
square on the empty board gives 120*5 + 140*4 + 160*3 + 160*3 + 180*2 = 2480.

## 3. Eliminate incompatible placements

For each remaining identity enumerate all in-bounds origins and both axes.
Reject a hypothetical vessel if it covers a Miss or Sunk square. A wholly
Hit vessel is also incompatible with being unsunk: the game would have
announced its destruction. A compatible window must therefore contain at
least one untested (Unknown) cell.

One compatible placement adds one point to each Unknown square it covers.
When one or more unresolved Hits intersect a placement, it also contributes
one point to each of its Unknown squares in a separate hit-supporting map.

Confirmed sunk geometry and identities are public. An adjacent Unknown
square is not excluded merely for touching a sunk vessel; touching is legal.
No party can inspect a hidden opponent hull through these maps.

## 4. Which score determines a shot?

Use the hit-supporting map if it has any positive count. Otherwise use the
all-compatible map. Then choose among the highest-scoring remaining Unknown
cells, breaking equal scores with the existing uniform random selection.
A zero score is still eligible if there are no better untested candidates.

For instance, in the screenshot produced from a real Hard battle, the
computer observed a hit at D7. The model calculated 692 compatible
placements overall, of which 32 intersected unresolved hits. The top
hit-supporting scores were D6 and E7, both 12; the actual selected target
was D6. The screenshot retains that pre-shot view, not the observations
after the selected shot had already been applied.

## 5. Inspect the actual calculation

1. Choose Settings > Difficulty > Hard.
2. Deploy and start battle.
3. Open Settings > Computer targeting heatmap.
4. Select Current observations or Last computer decision.
5. Select Active targeting score, All compatible placements or
   Hit-supporting placements.

The inspector displays the exact integer counts, not an approximate color
mock-up. Pale blue means lower displayed count; dark blue means higher.
The current maximum is printed with the scale, so colours in different
maps need not mean the same numerical count. Each unshot-cell tooltip
shows all, hit-supported and active scores. M, H and S mark tested cells.
An asterisk marks the actual accepted computer shot in the historical view.

The live view is derived from the computer's public targeting observation
of the human fleet and not from the human's targeting view of the computer's
fleet. The inspector accepts only a copy of TargetingView and, for historical
review, an already accepted coordinate. It does not consume RNG or send
commands to the engine. It may be closed/reopened, left open during play
or reviewed after game over; New Game clears its snapshots.

## 6. Mathematical verification

The production code enumerates all individual origins. The independent
test oracle instead decomposes each row and column into maximal contiguous
runs of allowed states. A run of R cells contributes max(0,R-L+1)
windows of length L.

For each unsunk identity:

- All compatible windows = Unknown-or-Hit windows minus all-Hit windows.
- Hit-supporting windows = compatible windows minus all-Unknown windows.

The oracle exhausts all 3^6 = 729 patterns of Unknown/Hit/Miss on a
six-cell run, in both axes. It also verifies live board observations
through seeded complete games. Stage 9's independent per-cell score
oracle is retained. The GUI regression compares every displayed number
with reference analysis and verifies the actual selected shot.

## 7. Probability versus the heuristic

The counts are exactly computed under the independent-placement rule, but
they are not exact posterior occupation probabilities. Full joint fleet
enumeration would constrain all surviving placements simultaneously,
require them to explain the whole set of known hits, avoid overlapping
hypothetical ships, and use a specified probability distribution of complete
fleet layouts. Stage 10 intentionally retains the existing explainable
placement-count policy rather than claiming optimal Bayesian play.

The color ramp divides by the maximum for visual comparison only. A displayed
count of 12, or a dark blue cell, does not mean a 12% or 100% hit probability.
A zero hit-support score can coexist with positive all-compatible coverage.

## 8. Suggested exercises

- Derive the initial count of 760 and the central count of 34.
- Predict what happens to the corner after a miss; exactly 10 hypothetical
  placements disappear from the all-compatible total.
- Compare the all-compatible and hit-supporting maps before and after a hit.
- Inspect a sinking and explain why only the announced identity is removed.
- Repeat the Stage 10 headless tests and compare a run-count oracle result
  with individual window enumeration.

Run `battleships_regression_tests --suite stage10` in a clean core/AI build or
`ctest --test-dir build-debug -R '^stage10_' --output-on-failure`.
