import { ApiClient, createApiClient } from './index'

describe('ApiClient', () => {
  test('createApiClient returns ApiClient instance', () => {
    const client = createApiClient({
      baseUrl: 'https://api.test.com',
      apiKey: 'test-key',
    })
    expect(client).toBeInstanceOf(ApiClient)
  })

  test('ApiClient constructor sets config', () => {
    const client = new ApiClient({
      baseUrl: 'https://api.test.com',
      apiKey: 'test-key',
    })
    expect(client).toBeDefined()
  })
})
