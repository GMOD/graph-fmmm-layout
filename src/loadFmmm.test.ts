import { expect, it, vi } from 'vitest'

import { fmmmLayout } from './fmmmLayout.ts'

// an abort leaves a wasm instance in a state later calls fail in
const factory = vi.hoisted(() => vi.fn<() => Promise<unknown>>())
vi.mock('./bandage-layout.js', () => ({ default: factory }))

it('starts a new engine after one throws', async () => {
  const layout = { nodePositions: {} }
  factory.mockResolvedValueOnce({
    computeLayout: () => {
      throw new Error('Aborted()')
    },
  })
  factory.mockResolvedValueOnce({ computeLayout: () => layout })
  const request = { graph: { nodes: [], edges: [] }, options: {} }
  await expect(fmmmLayout(request)).rejects.toThrow('Aborted()')
  await expect(fmmmLayout(request)).resolves.toBe(layout)
})
