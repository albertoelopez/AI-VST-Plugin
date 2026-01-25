import { render, screen } from '@testing-library/react'
import { Button } from './Button'

describe('Button', () => {
  test('renders children', () => {
    render(<Button>Click me</Button>)
    expect(screen.getByRole('button', { name: /click me/i })).toBeInTheDocument()
  })

  test('shows loading text when loading', () => {
    render(<Button loading>Click</Button>)
    expect(screen.getByText(/loading/i)).toBeInTheDocument()
  })

  test('is disabled when loading', () => {
    render(<Button loading>Click</Button>)
    expect(screen.getByRole('button')).toBeDisabled()
  })

  test('applies variant data attribute', () => {
    render(<Button variant="secondary">Click</Button>)
    expect(screen.getByRole('button')).toHaveAttribute('data-variant', 'secondary')
  })
})
