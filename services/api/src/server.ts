import Fastify from 'fastify'
import cors from '@fastify/cors'
import multipart from '@fastify/multipart'
import { generationRoutes } from './routes/generation'
import { stemRoutes } from './routes/stems'
import { mixRoutes } from './routes/mix'

const fastify = Fastify({
  logger: true,
})

async function start() {
  await fastify.register(cors, {
    origin: true,
  })

  await fastify.register(multipart, {
    limits: {
      fileSize: 100 * 1024 * 1024,
    },
  })

  await fastify.register(generationRoutes, { prefix: '/api/v1/generations' })
  await fastify.register(stemRoutes, { prefix: '/api/v1/stems' })
  await fastify.register(mixRoutes, { prefix: '/api/v1/mix' })

  fastify.get('/health', async () => {
    return { status: 'ok', timestamp: new Date().toISOString() }
  })

  fastify.get('/api/v1/health', async () => {
    return { status: 'ok', timestamp: new Date().toISOString() }
  })

  try {
    const port = parseInt(process.env.PORT || '3001', 10)
    await fastify.listen({ port, host: '0.0.0.0' })
  } catch (err) {
    fastify.log.error(err)
    process.exit(1)
  }
}

start()
