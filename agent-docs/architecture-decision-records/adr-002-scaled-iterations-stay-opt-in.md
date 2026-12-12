# ADR-002: Scaled iterations stay opt-in

**Status:** accepted, 2026-12-10

## Context

- BandageNG's quality presets fix FMMM's iterations whatever the graph's size,
  so long chains with few points stay curled into C and S shapes.
- The spike on branch `spike/fmmm-quality` (ad9cff2, `scripts/quality-lab/`)
  scored layouts on 13 cuts dumped from bandage-core's pipeline, at 5 seeds
  each, with and without the reference seeds. The results are in
  `native/README.md`, "Scaled iterations".
- The iteration budget was the only lever that paid. Exact repulsion, the best
  of several seeds, and stress majorization after or instead of FMMM gave no
  gain, or put kinks at every link.
- The gains depend on the seeds:
  - Without seeds, stress falls to 0.1–0.9x the preset's and long chains come
    out straight.
  - With seeds it falls only to 0.75–1x, and more iterations pull the reference
    a few degrees further from its seeds.
- Rendered through bandage-core's figure CLI, `'scaled'` visibly helped only the
  reference-less assembly graph. AMY1 drew worse, and the other 11 anchored cuts
  drew the same.

## Decision

- `iterations: 'scaled'` sizes the iteration budget by the graph's layout
  points. The default, `'bandage'`, keeps BandageNG's presets and every drawing
  as it was. Any other value throws.
- bandage-core sends `'scaled'` only for a graph with no reference, and leaves
  it out for an anchored one.
- Iteration budgets are not tuned further for anchored graphs.

## Consequences

- Under `'scaled'`, quality 2 to 4 draw the same picture below about 2,800
  points: there the quality only sets a time budget.
- The budget counts the whole graph, so a small component added to a graph near
  its budget changes the iterations of every component.
- Anchored figures, the main use, are unchanged by this option.
