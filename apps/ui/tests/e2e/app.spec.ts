import { test, expect } from '@playwright/test'

test.describe('AI VST App', () => {
  test.beforeEach(async ({ page }) => {
    await page.goto('/')
  })

  test('displays main heading', async ({ page }) => {
    await expect(page.getByRole('heading', { name: /AI VST/i })).toBeVisible()
  })

  test('displays description text', async ({ page }) => {
    await expect(page.getByText(/AI-powered music creation/i)).toBeVisible()
  })
})
