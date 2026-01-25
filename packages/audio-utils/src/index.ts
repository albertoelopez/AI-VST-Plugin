export const SAMPLE_RATES = {
  CD: 44100,
  DVD: 48000,
  STUDIO: 96000,
} as const

export const NOTE_FREQUENCIES: Record<string, number> = {
  C4: 261.63,
  D4: 293.66,
  E4: 329.63,
  F4: 349.23,
  G4: 392.0,
  A4: 440.0,
  B4: 493.88,
}

export function midiToFrequency(midiNote: number): number {
  return 440 * Math.pow(2, (midiNote - 69) / 12)
}

export function frequencyToMidi(frequency: number): number {
  return Math.round(12 * Math.log2(frequency / 440) + 69)
}

export function dbToLinear(db: number): number {
  return Math.pow(10, db / 20)
}

export function linearToDb(linear: number): number {
  return 20 * Math.log10(linear)
}

export function bpmToMs(bpm: number, subdivision: number = 1): number {
  return (60000 / bpm) * subdivision
}

export function msToBpm(ms: number, subdivision: number = 1): number {
  return (60000 / ms) * subdivision
}

export function normalizeAudio(samples: Float32Array): Float32Array {
  const max = samples.reduce((m, s) => Math.max(m, Math.abs(s)), 0)
  if (max === 0) return samples
  return samples.map((s) => s / max)
}

export function mixStereo(left: Float32Array, right: Float32Array, pan: number): [Float32Array, Float32Array] {
  const leftGain = Math.cos((pan + 1) * Math.PI / 4)
  const rightGain = Math.sin((pan + 1) * Math.PI / 4)

  return [
    left.map((s) => s * leftGain),
    right.map((s) => s * rightGain),
  ]
}
