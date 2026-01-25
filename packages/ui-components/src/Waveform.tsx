import { useRef, useEffect } from 'react'

interface WaveformProps {
  data: Float32Array | number[]
  width?: number
  height?: number
  color?: string
  backgroundColor?: string
}

export function Waveform({
  data,
  width = 400,
  height = 100,
  color = '#00ff88',
  backgroundColor = '#1a1a2e',
}: WaveformProps) {
  const canvasRef = useRef<HTMLCanvasElement>(null)

  useEffect(() => {
    const canvas = canvasRef.current
    if (!canvas) return

    const ctx = canvas.getContext('2d')
    if (!ctx) return

    ctx.fillStyle = backgroundColor
    ctx.fillRect(0, 0, width, height)

    ctx.strokeStyle = color
    ctx.lineWidth = 1
    ctx.beginPath()

    const samples = Array.from(data)
    const step = Math.ceil(samples.length / width)
    const middle = height / 2

    for (let i = 0; i < width; i++) {
      const index = i * step
      const sample = samples[index] ?? 0
      const y = middle + sample * middle

      if (i === 0) {
        ctx.moveTo(i, y)
      } else {
        ctx.lineTo(i, y)
      }
    }

    ctx.stroke()
  }, [data, width, height, color, backgroundColor])

  return <canvas ref={canvasRef} width={width} height={height} />
}
