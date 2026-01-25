import { render, screen } from '@testing-library/react'
import App from '../../src/App'

describe('App', () => {
  test('renders main heading', () => {
    render(<App />)
    expect(screen.getByRole('heading', { name: /AI VST/i })).toBeInTheDocument()
  })

  test('renders description', () => {
    render(<App />)
    expect(screen.getByText(/AI-powered music creation/i)).toBeInTheDocument()
  })
})
