import { FastifyPluginAsync } from 'fastify'
import type { StemSeparationResult, ApiResponse } from '@ai-vst/types'

const INFERENCE_URL = process.env.INFERENCE_URL || 'http://localhost:8080'

function isInvalidMultipartError(error: unknown): boolean {
  return typeof error === 'object' && error !== null && 'code' in error
    ? (error as { code: string }).code === 'FST_INVALID_MULTIPART_CONTENT_TYPE'
    : false
}

export const stemRoutes: FastifyPluginAsync = async (fastify) => {
  fastify.post('/separate', async (request, reply) => {
    try {
      const data = await request.file()

      if (!data) {
        reply.code(400).send({
          success: false,
          error: { code: 'NO_FILE', message: 'No file uploaded' },
          meta: { requestId: crypto.randomUUID() },
        })
        return
      }

      const chunks: Buffer[] = []
      for await (const chunk of data.file) {
        chunks.push(chunk)
      }
      const fileBuffer = Buffer.concat(chunks)

      const blob = new Blob([fileBuffer], { type: data.mimetype || 'audio/wav' })
      const formData = new FormData()
      formData.append('file', blob, data.filename || 'audio.wav')

      const inferenceResponse = await fetch(`${INFERENCE_URL}/separate`, {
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
      if (isInvalidMultipartError(error)) {
        reply.code(400).send({
          success: false,
          error: { code: 'NO_FILE', message: 'No file uploaded' },
          meta: { requestId: crypto.randomUUID() },
        })
        return
      }

      fastify.log.error(error)
      reply.code(500).send({
        success: false,
        error: { code: 'UPLOAD_ERROR', message: String(error) },
        meta: { requestId: crypto.randomUUID() },
      })
    }
  })

  fastify.get<{ Params: { id: string } }>('/:id', async (request, reply) => {
    const { id } = request.params

    try {
      const inferenceResponse = await fetch(`${INFERENCE_URL}/separate/${id}`)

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
        progress?: number
        stems?: { drums?: string; bass?: string; other?: string; vocals?: string }
        midi?: { vocals?: string; bass?: string; other?: string }
        error?: string
      }

      if (job.status === 'completed' && job.stems) {
        const result: StemSeparationResult & {
          status: string
          progress?: number
          midi?: { vocals?: string; bass?: string; other?: string }
        } = {
          id: job.id,
          status: job.status,
          progress: job.progress,
          vocals: job.stems.vocals ? `${INFERENCE_URL}${job.stems.vocals}` : '',
          drums: job.stems.drums ? `${INFERENCE_URL}${job.stems.drums}` : '',
          bass: job.stems.bass ? `${INFERENCE_URL}${job.stems.bass}` : '',
          melody: '',
          other: job.stems.other ? `${INFERENCE_URL}${job.stems.other}` : '',
          midi: job.midi ? {
            vocals: job.midi.vocals ? `${INFERENCE_URL}${job.midi.vocals}` : undefined,
            bass: job.midi.bass ? `${INFERENCE_URL}${job.midi.bass}` : undefined,
            other: job.midi.other ? `${INFERENCE_URL}${job.midi.other}` : undefined,
          } : undefined,
        }

        const response: ApiResponse<typeof result> = {
          success: true,
          data: result,
          meta: { requestId: crypto.randomUUID() },
        }
        reply.send(response)
      } else if (job.status === 'failed') {
        reply.code(500).send({
          success: false,
          error: { code: 'SEPARATION_FAILED', message: job.error || 'Stem separation failed' },
          meta: { requestId: crypto.randomUUID() },
        })
      } else {
        const response: ApiResponse<{ id: string; status: string; progress?: number }> = {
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
