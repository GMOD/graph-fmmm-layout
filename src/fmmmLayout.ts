import { loadFmmm } from './loadFmmm.ts'

import type { FmmmRequest, LayoutResult } from './types.ts'

const ITERATIONS = ['bandage', 'scaled']

// The engine hangs, aborts or returns NaN positions on any of these that is not
// finite, and an abort breaks the module for every later call
const LENGTHS = [
  'edgeLength',
  'nodeSegmentLength',
  'nodeLengthPerMegabase',
  'minimumNodeLength',
  'componentSeparation',
]

// FMMM returned NaN positions for some graphs seeded out to 1e12 and none out to
// 1e11, and from about 1e30 it can read out of bounds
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
  for (const key of LENGTHS) {
    const value = request.options[key]
    if (key in request.options && !Number.isFinite(value)) {
      throw new Error(`${key} must be a finite number, not ${String(value)}`)
    }
  }
  const { nodeSegmentLength } = request.options
  if (typeof nodeSegmentLength === 'number' && nodeSegmentLength <= 0) {
    throw new Error(
      `nodeSegmentLength must be above 0, not ${nodeSegmentLength}`,
    )
  }
  for (const { id, x = 0, y = 0 } of request.graph.nodes) {
    // the engine takes a seed that is not finite as no seed
    if (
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
  return engine.computeLayout(request.graph, request.options)
}
