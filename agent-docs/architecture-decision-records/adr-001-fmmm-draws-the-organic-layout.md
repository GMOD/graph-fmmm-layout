# ADR-001: FMMM draws the organic layout

**Status:** accepted, 2026-12-10

## Context

- bandage-core offers two force engines for a reference-anchored pangenome
  graph: this one (OGDF's FMMM, as BandageNG runs it) and
  `@jbrowse/graph-stress-layout`.
- On 2026-12-10 a spike held the reference's seeded nodes on their line at every
  FMMM level (see [ADR-003](adr-003-seeds-steer-only-the-coarsest-level.md)). On
  7 of 13 anchored examples the reference came out clearly straighter, and small
  bubbles opened less.
- The owner's reaction to those renders: they "feel significantly less organic
  which is not ideal in some ways", "the organic flow of bandage-style fmmm is
  important", and the stress layout "is normally the more-forced-linear layout".

## Decision

- This engine draws Bandage's organic look: loops round beside the reference, a
  reference that may wave, and bubbles open on both arms.
- A reference held straight belongs to the stress layout. This engine does not
  hold one.
- A change that steers FMMM towards the reference may fix the coarse shape (a
  large curl, a ring, a tilt), but it must leave the local shape free. A change
  that flattens bubbles or rules the line straight is rejected, even where it
  scores better.

## Consequences

- A reference-anchored FMMM figure can bend where a stress figure of the same
  graph runs straight. bandage-core straightens the overall direction after the
  layout (`orientToReference`), not inside it.
- Every layout change is judged on figures rendered through bandage-core at
  reading size, not on stress or crossing counts.
