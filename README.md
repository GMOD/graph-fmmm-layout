# @jbrowse/graph-fmmm-layout

`fmmmLayout` lays out a sequence graph with Bandage's port of OGDF's fast
multipole multilevel method (FMMM), compiled to wasm, and loads the engine on
its first call. [@jbrowse/bandage-core](https://github.com/GMOD/bandage-core)
uses it.

## Usage

```bash
npm install @jbrowse/graph-fmmm-layout
```

```ts
import { fmmmLayout } from '@jbrowse/graph-fmmm-layout'

const { nodePositions } = await fmmmLayout({
  graph: {
    nodes: [
      { id: 'a+', length: 1200 },
      { id: 'b+', length: 800 },
      { id: 'c+', length: 5000 },
    ],
    edges: [
      { from: 'a+', to: 'b+' },
      { from: 'a+', to: 'c+' },
      { from: 'c+', to: 'b+' },
    ],
  },
  options: {
    quality: 2,
    nodeLengthPerMegabase: 20_000,
    minimumNodeLength: 5,
    nodeSegmentLength: 10,
    edgeLength: 5,
  },
})
```

- Each node has a `length` in bp, and `nodePositions` holds a polyline of
  `{ x, y }` points per node id
- An edge leaves the end of `from` and enters the start of `to`. `fromStrand`
  and `toStrand` (`'+'` or `'-'`) pick the other end when they disagree with the
  `+` or `-` that ends the node id
- `options` also takes `linearLayout`, `aspectRatio`, `componentSeparation`,
  `rotateComponents` and `seed`. The layout is deterministic, and `seed`
  replaces the fixed default
- `iterations: 'scaled'` sizes FMMM's iterations to the graph: at `quality` 1–4,
  a graph under about 20,000 layout points gets more of them, so long chains
  unfold and overlaps clear, for up to a few seconds more. The default,
  `'bandage'`, keeps Bandage's fixed presets. See
  [Scaled iterations](native/README.md#scaled-iterations)
- A node with `x`/`y` starts there, and the engine switches FMMM to keep
  positions. Pass `rotateComponents: false` with seeds

## Docs

- [Bandage layout engine](native/README.md): the C++ port and the vendored OGDF
- [Differences from BandageNG](native/README.md#differences-from-bandageng): the
  fixed seed, one node per id and the effect of input order
- [Rebuilding the engine](native/README.md#rebuilding-srcbandage-layoutjs):
  `pnpm build:wasm` rebuilds the committed `src/bandage-layout.js`, a single ES
  module with the wasm inlined, and needs only the Emscripten SDK

## See also

- [@jbrowse/graph-stress-layout](https://github.com/GMOD/graph-stress-layout):
  the plain-JS stress layout
- [@jbrowse/bandage-core](https://github.com/GMOD/bandage-core): Bandage drawing
  engine that uses both

## License

The license is GPL-3.0-or-later, because Bandage and OGDF are GPL.
