import Fastify, { FastifyInstance } from 'fastify'
import multipart from '@fastify/multipart'
import { generationRoutes } from './generation'
import { stemRoutes } from './stems'
import { mixRoutes } from './mix'

const mockedFetch = jest.fn()
globalThis.fetch = mockedFetch as unknown as typeof fetch

async function createTestApp(): Promise<FastifyInstance> {
  const app = Fastify()
  await app.register(multipart)
  await app.register(generationRoutes, { prefix: '/api/v1/generations' })
  await app.register(stemRoutes, { prefix: '/api/v1/stems' })
  await app.register(mixRoutes, { prefix: '/api/v1/mix' })
  return app
}

describe('API routes', () => {
  beforeEach(() => {
    mockedFetch.mockReset()
  })

  test('POST /api/v1/generations creates a generation job', async () => {
    const app = await createTestApp()
    mockedFetch.mockResolvedValue({
      ok: true,
      json: async () => ({
        id: 'gen-123',
        status: 'pending',
        progress: 0,
        audioUrl: null,
        error: null,
      }),
    })

    const response = await app.inject({
      method: 'POST',
      url: '/api/v1/generations',
      payload: {
        prompt: 'lofi piano',
        type: 'melody',
        parameters: { key: 'C', tempo: 120, durationMs: 10000 },
      },
    })

    expect(response.statusCode).toBe(201)
    const body = response.json()
    expect(body.success).toBe(true)
    expect(body.data.id).toBe('gen-123')
    expect(mockedFetch).toHaveBeenCalledWith(
      'http://localhost:8080/generate',
      expect.objectContaining({ method: 'POST' })
    )
    await app.close()
  })

  test('GET /api/v1/generations/:id returns NOT_FOUND on missing job', async () => {
    const app = await createTestApp()
    mockedFetch.mockResolvedValue({
      ok: false,
      status: 404,
    })

    const response = await app.inject({
      method: 'GET',
      url: '/api/v1/generations/missing-id',
    })

    expect(response.statusCode).toBe(404)
    const body = response.json()
    expect(body.success).toBe(false)
    expect(body.error.code).toBe('NOT_FOUND')
    await app.close()
  })

  test('POST /api/v1/stems/separate returns NO_FILE when upload is missing', async () => {
    const app = await createTestApp()

    const response = await app.inject({
      method: 'POST',
      url: '/api/v1/stems/separate',
    })

    expect(response.statusCode).toBe(400)
    const body = response.json()
    expect(body.success).toBe(false)
    expect(body.error.code).toBe('NO_FILE')
    await app.close()
  })

  test('GET /api/v1/stems/:id returns completed stem URLs', async () => {
    const app = await createTestApp()
    mockedFetch.mockResolvedValue({
      ok: true,
      json: async () => ({
        id: 'stem-1',
        status: 'completed',
        stems: {
          vocals: '/files/vocals.wav',
          drums: '/files/drums.wav',
          bass: '/files/bass.wav',
          other: '/files/other.wav',
        },
      }),
    })

    const response = await app.inject({
      method: 'GET',
      url: '/api/v1/stems/stem-1',
    })

    expect(response.statusCode).toBe(200)
    const body = response.json()
    expect(body.success).toBe(true)
    expect(body.data.vocals).toBe('http://localhost:8080/files/vocals.wav')
    expect(body.data.drums).toBe('http://localhost:8080/files/drums.wav')
    await app.close()
  })

  test('POST /api/v1/mix/analyze returns NO_FILE when upload is missing', async () => {
    const app = await createTestApp()

    const response = await app.inject({
      method: 'POST',
      url: '/api/v1/mix/analyze',
    })

    expect(response.statusCode).toBe(400)
    const body = response.json()
    expect(body.success).toBe(false)
    expect(body.error.code).toBe('NO_FILE')
    await app.close()
  })

  test('GET /api/v1/mix/:id returns completed processing output', async () => {
    const app = await createTestApp()
    mockedFetch.mockResolvedValue({
      ok: true,
      json: async () => ({
        id: 'mix-1',
        status: 'completed',
        progress: 100,
        outputUrl: '/mix/out.wav',
      }),
    })

    const response = await app.inject({
      method: 'GET',
      url: '/api/v1/mix/mix-1',
    })

    expect(response.statusCode).toBe(200)
    const body = response.json()
    expect(body.success).toBe(true)
    expect(body.data.outputUrl).toBe('http://localhost:8080/mix/out.wav')
    await app.close()
  })
})
