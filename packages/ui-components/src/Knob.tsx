import { useState, useCallback, useEffect, useRef } from 'react'

interface KnobProps {
  value: number
  min?: number
  max?: number
  onChange: (value: number) => void
  size?: number
  label?: string
}

export function Knob({
  value,
  min = 0,
  max = 100,
  onChange,
  size = 60,
  label,
}: KnobProps) {
  const [isDragging, setIsDragging] = useState(false)
  const startY = useRef(0)
  const startValue = useRef(value)

  const handleMouseDown = useCallback(
    (e: React.MouseEvent) => {
      setIsDragging(true)
      startY.current = e.clientY
      startValue.current = value
    },
    [value]
  )

  const handleMouseMove = useCallback(
    (e: MouseEvent) => {
      if (!isDragging) return

      const deltaY = startY.current - e.clientY
      const range = max - min
      const sensitivity = range / 100
      const newValue = Math.max(min, Math.min(max, startValue.current + deltaY * sensitivity))

      onChange(newValue)
    },
    [isDragging, min, max, onChange]
  )

  const handleMouseUp = useCallback(() => {
    setIsDragging(false)
  }, [])

  useEffect(() => {
    if (!isDragging) return

    window.addEventListener('mousemove', handleMouseMove)
    window.addEventListener('mouseup', handleMouseUp)

    return () => {
      window.removeEventListener('mousemove', handleMouseMove)
      window.removeEventListener('mouseup', handleMouseUp)
    }
  }, [isDragging, handleMouseMove, handleMouseUp])

  const rotation = ((value - min) / (max - min)) * 270 - 135

  return (
    <div
      style={{ width: size, textAlign: 'center', cursor: 'pointer' }}
      onMouseDown={handleMouseDown}
    >
      <div
        style={{
          width: size,
          height: size,
          borderRadius: '50%',
          background: '#2a2a3e',
          display: 'flex',
          alignItems: 'center',
          justifyContent: 'center',
          transform: `rotate(${rotation}deg)`,
        }}
      >
        <div
          style={{
            width: 4,
            height: size / 3,
            background: '#00ff88',
            borderRadius: 2,
            marginTop: -size / 4,
          }}
        />
      </div>
      {label && <div style={{ marginTop: 4, fontSize: 12 }}>{label}</div>}
      <div style={{ fontSize: 10, opacity: 0.7 }}>{Math.round(value)}</div>
    </div>
  )
}
