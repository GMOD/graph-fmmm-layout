import { expect, it } from 'vitest'

import { fmmmLayout } from './fmmmLayout.ts'

import type { FmmmEdge, FmmmRequest, NodeSegment } from './types.ts'

const meanX = (points: NodeSegment[] = []) =>
  points.reduce((sum, p) => sum + p.x, 0) / points.length

async function referenceMeanX(request: FmmmRequest, reference: string[]) {
  const { nodePositions } = await fmmmLayout(request)
  return reference.map(id => meanX(nodePositions[id]))
}

// 2+ is the forward allele and 3+ the inverted one, between 1+ and 4+. The link
// from 2+ to 4+ is written from 4+'s other strand, and the second list writes
// every link from the other strand
const inversionBubbleLinks: FmmmEdge[][] = [
  [
    { from: '1+', to: '2+' },
    { from: '4+', fromStrand: '-', to: '2+', toStrand: '-' },
    { from: '1+', to: '3+', toStrand: '-' },
    { from: '3+', fromStrand: '-', to: '4+' },
  ],
  [
    { from: '2+', fromStrand: '-', to: '1+', toStrand: '-' },
    { from: '2+', to: '4+' },
    { from: '3+', to: '1+', toStrand: '-' },
    { from: '4+', fromStrand: '-', to: '3+' },
  ],
]

function inversionBubble(edges: FmmmEdge[]) {
  return {
    graph: {
      nodes: [
        { id: '1+', length: 1000 },
        { id: '2+', length: 4000 },
        { id: '3+', length: 1000 },
        { id: '4+', length: 1000 },
      ],
      edges,
    },
    options: {
      quality: 1,
      linearLayout: true,
      rotateComponents: false,
      nodeLengthPerMegabase: 100000,
      minimumNodeLength: 5,
      edgeLength: 5,
      nodeSegmentLength: 20,
    },
  }
}

it('draws the node after an inversion right of the forward allele, from either strand of each link', async () => {
  for (const edges of inversionBubbleLinks) {
    const [first = 0, forward = 0, after = 0] = await referenceMeanX(
      inversionBubble(edges),
      ['1+', '2+', '4+'],
    )
    expect(forward).toBeGreaterThan(first)
    expect(after).toBeGreaterThan(forward + 50)
  }
})

// GRCh38 chr1:25,259,971-25,369,971 (RHD) as bandage-core 28.0.1 hands it to
// the engine from the HPRC v2.1 walk file with `layout: { linear: true }`:
// runs of nodes named `first~last`, deletion route nodes, insertions, and the
// two inverted links 1910073~1910287 end to 1910736~1911696 end and
// 11487193~11487231 start to 1911697~1911986 start
const rhd: FmmmRequest = {
  graph: {
    nodes: [
      { id: '1898238~1900993+', length: 61139 },
      { id: '1901000~1905476+', length: 105141 },
      { id: '1905477~1905821+', length: 6347 },
      { id: '1905824~1910063+', length: 50801 },
      { id: '1910073~1910287+', length: 6462 },
      { id: '1910380+', length: 1 },
      { id: '1910381~1910735+', length: 6021 },
      { id: '1910736~1911696+', length: 26678 },
      { id: '1911697~1911986+', length: 6442 },
      { id: '1911987~1912023+', length: 978 },
      { id: '1912024~1918867+', length: 124895 },
      { id: '11487193~11487231+', length: 694 },
      {
        id: '\u0000deletion:1901000~1905476++>1910736~1911696++',
        length: 35163,
      },
      {
        id: '\u0000deletion:1911697~1911986++>1912024~1918867++',
        length: 3657,
      },
      { id: 'ins:1900993:6056+', length: 6056 },
      { id: 'ins:1905821:1817+', length: 1817 },
      { id: 'ins:1910063:978+', length: 978 },
      { id: 'ins:1910287:21833:1910381+', length: 21833 },
      { id: 'ins:1910287:71066:1910380+', length: 71066 },
    ],
    edges: [
      {
        from: '\u0000deletion:1901000~1905476++>1910736~1911696++',
        to: '1910736~1911696+',
      },
      {
        from: '\u0000deletion:1911697~1911986++>1912024~1918867++',
        to: '1912024~1918867+',
      },
      { from: '11487193~11487231+', to: '1910380+' },
      { from: '11487193~11487231+', fromStrand: '-', to: '1911697~1911986+' },
      { from: '1898238~1900993+', to: '1901000~1905476+' },
      { from: '1898238~1900993+', to: 'ins:1900993:6056+' },
      {
        from: '1901000~1905476+',
        to: '\u0000deletion:1901000~1905476++>1910736~1911696++',
      },
      { from: '1901000~1905476+', to: '1905477~1905821+' },
      { from: '1905477~1905821+', to: '1905824~1910063+' },
      { from: '1905477~1905821+', to: 'ins:1905821:1817+' },
      { from: '1905824~1910063+', to: '1910073~1910287+' },
      { from: '1905824~1910063+', to: 'ins:1910063:978+' },
      { from: '1910073~1910287+', to: '11487193~11487231+' },
      { from: '1910073~1910287+', to: '1910736~1911696+', toStrand: '-' },
      { from: '1910073~1910287+', to: 'ins:1910287:21833:1910381+' },
      { from: '1910073~1910287+', to: 'ins:1910287:71066:1910380+' },
      { from: '1910380+', to: '1910381~1910735+' },
      { from: '1910381~1910735+', to: '1910736~1911696+' },
      { from: '1910736~1911696+', to: '1911697~1911986+' },
      {
        from: '1911697~1911986+',
        to: '\u0000deletion:1911697~1911986++>1912024~1918867++',
      },
      { from: '1911697~1911986+', to: '1911987~1912023+' },
      { from: '1911987~1912023+', to: '1912024~1918867+' },
      { from: 'ins:1900993:6056+', to: '1901000~1905476+' },
      { from: 'ins:1905821:1817+', to: '1905824~1910063+' },
      { from: 'ins:1910063:978+', to: '1910073~1910287+' },
      { from: 'ins:1910287:21833:1910381+', to: '1910381~1910735+' },
      { from: 'ins:1910287:71066:1910380+', to: '1910380+' },
    ],
  },
  options: {
    quality: 2,
    linearLayout: true,
    nodeLengthPerMegabase: 1367.2491550199156,
    minimumNodeLength: 5,
    edgeLength: 5,
    nodeSegmentLength: 20,
    componentSeparation: 15,
    rotateComponents: false,
  },
}

const rhdReference = [
  '1898238~1900993+',
  '1901000~1905476+',
  '1905477~1905821+',
  '1905824~1910063+',
  '1910073~1910287+',
  '11487193~11487231+',
  '1910380+',
  '1910381~1910735+',
  '1910736~1911696+',
  '1911697~1911986+',
  '1911987~1912023+',
  '1912024~1918867+',
]

it('draws the reference left to right through the inversions at RHD', async () => {
  const xs = await referenceMeanX(rhd, rhdReference)
  const first = xs[0] ?? 0
  const last = xs.at(-1) ?? 0
  expect(xs.every(x => x >= first && x <= last)).toBe(true)
  expect(last - first).toBeGreaterThan(500)
})
