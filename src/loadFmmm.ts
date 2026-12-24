import type { FmmmModule } from './bandage-layout.js'

let cached: Promise<FmmmModule> | undefined

export function loadFmmm() {
  cached ??= import('./bandage-layout.js')
    .then(mod => mod.default())
    .catch((e: unknown) => {
      cached = undefined
      throw e
    })
  return cached
}

// an engine that has thrown, as on running out of memory, can fail every later
// call, so the next one loads a new instance
export function dropFmmm() {
  cached = undefined
}
