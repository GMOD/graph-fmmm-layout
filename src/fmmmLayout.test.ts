import { expect, it } from 'vitest'

import { fmmmLayout } from './fmmmLayout.ts'

import type { FmmmRequest, NodeSegment } from './types.ts'

it('lays out every node of a bubble', async () => {
  const ids = ['a+', 'b+', 'c+', 'd+']
  const { nodePositions } = await fmmmLayout({
    graph: {
      nodes: ids.map(id => ({ id, length: 100 })),
      edges: [
        { from: 'a+', to: 'b+' },
        { from: 'a+', to: 'c+' },
        { from: 'b+', to: 'd+' },
        { from: 'c+', to: 'd+' },
      ],
    },
    options: { quality: 1, linearLayout: false },
  })
  expect(Object.keys(nodePositions).sort()).toEqual(ids)
  for (const points of Object.values(nodePositions)) {
    expect(
      points.every(p => Number.isFinite(p.x) && Number.isFinite(p.y)),
    ).toBe(true)
  }
})

const orderGraph: FmmmRequest['graph'] = {
  nodes: ['a+', 'b+', 'c+', 'd+', 'e+'].map(id => ({ id, length: 1000 })),
  edges: [
    { from: 'a+', to: 'b+' },
    { from: 'a+', to: 'c+', toStrand: '-' },
    { from: 'b+', to: 'd+' },
    { from: 'c+', fromStrand: '-', to: 'd+' },
    { from: 'd+', to: 'e+' },
  ],
}

async function drawInOrder(
  linearLayout: boolean,
  { nodes, edges } = orderGraph,
) {
  const { nodePositions } = await fmmmLayout({
    graph: { nodes, edges },
    options: { quality: 1, linearLayout },
  })
  return JSON.stringify(
    Object.keys(nodePositions)
      .sort()
      .map(id => [id, nodePositions[id]]),
  )
}

const reversedNodes = {
  ...orderGraph,
  nodes: orderGraph.nodes.toReversed(),
}
const reversedEdges = {
  ...orderGraph,
  edges: orderGraph.edges.toReversed(),
}

it('draws one input order the same every time', async () => {
  for (const linearLayout of [false, true]) {
    expect(await drawInOrder(linearLayout)).toBe(
      await drawInOrder(linearLayout),
    )
  }
})

it('draws the force layout differently when the nodes or the edges are reversed', async () => {
  const layout = await drawInOrder(false)
  expect(await drawInOrder(false, reversedNodes)).not.toBe(layout)
  expect(await drawInOrder(false, reversedEdges)).not.toBe(layout)
})

it('sorts the nodes for the linear layout, but not the edges', async () => {
  const layout = await drawInOrder(true)
  expect(await drawInOrder(true, reversedNodes)).toBe(layout)
  expect(await drawInOrder(true, reversedEdges)).not.toBe(layout)
})

const chainIds = Array.from({ length: 30 }, (_, i) => `n${i}+`)
const chain: FmmmRequest['graph'] = {
  nodes: chainIds.map(id => ({ id, length: 1000 })),
  edges: chainIds.slice(1).map((to, i) => ({ from: `n${i}+`, to })),
}

async function chainSpread(iterations: 'bandage' | 'scaled', seed: number) {
  const { nodePositions } = await fmmmLayout({
    graph: chain,
    options: {
      quality: 2,
      iterations,
      seed,
      nodeLengthPerMegabase: 20_000,
      minimumNodeLength: 5,
      nodeSegmentLength: 5,
      edgeLength: 5,
    },
  })
  const points = chainIds.flatMap(id => nodePositions[id] ?? [])
  let arc = 0
  let previous: NodeSegment | undefined
  for (const p of points) {
    if (previous) {
      arc += Math.hypot(p.x - previous.x, p.y - previous.y)
    }
    previous = p
  }
  const [first] = points
  const last = points.at(-1)
  return first && last
    ? Math.hypot(last.x - first.x, last.y - first.y) / arc
    : 0
}

