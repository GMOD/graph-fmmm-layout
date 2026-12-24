import { dropFmmm, loadFmmm } from './loadFmmm.ts'

import type { FmmmRequest, LayoutResult } from './types.ts'

const ITERATIONS = ['bandage', 'scaled']

// Not finite, these hang or abort the engine or give NaN positions, or draw at a
// length nobody asked for.
const LENGTHS = [
  'edgeLength',
  'nodeSegmentLength',
  'nodeLengthPerMegabase',
  'minimumNodeLength',
  'componentSeparation',
]

// Far seeds cost FMMM precision. From about 1e30 it can hang or read out of
// bounds. Seeds clustered as near as 1e8 can still come back as NaN positions,
// which this does not catch, since most seeds that far out draw fine.
const MAX_SEED = 1e10

export async function fmmmLayout(request: FmmmRequest): Promise<LayoutResult> {
  const { iterations } = request.options
  if (
    iterations !== undefined &&
    !(typeof iterations === 'string' && ITERATIONS.includes(iterations))
  ) {
    throw new Error(
      `iterations must be 'bandage' or 'scaled', not ${JSON.stringify(iterations)}`,
    )
  }
  // the engine reads a key that is there but undefined as 0, false or NaN
  const options = Object.fromEntries(
    Object.entries(request.options).filter(([, value]) => value !== undefined),
  )
  for (const key of LENGTHS) {
    const value = options[key]
    if (value !== undefined && !Number.isFinite(value)) {
      throw new Error(
        `${key} must be a finite number, not ${typeof value === 'number' ? value : JSON.stringify(value)}`,
      )
    }
  }
  const { nodeSegmentLength, linearLayout } = options
  if (typeof nodeSegmentLength === 'number' && nodeSegmentLength <= 0) {
    throw new Error(
      `nodeSegmentLength must be above 0, not ${nodeSegmentLength}`,
    )
  }
  // the linear layout reads no seeds, and the engine takes one only when both
  // of its coordinates are finite
  for (const { id, x, y } of linearLayout === true ? [] : request.graph.nodes) {
    if (
      x !== undefined &&
      y !== undefined &&
      Number.isFinite(x) &&
      Number.isFinite(y) &&
      Math.max(Math.abs(x), Math.abs(y)) > MAX_SEED
    ) {
      throw new Error(
        `the seed of ${id} must be within ${MAX_SEED} of the origin, not at ${x}, ${y}`,
      )
    }
  }
  const engine = await loadFmmm()
  try {
    return engine.computeLayout(request.graph, options)
  } catch (e) {
    dropFmmm()
    throw e
  }
}
