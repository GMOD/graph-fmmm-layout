# Bandage layout engine

- `native/` holds the C++ port of Bandage's FMMM layout (OGDF), about 900 lines:
  the graph model, the OGDF wiring and the Emscripten bindings. We keep it in
  this repo rather than a BandageNG checkout so that a change to the layout is a
  reviewable diff here. The port started in
  https://github.com/cmdcolin/BandageNG-web (`bandage-layout-js/`). See
  [Differences from BandageNG](#differences-from-bandageng)
- `vendor/ogdf` holds OGDF `elderberry-202309` with
  `vendor/ogdf-emscripten.patch` and `vendor/ogdf-fmmm-speed.patch` applied. See
  [Vendored OGDF](#vendored-ogdf)

## Differences from BandageNG

The layout comes from `layout/graphlayoutworker.cpp` in
<https://github.com/asl/BandageNG>, which has not changed since 2024-07-31
(checked against v2026.9.1). `native/src/graphlayout.cpp` keeps its structure
and function names, so the two files diff side by side. `configure` is
BandageNG's `FMMGraphLayout::init`, and BandageNG's
`calculateBoundingRectanglesOfComponents`, dead behind `#if 0`, is gone. The
FMMM quality presets, the component rotation and the MAAR packing are unchanged.
FMMM drops self-loops and merges parallel edges, so which of those each side
adds (a hairpin on a one-segment node, BandageNG's reverse-complement edges in
double mode) does not move the layout. Everything else that differs is listed
here.

### Changed behavior

- **Deterministic seed.** BandageNG seeds FMMM from `clock()` with
  `InitialPlacementForces::RandomTime`, so each force-directed run draws a
  different picture. We seed from `LayoutSettings::randomSeed` (default 1,
  option `seed`) with `RandomRandIterNr`, which is the placement mode that reads
  the seed
- **Strands.** BandageNG holds two nodes per segment (`1+` and `1-`), lays out
  one of each pair and gives the other the same points reversed. An edge from a
  node that was not laid out attaches to its reverse complement's other end. We
  hold one node per id the caller sends and return points only for those ids. An
  edge's `fromStrand`/`toStrand` pick the end instead (`leavesStart` and
  `entersEnd` in `graph.h`). An id that does not end in `+` or `-` ignores the
  strands. See [Seeds and strands](#seeds-and-strands)
- **Linear layout upstream nodes.** A node starts to the right of the furthest
  last point among its upstream nodes already placed, or after the node placed
  before it when none is. A link's ends say which side is upstream: where it
  joins one node's end to another's start, the node whose end it joins; where it
  joins two ends or two starts, as an inversion does, the node placed first.
  BandageNG's linear layout places `N+` after the nodes whose end joins its
  start and skips the rest, so a link reads differently written from the other
  strand. It also starts from the first link it lists: placed, that node's last
  point replaces the running position, even left of the node before; not placed,
  the node before sets a floor, so a self-loop listed first moves a node.
  `src/linearLayout.test.ts` pins an inversion bubble whose links are written
  both ways, and a self-loop
- **Linear layout step.** Two nodes that would start at the same place are
  stacked `edgeLength` apart. We step at least 0.01, the precision the places
  are compared at, where BandageNG never ends at an `edgeLength` of 0
- **Linear layout sort.** BandageNG sorts numerically only when every name is a
  number; one non-numeric name sorts the whole graph alphabetically,
  case-insensitively and locale-aware, so `10` lands before `9`. We sort in
  natural order, with a stable sort: each name is read as alternating runs of
  digits and other bytes and compared run by run, a run of digits by its value
  (then by its length, so `7` comes before `007`) and before any other run,
  other runs by bytes, and a name that is a prefix of another first. So `9`
  comes before `10`, minigraph's `s2` before `s10`, and bandage-core's run names
  keep reference order around a plain number: `1910380` before
  `1910381~1910735`, `1898238~…` before `11487193~…`. Sorting plain numbers
  first started `1910380` and the reference after it at the front of the
  drawing, which folded the reference at RHD. Both strip the last character of
  the id before sorting, even from an id with no sign.
  `src/linearLayout.test.ts` pins RHD, a chain of run names and an rGFA chain
- **Order.** We build the OGDF graph and return nodes in input order, and the
  order moves the layout: the same graph with its nodes or its edges reversed
  lays out differently. The linear layout sorts the nodes, so only its edge
  order counts, unless two ids differ only in their last character. bandage-core
  sorts edges for this (`canonicalEdgeOrder`). BandageNG builds from a hat-trie
  of nodes and a hash set of edge pointers, and returns nodes in hash-map order.
  `src/fmmmLayout.test.ts` and the `rev nodes` and `rev edges` rows of
  `scripts/layout-digest.mjs` pin this

### Added

- **Seeds.** A node with `x`/`y` starts its chain there, and any seed switches
  FMMM to `KeepPositions`. BandageNG uses `KeepPositions` only for the linear
  layout. Unseeded nodes in a seeded graph start at the origin, and the linear
  layout ignores seeds
- **`rotateComponents: false`.** Turns off FMMM's 50-step component rotation and
  its tip-over, skips the rotation in `reassembleDrawings`, and packs with
  `TipOver::None`. BandageNG always rotates
- **`iterations: 'scaled'`.** BandageNG's quality presets fix FMMM's iteration
  counts whatever the graph's size, which stops a small graph before its long
  chains unfold, so they curl into C and S shapes. With `'scaled'`, quality 1–4
  buys a budget of layout points times iterations instead: 10⁶ at quality 2,
  doubling per step, which a preset spends on about 20,000 points. A smaller
  graph spends the rest on fine tuning up to 60, then fixed iterations up to
  240, then fine tuning up to 120, with `nmPrecision` at most 4. A graph at or
  over budget, quality 0 and the linear layout keep the preset. See
  [Scaled iterations](#scaled-iterations). The default, `'bandage'`, always
  keeps the presets. The engine reads any other value as `'bandage'`, and
  `fmmmLayout` throws on it, since a `throw` in `native/` aborts the module

### Removed

- **Qt.** No `QtConcurrent`: components are laid out one after another on one
  thread, where BandageNG runs one task per component. No cancel. Points are a
  plain `Point`, not `QPointF`
- **Global settings.** BandageNG reads `g_settings`; we take a `LayoutSettings`
  per call, and the caller computes `nodeLengthPerMegabase`
- **Filtering.** BandageNG skips nodes and edges that are not drawn, and edges
  of type `JUMP` or `EXTRA_LINK`. We lay out every node and edge we are given,
  so the caller filters. An edge naming an unknown id is dropped, and a repeated
  id replaces the earlier node

### Defaults

BandageNG's defaults come from `program/settings.cpp`. bandage-core passes its
own value for every setting here but `aspectRatio`, and `iterations` for an
anchored graph (`engineRequest` in `pipeline.ts`). With its defaults, that
matches BandageNG except for `componentSeparation` and, on an anchored graph,
`nodeSegmentLength` and `seed`: it draws up to eight seeds and keeps the one
that crosses least (its `layout/fewestCrossings.ts`). It derives
`nodeLengthPerMegabase` with the same auto rule as BandageNG
(`layout/drawnScale.ts`). Its other `bubbleSpread` values, which a caller must
ask for, replace that rule with a power law, so drawn node length is no longer
proportional to bp.

| Setting                 | BandageNG                                           | here        | bandage-core                                                                   |
| ----------------------- | --------------------------------------------------- | ----------- | ------------------------------------------------------------------------------ |
| `quality`               | 2                                                   | 1           | 2                                                                              |
| `nodeLengthPerMegabase` | auto: mean drawn node length 40, total at least 500 | 1000        | BandageNG's auto                                                               |
| `minimumNodeLength`     | 5                                                   | 1           | 5                                                                              |
| `edgeLength`            | 5                                                   | 1           | 5 × `spacing`, default 1                                                       |
| `nodeSegmentLength`     | 20                                                  | 1           | 20, or 4 px of an anchored figure if longer, 1 px where most nodes are under 4 |
| `componentSeparation`   | 50                                                  | 15          | 15                                                                             |
| `aspectRatio`           | the view's width / height (GUI), 1.333333 (CLI)     | 1.333333    | not sent: 1.333333                                                             |
| `iterations`            | fixed by quality                                    | `'bandage'` | `'scaled'` with no reference, else not sent                                    |

## Scaled iterations

![Three HPRC cuts laid out with the Bandage preset at quality 2, and with 'scaled' at quality 2 and 3](../img/scaled-iterations.png)

The figure lays out three cuts with their seeds stripped, at seed 1, in wasm:
the GAP571 bubble chain (155 layout points), AMY (5,161) and C4 (20,465). At
quality 2, `'scaled'` unfolds the first two. C4 is at or over budget at both
qualities, so it draws as each quality's preset: the untangling at quality 3 is
the preset's own.

Measured on 2026-12-10 in wasm, on 13 cuts dumped from bandage-core's own
pipeline (HPRC, odgi, vg, pggb and an E. coli assembly), 5 seeds each, seeded as
bandage-core sends an anchored graph and with the seeds stripped. Exact
repulsion, the best of several seeds, and stress majorization after or instead
of FMMM were measured and ruled out: no gain, or kinks at every link. Medians
against the quality 2 preset:

| Layout points  | Crossings  | Overlapping points | Time        |
| -------------- | ---------- | ------------------ | ----------- |
| under 1,000    | 0.5–1x     | 0–2, then none     | under 0.8 s |
| 5,000–9,000    | 0.5–0.9x   | 0.15–0.7x          | 2–3 s       |
| 9,000–15,000   | 0.95–1.05x | 0.1–0.95x          | 2–3 s       |
| 20,000 or more | unchanged  | unchanged          | unchanged   |

- Without seeds, stress falls to 0.1–0.9x, most on the most linear graphs: long
  chains the preset leaves curled into C and S shapes come out straight.
  `src/fmmmLayout.test.ts` pins this on a 30-node chain. With seeds it falls
  less, to 0.75–1x, since the seeds already state the shape
- No seed of any graph drew worse than twice its preset's median stress
- More fixed iterations pull a seeded backbone a little further from its seeds:
  a few degrees of turn, and up to 1.4x the residual of a similarity fit to the
  seeds
- From 9,000 to 20,000 points, quality 3's and 4's presets already get most of
  what `'scaled'` gets at those qualities: against the quality 2 preset on
  MICB-KIR, the quality 3 preset draws 0.77x the crossings and 0.15x the
  overlapping points, and `'scaled'` 0.71x and 0.11x
- Below about 2,800 points every quality from 2 to 4 reaches the 240 and 120
  caps, so they draw the same: the quality is a time budget
- The budget counts the whole graph, so a small component added to a graph near
  its budget changes every component's iterations
- Times are wall time with four layouts running at once, so read them as ±30%

## Rebuilding `src/bandage-layout.js`

`pnpm build:wasm` (`scripts/build-wasm.sh`) compiles `native/` with
`-sSINGLE_FILE=1`, which embeds the wasm as base64. The output,
`src/bandage-layout.js`, is a self-contained ES module with no imports, so
esbuild leaves it alone and a consumer can load it as a lazy chunk.

- The build needs the Emscripten SDK installed and downloads nothing. It
  compiles the vendored OGDF to `libOGDF.a` and links the engine against it
- A build from scratch takes about four minutes on 16 cores, and seconds once
  `libOGDF.a` exists. The script reconfigures OGDF when its compiler flags
  change, and otherwise recompiles only the OGDF sources that changed
- `OGDF_DIR` points the script at another OGDF tree, for testing an upstream
  bump
- `pnpm build` needs no OGDF, because it copies the committed engine
- On 2026-08-13, rebuilding OGDF under emcc 6.0.6 in place of a `libOGDF.a` from
  October 2025 moved no coordinate in any of the 90 cases of
  `scripts/layout-digest.mjs`. Run the digest to check again

## `pnpm test:wasm`

`scripts/smoke-wasm.mjs` loads the committed artifact and lays out small graphs.
It checks that:

- The file runs, since a reformatter such as `oxlint --fix` or oxfmt corrupts
  its minified glue
- The layout is deterministic, with the seed fixed at
  `LayoutSettings::randomSeed` and overridable per call by the `seed` option.
  Upstream FMMM seeded its initial placement from `clock()`, which moved about
  2% of the pixels in every force-directed screenshot between regens
- The linear layout draws a graph whose segment names are not integers, such as
  a minigraph rGFA's `s1`. `determineLinearNodePositions` is the only code that
  reads a segment's name, and only `linearLayout` reaches it

## Verifying a rebuild

A different Emscripten or build host changes the artifact's bytes without
changing the layout, so compare the drawing instead:

```console
git show HEAD:src/bandage-layout.js > /tmp/old-engine.mjs
node scripts/layout-digest.mjs /tmp/old-engine.mjs > /tmp/before.txt
pnpm build:wasm
node scripts/layout-digest.mjs > /tmp/after.txt
diff /tmp/before.txt /tmp/after.txt
```

- `layout-digest.mjs` hashes full-precision coordinates over six graph shapes
  and every option the view sends. A change meant to move nothing gives an empty
  diff, and each changed line is a figure to regenerate
- `.github/workflows/wasm-rebuild.yml` runs this every Monday and writes the
  diff to the job summary. Both scripts run on bare node, with no `pnpm install`
- On one host with one Emscripten, the build is byte-reproducible: Emscripten
  does not embed the build path. A regen from a worktree on 2026-08-13 left
  `git status` clean against an artifact built in the primary checkout. An
  unchanged `bandage-layout.js` therefore confirms a no-op change, and the
  digest covers a change that moves bytes and a bump of Emscripten

## Seeds and strands

The engine reads a node's `x`/`y` as where its chain starts (`addToOgdfGraph`)
and switches FMMM to `KeepPositions`. bandage-core's `layout/referenceSeeds.ts`
uses this to lay a reference backbone along x with the alleles under their
anchors. Its `layout/archSeeds.ts` then lifts a reference stretch that two links
join to the reference beside it by like ends, as at an inversion, onto a shallow
arch, so FMMM does not start that stretch's loop lying across the reference.
BandageNG seeds nothing, so where these seeds apply its picture differs from
ours.

FMMM reads the seeds only at its coarsest multilevel graph, which is about 50
points (`minGraphSize`). Each coarser graph places a sun where the sun's seed is
(`Multilevel::create_suns_and_planets`), but on the way back down
`Multilevel::find_initial_placement_for_level` places each planet and moon from
its sun's and neighbours' current positions, and never from its own seed. So a
seeded layout keeps the coarse shape of the seeds and no finer detail, and
nothing holds the reference on its line below the coarsest level. bandage-core
corrects this afterwards: it stretches the seeds and runs `orientToReference`.

- Send `rotateComponents: false` with seeds, because FMMM otherwise turns each
  component to the angle of least area and packing may tip it a further 90
  degrees. With the option off, FMMM still packs the components
- In `layout-digest.mjs`, the `seeded` rows pass seeds with
  `rotateComponents: false`, and the other rows pass neither
- The graph holds one node per segment, so `L a + b -` reaches the end of `b+`.
  bandage-core's `mergeRuns` counts links per side for the same reason

## No code in `native/` may throw

Emscripten builds with exception catching off by default, so a `throw` calls
`abort()`, even inside a `try` with a `catch (...)`, because the compiler
removes the handler. A `std::stoi` wrapped in that `try` aborted the module on
every graph whose segments were named `s1`.

An aborted call leaks what it allocated, and bandage-core's `loadBandage()`
caches one module per worker. After about twenty aborted calls, every later
layout fails with "memory access out of bounds" until the tab is reloaded. The
code owns its allocations through `std::unique_ptr` rather than matched
`new`/`delete`, so a future throw leaks less.

## Include every header a file uses

emcc's libc++ includes `<cmath>` transitively, and libstdc++ does not.
`settings.h` called `ceil()` without `<cmath>` and compiled under emcc, until
`scripts/profile/` compiled the same sources with g++. The vendored OGDF needed
the same fix for `<chrono>` (hunk 2 of the patch). To check in seconds, with no
native OGDF:

```console
g++ -fsyntax-only -Ivendor/ogdf/include -Ivendor/ogdf/build-wasm/include native/src/graphlayout.cpp
```

## Speed

`vendor/ogdf-fmmm-speed.patch` and `-msimd128` make a force-directed layout
2.1–2.5x as fast and move no coordinate: every case of
`scripts/layout-digest.mjs` is identical to the engine before them. Measured on
2026-12-23 in Node 24, CPU time, fastest of several interleaved runs, at
bandage-core's settings with no seeds:

| Graph                | Layout points | Quality | Before  | After   | Gain |
| -------------------- | ------------- | ------- | ------- | ------- | ---- |
| E. coli rGFA slice   | 594           | 2       | 129 ms  | 51 ms   | 2.5x |
| HPRC GAP571          | 1,101         | 2       | 283 ms  | 114 ms  | 2.5x |
| pggb chrY palindrome | 3,062         | 2       | 754 ms  | 296 ms  | 2.5x |
| odgi C4              | 6,640         | 2       | 1674 ms | 792 ms  | 2.1x |
| odgi C4              | 6,640         | 4       | 7120 ms | 3302 ms | 2.2x |
| odgi DRB1-3123       | 17,369        | 2       | 5383 ms | 2307 ms | 2.3x |

The machine was busy, so read the times against each other and not as absolute.

- **Contiguous particles.** Each quadtree leaf's particles sit side by side in
  arrays, where OGDF copied a linked list of nodes per leaf and looked up each
  position through it. This and the next two points give 2.1x with no SIMD
- **No unused potential.** Coefficient 0 of a local expansion is the potential,
  and the forces are its derivative, so OGDF computed a complex logarithm per
  translation that nothing read
- **Fewer `atan2` calls.** `prevent_oscillations` needs only the 30 degree
  sector of an angle, which the cosine gives except within 1e-6 of an edge
- **Two lanes.** `PairForces.h`, the multipole-to-local translation and the
  evaluation of both expansions work on two doubles at a time

What keeps the coordinates identical, for a later change to these loops:

- Wasm SIMD's double add, multiply, divide and square root round as the scalar
  ones do, so only the order of operations matters. The loops add each force in
  the order OGDF did
- The random numbers must be drawn in the same order. `f_rep_u_on_v` draws some
  for two particles within 1e-6 of each other, since OGDF's `==` on points has
  that tolerance, so a pair of lanes closer than 1e-5 falls back to it. Seeds
  that lay segments end to end put particles that close, and the digest's
  `touching` rows cover them
- `-mrelaxed-simd` is out: its fused multiply-add rounds differently from one
  CPU to the next, so the same graph would draw differently on two machines
- Repulsion as `d / |d|²`, with no square root, was 7–11% faster again. It
  rounds differently, which redraws every force-directed figure

Every browser with wasm SIMD can run the engine: Chrome 91, Firefox 89 and
Safari 16.4 or later. An older one fails to compile the module.

## Vendored OGDF

`vendor/ogdf` holds OGDF, the library FMMM comes from, at upstream tag
`elderberry-202309` of <https://github.com/ogdf/ogdf> with
`vendor/ogdf-emscripten.patch` and `vendor/ogdf-fmmm-speed.patch` already
applied.

- With OGDF vendored, the build needs only this repo and the Emscripten SDK, and
  builds against a known OGDF version. The tree takes 26 MB on disk and about 4
  MB in a clone
- `package.json` publishes only `esm/`, so `vendor/` is not in the npm tarball
- OGDF is GPL (`vendor/ogdf/LICENSE_GPL_v2.txt`,
  `vendor/ogdf/LICENSE_GPL_v3.txt`), so this package is GPL-3.0-or-later

### The patches

`ogdf-fmmm-speed.patch` rewrites FMMM's force loops and changes no result. See
[Speed](#speed). `ogdf-emscripten.patch` is what the build needs: a stock
`elderberry-202309` does not build for wasm. OGDF adds `-march=native` for any
compiler that identifies as GNU or Clang, and emcc is Clang:

```
clang++: error: unsupported option '-march=' for target 'wasm32-unknown-emscripten'
```

- Hunk 1 drops Clang from that guard. A committed artifact needs it dropped
  anyway, because `-march=native` targets whichever CPU ran the build
- Hunk 2 adds a `<chrono>` include that newer libc++ no longer provides
  transitively, and hunks 3 and 4 a `<vector>` one that Emscripten 7 no longer
  does
- BandageNG's vendored OGDF has hunks 1 and 2. Upstream `elderberry-202309` plus
  the Emscripten patch reproduced all 90 cases of `scripts/layout-digest.mjs`
  with byte-identical coordinates against the artifact built from BandageNG's
  tree, so those two hunks are the whole difference that affects the layout

### Re-syncing to a newer OGDF

```console
git clone --depth 1 --branch <newtag> https://github.com/ogdf/ogdf.git /tmp/ogdf
patch -p1 --fuzz=0 -d /tmp/ogdf < vendor/ogdf-emscripten.patch   # may need rework
patch -p1 --fuzz=0 -d /tmp/ogdf < vendor/ogdf-fmmm-speed.patch   # may need rework
rm -rf /tmp/ogdf/.git && rm -rf vendor/ogdf && mv /tmp/ogdf vendor/ogdf
pnpm build:wasm
```

Then diff the drawing as in [Verifying a rebuild](#verifying-a-rebuild). A
different OGDF has a different FMMM, so expect every force-directed figure to
move and need regenerating. Commit the bump on its own.