it('unfolds a long chain under scaled iterations that the Bandage preset leaves curled', async () => {
  const seeds = [1, 2, 3, 4, 5]
  const bandage = await Promise.all(seeds.map(s => chainSpread('bandage', s)))
  const scaled = await Promise.all(seeds.map(s => chainSpread('scaled', s)))
  expect(Math.min(...scaled)).toBeGreaterThan(Math.max(...bandage))
})

it('keeps the Bandage preset when iterations is absent', async () => {
  const absent = await fmmmLayout({
    graph: orderGraph,
    options: { quality: 2 },
  })
  const bandage = await fmmmLayout({
    graph: orderGraph,
    options: { quality: 2, iterations: 'bandage' },
  })
  expect(JSON.stringify(bandage)).toBe(JSON.stringify(absent))
})

it('rejects an iterations value other than bandage or scaled', async () => {
  for (const iterations of ['Scaled', 500]) {
    await expect(
      fmmmLayout({ graph: orderGraph, options: { quality: 2, iterations } }),
    ).rejects.toThrow(/iterations must be 'bandage' or 'scaled'/)
  }
})

const bubble: FmmmRequest['graph'] = {
  nodes: ['a+', 'b+', 'c+'].map(id => ({ id, length: 1000 })),
  edges: [
    { from: 'a+', to: 'b+' },
    { from: 'a+', to: 'c+' },
  ],
}

it.each([0, 1e-9])(
  'stacks two alleles that share a start in the linear layout at edgeLength %d',
  async edgeLength => {
    const { nodePositions } = await fmmmLayout({
      graph: bubble,
      options: { quality: 0, linearLayout: true, edgeLength },
    })
    const points = Object.values(nodePositions).flat()
    expect(points.length).toBeGreaterThan(3)
    expect(
      points.every(p => Number.isFinite(p.x) && Number.isFinite(p.y)),
    ).toBe(true)
  },
)

it.each([
  ['edgeLength', Infinity],
  ['edgeLength', NaN],
  ['nodeSegmentLength', 0],
  ['nodeLengthPerMegabase', Infinity],
  ['minimumNodeLength', Infinity],
  ['componentSeparation', NaN],
])('throws on %s %d', async (key, value) => {
  await expect(
    fmmmLayout({ graph: bubble, options: { [key]: value } }),
  ).rejects.toThrow(key)
})

it('throws on a seed too far out for the engine, and names its node', async () => {
  const seeded = (x: number) =>
    fmmmLayout({
      graph: {
        ...bubble,
        nodes: bubble.nodes.map((node, i) => ({ ...node, x: i ? 0 : x, y: 0 })),
      },
      options: { quality: 0, rotateComponents: false },
    })
  await expect(seeded(-1e30)).rejects.toThrow('a+')
  await expect(seeded(1e10)).resolves.toBeDefined()
})

it('takes an undefined option as left out', async () => {
  const draw = (options: Record<string, unknown>) =>
    fmmmLayout({ graph: bubble, options })
  expect(
    await draw({
      edgeLength: undefined,
      nodeSegmentLength: undefined,
      nodeLengthPerMegabase: undefined,
      minimumNodeLength: undefined,
      componentSeparation: undefined,
      quality: undefined,
      seed: undefined,
      aspectRatio: undefined,
      linearLayout: undefined,
      rotateComponents: undefined,
    }),
  ).toEqual(await draw({}))
})

it('draws with a far seed the engine does not read', async () => {
  const nodes = bubble.nodes.map(node => ({ ...node, x: 1e30, y: 0 }))
  const linear = { quality: 0, linearLayout: true }
  expect(
    await fmmmLayout({ graph: { ...bubble, nodes }, options: linear }),
  ).toEqual(await fmmmLayout({ graph: bubble, options: linear }))
  const half = bubble.nodes.map(node => ({ ...node, x: 1e30 }))
  expect(
    await fmmmLayout({
      graph: { ...bubble, nodes: half },
      options: { quality: 0 },
    }),
  ).toEqual(await fmmmLayout({ graph: bubble, options: { quality: 0 } }))
})
