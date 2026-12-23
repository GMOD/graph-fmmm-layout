## [1.3.0](https://github.com/GMOD/graph-fmmm-layout/compare/v1.2.1...v1.3.0) (2026-12-23)

### Other Changes

- Native/README.md's Defaults table says bandage-core sends iterations: 'scaled' for a graph with no reference and leaves it out for an anchored one ([731fbc4](https://github.com/GMOD/graph-fmmm-layout/commit/731fbc49f12f0e096696355349a95e7c0678770b))
- Native/README.md's Seeds and strands says FMMM reads seeds only at its coarsest multilevel graph, so finer detail and the reference's line are lost below it ([0ea4b11](https://github.com/GMOD/graph-fmmm-layout/commit/0ea4b1114b4a345a3d90c4d596decd4de5e98369))
- FMMM lays out 2.1-2.5x faster with every coordinate unchanged: wasm SIMD, leaf particles in contiguous arrays, no unread potential term and fewer atan2 calls, as vendor/ogdf-fmmm-speed.patch. layout-digest.mjs covers seeds within 1e-6 of each other, the build scripts recompile and relink edited OGDF sources, and wasm-rebuild.yml no longer caches the OGDF build ([35367c4](https://github.com/GMOD/graph-fmmm-layout/commit/35367c4b5d16257bf2c406ecf9d2a5d3ed13c17d))
- Native/README.md's Defaults says bandage-core spaces an anchored graph's points by their size on screen and keeps the best of up to eight seeds ([528a654](https://github.com/GMOD/graph-fmmm-layout/commit/528a65421548956cd0847209650b45ca27ccb0ba))
- Linear layout ends at an edgeLength of 0 when two nodes would start at the same place, and fmmmLayout throws on a length option that is not finite, a nodeSegmentLength of 0 or less and a seed more than 1e10 from the origin, where the engine hung, aborted or returned NaN positions ([cee19b2](https://github.com/GMOD/graph-fmmm-layout/commit/cee19b26f147fd8f2021db4bd28f16861a766a17))
- The engine needs wasm SIMD (Chrome 91, Firefox 89, Safari 16.4 or Node 16.4, or later), and fmmmLayout takes an undefined length option as left out and checks only the seeds the engine reads ([32602eb](https://github.com/GMOD/graph-fmmm-layout/commit/32602ebb52402140a5d90cb53eeee4264f6308f2))

## [1.2.1](https://github.com/GMOD/graph-fmmm-layout/compare/v1.2.0...v1.2.1) (2026-12-10)

### Other Changes

- FmmmLayout throws on an iterations value other than 'bandage' or 'scaled', where the engine read a typo as 'bandage', and the README says what a layout point is, what scaled costs and that a seeded graph gains less ([aa1a71a](https://github.com/GMOD/graph-fmmm-layout/commit/aa1a71ac3abf43713f048ec904ca3f8213ad37a0))

## [1.2.0](https://github.com/GMOD/graph-fmmm-layout/compare/v1.1.1...v1.2.0) (2026-12-10)

### Features

- Add `iterations: 'scaled'`, opt-in: at quality 1–4, a graph under about 20,000 layout points gets more FMMM iterations, so long chains unfold and overlaps clear. The default, `'bandage'`, leaves every drawing unchanged. native/README.md's Scaled iterations has the measurements and a figure ([a387059](https://github.com/GMOD/graph-fmmm-layout/commit/a387059159dacc32e84f25e24f1190702b1c7656))

## [1.1.1](https://github.com/GMOD/graph-fmmm-layout/compare/v1.1.0...v1.1.1) (2026-12-10)

### Chores

- Publish.yml's checkouts do not persist credentials, as in the other GMOD repos ([b769fd6](https://github.com/GMOD/graph-fmmm-layout/commit/b769fd6057fe163435ff06d22d65993cebf74389))

### Other Changes

- The build moves to TypeScript 7.0.2, and dev dependencies are at their latest releases past the one-day quarantine: oxlint 1.95.0, oxfmt 0.80.0, tsrs 7.1.0-beta.tsrs5, vitest 5.1.2 and @types/node 26.6.11 ([38aaa23](https://github.com/GMOD/graph-fmmm-layout/commit/38aaa23b37d2ee644e1c56dd6d193e2e43024f12))
- Simplify the README: a shorter intro, a Docs list for native/README.md, and See also entries with colons ([68df6bc](https://github.com/GMOD/graph-fmmm-layout/commit/68df6bcd6025b77a2656bba332d384d4b6237bf3))
- Format with the oxfmt config the GMOD graph repos share: oxfmt 0.81.0, prose wrapped at 80, imports sorted with scripts left as written ([c96463c](https://github.com/GMOD/graph-fmmm-layout/commit/c96463caf4e82df2a9f13a0b6256f29bccded265))
- Release notes from git-cliff, as bandage-core writes them: pnpm version prepends the version's CHANGELOG.md section, which the GitHub release carries in place of GitHub's generated notes. CHANGELOG.md is filled in for every earlier tag, and commits that touch only agent-docs are left out ([3b50704](https://github.com/GMOD/graph-fmmm-layout/commit/3b50704a8ed16cd8a7f81a1f8fdb98486a809a41))
- Drop the Unreleased section from CHANGELOG.md, which pnpm version would leave under each new release's section ([c2da054](https://github.com/GMOD/graph-fmmm-layout/commit/c2da05439904211a69be2280940daf3f9426e786))
- TypeScript moves to the 7.1 release candidate, 7.1.1-rc; the build's esm comes out byte-identical to 7.0.2's ([ddbf60f](https://github.com/GMOD/graph-fmmm-layout/commit/ddbf60fb59652869a4bb38d4d3682fab900776aa))
- Linear layout reads a link joining two ends or two starts as upstream for the node placed second ([155344c](https://github.com/GMOD/graph-fmmm-layout/commit/155344c981ab8c26054f53cd49db7a03f1e8d50c))
- Linear layout sorts names in natural order, so a plain number among bandage-core's run names keeps its place on the reference ([d072034](https://github.com/GMOD/graph-fmmm-layout/commit/d0720348950b92faf37c48a5026ddaa3ee6e6c85))
- Linear layout starts a node after the furthest of its placed upstream nodes, whichever link is listed first ([08c15cf](https://github.com/GMOD/graph-fmmm-layout/commit/08c15cf60c8808cfbd4600d5bdbdce26d7e9531a))
- Linear layout's natural order compares every run of digits in a name, so minigraph's s2 sorts before s10 ([276827e](https://github.com/GMOD/graph-fmmm-layout/commit/276827eee3547d3487a8c45d3255406fffa41e50))
- Dev dependencies move to their latest: oxfmt 0.82.0, oxlint 1.97.0 and tsrs 7.1.0-rc.2, with lint, format check and typecheck clean on them ([9266d21](https://github.com/GMOD/graph-fmmm-layout/commit/9266d215255ca6c7440e9d48ae41744ce5ba8c12))

## [1.1.0](https://github.com/GMOD/graph-fmmm-layout/compare/v1.0.2...v1.1.0) (2026-11-23)

### Other Changes

- Run the wasm smoke test in CI ([549cf89](https://github.com/GMOD/graph-fmmm-layout/commit/549cf891b8a82194be99052b6842720e97d63736))
- Mark the wasm artifact generated and vendor/ vendored ([fd4cabb](https://github.com/GMOD/graph-fmmm-layout/commit/fd4cabb2bfd20e1bfb7db3b1abf699f67ed349d7))
- Drop the In/Out bullets, document the edge strands and every option ([91307ce](https://github.com/GMOD/graph-fmmm-layout/commit/91307ce25b765595cf95112cda97912b475a560e))
- Sort the engine notes under headings and drop the history ([e5980b7](https://github.com/GMOD/graph-fmmm-layout/commit/e5980b7f37203dd9b39d3fdab366df90fc23a38d))
- Cut the vendoring history, fix the published directory ([8dd87f3](https://github.com/GMOD/graph-fmmm-layout/commit/8dd87f3cdb91b8cbfdb32ba250702d246fea9cb9))
- Lint with oxlint, format with oxfmt and typecheck with tsrs ([f78d4f3](https://github.com/GMOD/graph-fmmm-layout/commit/f78d4f3fb69d84acec44ab1a24e542fc875edcd8))
- List every difference from BandageNG's layout ([263367d](https://github.com/GMOD/graph-fmmm-layout/commit/263367d337cd0f6dc604ebe02212e756c1db0b09))
- License readme ([29c8011](https://github.com/GMOD/graph-fmmm-layout/commit/29c8011e6f68be1da412566ff14ce0a96dac7c9a))
- Bandage-core's arch seeds, and that BandageNG's picture differs where they apply ([17c9073](https://github.com/GMOD/graph-fmmm-layout/commit/17c9073b8d3970a2fb34e34dea0b0376f3d42d17))
- What bandage-core sends the engine beside BandageNG's defaults, componentSeparation the one that differs ([ce865b4](https://github.com/GMOD/graph-fmmm-layout/commit/ce865b42e1dbf3bfde1b09824d9fe8ba47f4ed04))
- Linear layout starts a node after the nodes whose end joins its start ([b6842e4](https://github.com/GMOD/graph-fmmm-layout/commit/b6842e4335e5b50eb95a10fb7b7165b8494cfa5d))

## [1.0.1](https://github.com/GMOD/graph-fmmm-layout/compare/v9.9.2...v1.0.1) (2026-10-12)

### Other Changes

- Remove dead code from the native layout engine ([d3c03df](https://github.com/GMOD/graph-fmmm-layout/commit/d3c03df4c44ba49509436bee86c01caae960da88))
- Smoke-test the engine with one node per segment ([3262dbc](https://github.com/GMOD/graph-fmmm-layout/commit/3262dbc0957fe704a1e64a4a3c28eb22b11417f6))
- Lay out and report nodes in input order; sort numeric names first ([e5aac13](https://github.com/GMOD/graph-fmmm-layout/commit/e5aac1384a2ae08f44fc8a24411eac37a28772b8))
- Package the FMMM engine as @jbrowse/graph-fmmm-layout ([e9a1599](https://github.com/GMOD/graph-fmmm-layout/commit/e9a15996a3e81917bc070bde896bd62a3bd2dfba))

## [9.9.2](https://github.com/GMOD/graph-fmmm-layout/compare/v6.0.1...v9.9.2) (2026-10-04)

### Other Changes

- Stand alone as GMOD/bandage-core ([0342055](https://github.com/GMOD/graph-fmmm-layout/commit/03420551811862ae9da224ae91b6eb46fb88f912))

## [6.0.1](https://github.com/GMOD/graph-fmmm-layout/compare/...v6.0.1) (2026-09-27)

### Bug Fixes

- Copy out of the wasm heap before decoding strings ([63d4b63](https://github.com/GMOD/graph-fmmm-layout/commit/63d4b63294e7d8606328c9e7385889fa031d3418))
- The linear layout aborted the engine on every minigraph rGFA ([068ec37](https://github.com/GMOD/graph-fmmm-layout/commit/068ec375ee6954d32a4e425866a61b52af241bfd))
- Settings.h includes <cmath> for the ceil() it calls ([f817e6a](https://github.com/GMOD/graph-fmmm-layout/commit/f817e6a405ed94a55c8c9c4c68c47f6f52ff8291))

### Chores

- Vendor OGDF, so the engine can be rebuilt from this repo alone ([7e51a13](https://github.com/GMOD/graph-fmmm-layout/commit/7e51a13b7de4871ffa5ddc8557f84041c196d7c7))
- The weekly rebuild checks the drawing, and stops cloning BandageNG ([eb567c7](https://github.com/GMOD/graph-fmmm-layout/commit/eb567c72e1d1832730361546fc0456c7f9b91c1d))

### Documentation

- What the two force-layout settings actually cost, measured ([c2ed6dd](https://github.com/GMOD/graph-fmmm-layout/commit/c2ed6dd083bcab16e40b0a4dbd8abe8ec1108fa8))
- The layout on real pangenome graphs, and it is linear ([c019d70](https://github.com/GMOD/graph-fmmm-layout/commit/c019d7019193f5bd2e29e9f5e36a8b5022f76ec4))
- Profile a real graph, and price the GPU port against it ([13fa049](https://github.com/GMOD/graph-fmmm-layout/commit/13fa049b3e879473e29d01e86fc56d68eb7d6cc9))

### Features

- Make the force layout deterministic, and vendor its C++ ([f6ccb2f](https://github.com/GMOD/graph-fmmm-layout/commit/f6ccb2ff0daf43390e80e1647a399eda81f1e85c))

### Other Changes

- Initial commit: jbrowse-plugin-graphgenomeview ([79ef7a8](https://github.com/GMOD/graph-fmmm-layout/commit/79ef7a8ac0804c6f1b00719fa1f802302319a204))
- Build Bandage engine from source; migrate tests to vitest; add CI ([1012998](https://github.com/GMOD/graph-fmmm-layout/commit/10129981a94f2225549748c10b22019f0968b3e3))
- Time the layout on real pangenome GFAs, not a bubble chain ([157efe4](https://github.com/GMOD/graph-fmmm-layout/commit/157efe4797bf7f4f4348495f2a35474833daf06f))
- Run the formatter ([c60db31](https://github.com/GMOD/graph-fmmm-layout/commit/c60db3100fc7c52a1e76f853cc94d23741bd94e7))
- Seed FMMM from per-node x/y and let the caller switch component rotation off ([3d4427a](https://github.com/GMOD/graph-fmmm-layout/commit/3d4427a2d087e5b5a444afe484ca8e5994b28ca9))
- Vendor @gmod/tubemap-core until it is on npm, and let the core entry draw tube maps ([cf7d062](https://github.com/GMOD/graph-fmmm-layout/commit/cf7d0625a53726e77fcb2b98526ba40d8653f101))
- One track type for rGFA and gbz-base, both openable through Add track ([5d8812d](https://github.com/GMOD/graph-fmmm-layout/commit/5d8812da9282011aac8dfa6969ff6daae323f195))
- Restore e3e05bc..cf7d062, which the GraphTrack commit reverted ([23fd016](https://github.com/GMOD/graph-fmmm-layout/commit/23fd016242333b729dd9c132eb0a13ca8d7eeca4))
- Take @gmod/tubemap-core 0.1.0 from npm and drop the vendored build ([bdfe6e8](https://github.com/GMOD/graph-fmmm-layout/commit/bdfe6e84b986ebbdb7536ee1155ebe920c4297f3))
- The force layout attaches a link at the ends its strands name ([d282e6f](https://github.com/GMOD/graph-fmmm-layout/commit/d282e6fd4c7d4f6e41a62eb5930fc173249a5257))
- The core moves into packages/core as @jbrowse/bandage-core ([cc26251](https://github.com/GMOD/graph-fmmm-layout/commit/cc26251306176b89623151bc47b2049b4d81e9ea))

### Performance Improvements

- Inline complex division, 1.3-1.9x off every force layout ([5c31293](https://github.com/GMOD/graph-fmmm-layout/commit/5c3129310dad4b76cbd73676105873abe11a366b))

