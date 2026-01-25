import { FastifyPluginAsync } from 'fastify'
import type { GenerationRequest, GenerationResult, ApiResponse } from '@ai-vst/types'

const INFERENCE_URL = process.env.INFERENCE_URL || 'http://localhost:8080'

interface InferenceJob {
  id: string
  status: string
  progress: number
  audioUrl: string | null
  error: string | null
}

export const generationRoutes: FastifyPluginAsync = async (fastify) => {
  fastify.post<{ Body: GenerationRequest }>('/', async (request, reply) => {
    const { prompt, type, parameters } = request.body

    try {
      const inferenceResponse = await fetch(`${INFERENCE_URL}/generate`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({
          prompt,
          type,
          key: parameters?.key || 'C',
          tempo: parameters?.tempo || 120,
          max_length_ms: parameters?.durationMs || 30000,
          temperature: parameters?.temperature || 1.0,
          topk: parameters?.topk || 50,
          cfg_scale: parameters?.cfgScale || 1.5,
        }),
      })

      if (!inferenceResponse.ok) {
        throw new Error(`Inference service error: ${inferenceResponse.statusText}`)
      }

      const job: InferenceJob = await inferenceResponse.json()

      const result: GenerationResult = {
        id: job.id,
        status: 'pending',
        type,
        createdAt: new Date(),
      }

      const response: ApiResponse<GenerationResult> = {
        success: true,
        data: result,
        meta: { requestId: crypto.randomUUID() },
      }

      reply.code(201).send(response)
    } catch (error) {
      fastify.log.error(error)
      reply.code(500).send({
        success: false,
        error: { code: 'INFERENCE_ERROR', message: String(error) },
        meta: { requestId: crypto.randomUUID() },
      })
    }
  })

  fastify.get<{ Params: { id: string } }>('/:id', async (request, reply) => {
    const { id } = request.params

    try {
      const inferenceResponse = await fetch(`${INFERENCE_URL}/jobs/${id}`)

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

      const job: InferenceJob = await inferenceResponse.json()

      const statusMap: Record<string, GenerationResult['status']> = {
        pending: 'pending',
        processing: 'processing',
        completed: 'completed',
        failed: 'failed',
      }

      const result: GenerationResult = {
        id: job.id,
        status: statusMap[job.status] || 'pending',
        type: 'melody',
        createdAt: new Date(),
        ...(job.status === 'completed' && job.audioUrl && {
          outputUrl: `${INFERENCE_URL}${job.audioUrl}`,
          completedAt: new Date(),
        }),
        ...(job.error && { error: job.error }),
      }

      const response: ApiResponse<GenerationResult> = {
        success: true,
        data: result,
        meta: { requestId: crypto.randomUUID(), progress: job.progress },
      }

      reply.send(response)
    } catch (error) {
      fastify.log.error(error)
      reply.code(500).send({
        success: false,
        error: { code: 'INFERENCE_ERROR', message: String(error) },
        meta: { requestId: crypto.randomUUID() },
      })
    }
  })
}
