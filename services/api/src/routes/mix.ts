import { FastifyPluginAsync } from 'fastify'
import type { MixAnalysis, ApiResponse } from '@ai-vst/types'

const INFERENCE_URL = process.env.INFERENCE_URL || 'http://localhost:8080'

function isInvalidMultipartError(error: unknown): boolean {
  return typeof error === 'object' && error !== null && 'code' in error
    ? (error as { code: string }).code === 'FST_INVALID_MULTIPART_CONTENT_TYPE'
    : false
}

export const mixRoutes: FastifyPluginAsync = async (fastify) => {
  fastify.post('/analyze', async (request, reply) => {
    let data
    try {
      data = await request.file()
    } catch (error) {
      if (isInvalidMultipartError(error)) {
        return reply.status(400).send({
          success: false,
          error: { code: 'NO_FILE', message: 'No audio file provided' },
        })
      }
      throw error
    }

    if (!data) {
      return reply.status(400).send({
        success: false,
        error: { code: 'NO_FILE', message: 'No audio file provided' },
      })
    }

    await data.toBuffer()

    const result: MixAnalysis = {
      loudness: -14.2,
      dynamicRange: 8.5,
      frequencyBalance: {
        sub: 0.12,
        bass: 0.18,
        lowMid: 0.22,
        mid: 0.25,
        highMid: 0.15,
        high: 0.08,
      },
      stereoWidth: 0.72,
      suggestions: [
        {
          type: 'eq',
          target: 'master',
          recommendation: 'Slight boost at 3kHz for presence',
          parameters: { frequency: 3000, gain: 1.5, q: 1.2 },
        },
        {
          type: 'compression',
          target: 'master',
          recommendation: 'Light compression for glue',
          parameters: { threshold: -18, ratio: 2, attack: 30, release: 100 },
        },
      ],
    }

    const response: ApiResponse<MixAnalysis> = {
      success: true,
      data: result,
      meta: { requestId: crypto.randomUUID(), processingTime: 1250 },
    }

    reply.send(response)
  })

  fastify.post('/process', async (request, reply) => {
    try {
      let data
      try {
        data = await request.file()
      } catch (error) {
        if (isInvalidMultipartError(error)) {
          return reply.status(400).send({
            success: false,
            error: { code: 'NO_FILE', message: 'No audio file provided' },
          })
        }
        throw error
      }

      if (!data) {
        return reply.status(400).send({
          success: false,
          error: { code: 'NO_FILE', message: 'No audio file provided' },
        })
      }

      const chunks: Buffer[] = []
      for await (const chunk of data.file) {
        chunks.push(chunk)
      }
      const fileBuffer = Buffer.concat(chunks)

      const queryParams = request.query as { eq?: string; compression?: string; stereo?: string }
      const eq = queryParams.eq !== 'false'
      const compression = queryParams.compression !== 'false'
      const stereo = queryParams.stereo !== 'false'

      const blob = new Blob([fileBuffer], { type: data.mimetype || 'audio/wav' })
      const formData = new FormData()
      formData.append('file', blob, data.filename || 'audio.wav')

      const url = new URL(`${INFERENCE_URL}/mix/process`)
      url.searchParams.set('eq', String(eq))
      url.searchParams.set('compression', String(compression))
      url.searchParams.set('stereo', String(stereo))

      const inferenceResponse = await fetch(url.toString(), {
        method: 'POST',
        body: formData,
      })

      if (!inferenceResponse.ok) {
        const errorText = await inferenceResponse.text()
        throw new Error(`Inference service error: ${errorText}`)
      }

      const result = await inferenceResponse.json() as { id: string; status: string }

      const response: ApiResponse<{ id: string; status: string }> = {
        success: true,
        data: { id: result.id, status: result.status },
        meta: { requestId: crypto.randomUUID() },
      }

      reply.code(201).send(response)
    } catch (error) {
      fastify.log.error(error)
      reply.code(500).send({
        success: false,
        error: { code: 'PROCESS_ERROR', message: String(error) },
        meta: { requestId: crypto.randomUUID() },
      })
    }
  })

  fastify.get<{ Params: { id: string } }>('/:id', async (request, reply) => {
    const { id } = request.params

    try {
      const inferenceResponse = await fetch(`${INFERENCE_URL}/mix/${id}`)

      if (!inferenceResponse.ok) {
        if (inferenceResponse.status === 404) {
          reply.code(404).send({
            success: false,
            error: { code: 'NOT_FOUND', message: 'Job not found' },
            meta: { requestId: crypto.randomUUID() },
          })
          return
        }
        throw new Error(`Inference service error: ${inferenceResponse.statusText}`)
      }

      const job = await inferenceResponse.json() as {
        id: string
        status: string
        progress: number
        outputUrl?: string
        error?: string
      }

      if (job.status === 'completed' && job.outputUrl) {
        const response: ApiResponse<{ id: string; status: string; outputUrl: string }> = {
          success: true,
          data: {
            id: job.id,
            status: job.status,
            outputUrl: `${INFERENCE_URL}${job.outputUrl}`,
          },
          meta: { requestId: crypto.randomUUID() },
        }
        reply.send(response)
      } else if (job.status === 'failed') {
        reply.code(500).send({
          success: false,
          error: { code: 'PROCESS_FAILED', message: job.error || 'Mix processing failed' },
          meta: { requestId: crypto.randomUUID() },
        })
      } else {
        const response: ApiResponse<{ id: string; status: string; progress: number }> = {
          success: true,
          data: { id, status: job.status, progress: job.progress },
          meta: { requestId: crypto.randomUUID() },
        }
        reply.send(response)
      }
    } catch (error) {
      fastify.log.error(error)
      reply.code(500).send({
        success: false,
        error: { code: 'FETCH_ERROR', message: String(error) },
        meta: { requestId: crypto.randomUUID() },
      })
    }
  })
}
