# ADR-003: Seeds steer only the coarsest level

**Status:** accepted, 2026-12-11

## Context

- Any seed switches FMMM to `KeepPositions`, but FMMM reads the seeds only at
  its coarsest multilevel graph, about 50 points (`minGraphSize`).
  `Multilevel::create_suns_and_planets` puts each coarse sun at its seed, and
  `Multilevel::find_initial_placement_for_level` places each finer planet and
  moon from its sun and neighbours, never from its own seed. bandage-core's
  seeds (`layout/referenceSeeds.ts`: the reference at y = 0, every other node 30
  units per step away from it) therefore reach the result only as a coarse
  sketch, and bandage-core corrects the result afterwards with its seed stretch,
  `orientToReference` and `heldApart`.
- The spike on branch `spike/seed-fidelity` (9a23b2f) patched the vendored
  `FMMMLayout.cpp` behind an `experiment` options map, to carry the seeds down
  every level. Every variant was rendered through bandage-core's figure pipeline
  on 15 loci: the 13 anchored examples (yeast, CFH, chr1 paths, KIV-2, MHC class
  II in two cuts, AMY1 in two cuts, E. coli rGFA, HBB, GAP571, chrY palindrome,
  RHD) plus C4 and KIR from the HPRC layout-lab list. Each variant ran at 32
  FMMM seeds, against a control that shuffled the node and link order.
- Each locus draws one to four distinct pictures. Six (both AMY1 cuts, C4, E.
  coli, HBB, GAP571, chrY) draw one picture at every seed, and most others
  differ mainly by mirror flips. The shuffled control moves 4–5 of 32 seeds
  between pictures, so a smaller shift is noise.

## Options tried

- **Hold the reference at every level** (`pin: 1`): after each level's placement
  and each move, set each seeded reference node's y back to 0. At one seed, 7 of
  13 examples came out straighter. It also ruled the reference straight and
  flattened small bubbles, which
  [ADR-001](adr-001-fmmm-draws-the-organic-layout.md) rejects. RHD folded over
  itself wherever links join distant reference nodes. An order constraint on x
  (`pingap`) and seeded lengths for reference-to- reference links (`reflen`) did
  not fix RHD.
- **Hold only at the coarser half of the levels** (`pin: 1, pinlevels: 0.5`). At
  one seed it looked better on 4 of 13 examples. At 32 seeds:
  - It flattened and ruled straight RHD, CFH, chr1 paths and yeast on all 32
    seeds. CFH's 84.7 kb deletion bubble, an open U today, collapsed into a
    tangle on the line.
  - Its only gain beyond the noise: KIV-2's reference bent into a V on 0 seeds,
    against 3 today and 7 in the control.
- **A weak pull at every level**: jittery at strength 0.005, flat at 0.02.
- **Single-level FMMM from the seeds**: the reference stayed straight, long
  insertions stayed crumpled, and the layout took 2–3.5x as long.
- **Place each level from the seeds, without holding them** (`seedplace`,
  `seedplaceref`): after OGDF's placement, move each node towards its galaxy's
  coarse position plus its seed offset from its sun, with the offset scaled by
  the ratio of the level's spread to the seeds' spread (0.47 on RHD to 1.64 on
  MHC). The forces then ran free. Layout time was unchanged or 10–30% shorter.
  - Reference nodes only: the counts of each picture matched today's. The
    reference zig-zagged on RHD at all 32 seeds, and HBB, GAP571 and chrY turned
    wavy.
  - All nodes, at full strength: yeast's insertion and RHD crumpled. At half
    strength the counts matched today's, with less crumpling.
  - The offsets are applied in the global frame, so where the coarse drawing
    curves, children land across the curve and fold, and the forces do not undo
    it. Rotating each offset into its sun's local frame was not tried.

## Decision

- The engine passes the seeds to FMMM as starting positions and nothing more: it
  neither holds seeded nodes nor places finer levels from them.
- The `experiment` options map, the pin and the seed placement stay on the spike
  branch and do not land.

## Consequences

- An anchored FMMM figure keeps its organic local shape. The seeds decide only
  its coarse layout and which of a locus's few pictures FMMM draws.
- bandage-core keeps its corrections after the layout. The defects readers see
  in anchored figures, loops and deletion arcs laid across the reference, are
  fixed there, in the seeding and the steps after the layout, not in this
  engine.
- Reopen this only with a new mechanism, such as seed offsets in each sun's
  local frame. Judge it at 32 seeds against a shuffled-order control, on
  rendered figures.
