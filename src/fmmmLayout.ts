import { loadFmmm } from './loadFmmm.ts'

import type { FmmmRequest, LayoutResult } from './types.ts'

const ITERATIONS = ['bandage', 'scaled']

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
  const engine = await loadFmmm()
  return engine.computeLayout(request.graph, request.options)
}
