import {
  midiToFrequency,
  frequencyToMidi,
  dbToLinear,
  linearToDb,
  bpmToMs,
  msToBpm,
} from './index'

describe('audio-utils', () => {
  describe('midiToFrequency', () => {
    test('converts A4 (MIDI 69) to 440Hz', () => {
      expect(midiToFrequency(69)).toBeCloseTo(440, 2)
    })

    test('converts C4 (MIDI 60) to ~261.63Hz', () => {
      expect(midiToFrequency(60)).toBeCloseTo(261.63, 1)
    })
  })

  describe('frequencyToMidi', () => {
    test('converts 440Hz to MIDI 69', () => {
      expect(frequencyToMidi(440)).toBe(69)
    })

    test('converts 261.63Hz to MIDI 60', () => {
      expect(frequencyToMidi(261.63)).toBe(60)
    })
  })

  describe('dbToLinear', () => {
    test('converts 0dB to 1.0', () => {
      expect(dbToLinear(0)).toBeCloseTo(1, 5)
    })

    test('converts -6dB to ~0.5', () => {
      expect(dbToLinear(-6)).toBeCloseTo(0.5, 1)
    })
  })

  describe('linearToDb', () => {
    test('converts 1.0 to 0dB', () => {
      expect(linearToDb(1)).toBeCloseTo(0, 5)
    })

    test('converts 0.5 to ~-6dB', () => {
      expect(linearToDb(0.5)).toBeCloseTo(-6, 0)
    })
  })

  describe('bpmToMs', () => {
    test('converts 120 BPM to 500ms', () => {
      expect(bpmToMs(120)).toBe(500)
    })

    test('converts 60 BPM to 1000ms', () => {
      expect(bpmToMs(60)).toBe(1000)
    })
  })

  describe('msToBpm', () => {
    test('converts 500ms to 120 BPM', () => {
      expect(msToBpm(500)).toBe(120)
    })

    test('converts 1000ms to 60 BPM', () => {
      expect(msToBpm(1000)).toBe(60)
    })
  })
})
