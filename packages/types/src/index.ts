export interface User {
  id: string
  email: string
  name: string
  tier: 'free' | 'creator' | 'pro' | 'studio'
  createdAt: Date
}

export interface GenerationRequest {
  prompt: string
  type: 'melody' | 'stems' | 'mix' | 'voice'
  parameters: GenerationParameters
}

export interface GenerationParameters {
  key?: string
  tempo?: number
  genre?: string
  duration?: number
  durationMs?: number
  temperature?: number
  topk?: number
  cfgScale?: number
}

export interface GenerationResult {
  id: string
  status: 'pending' | 'processing' | 'completed' | 'failed'
  type: GenerationRequest['type']
  outputUrl?: string
  midiUrl?: string
  error?: string
  createdAt: Date
  completedAt?: Date
}

export interface StemSeparationResult {
  id: string
  vocals?: string
  drums?: string
  bass?: string
  melody?: string
  other?: string
}

export interface MixAnalysis {
  loudness: number
  dynamicRange: number
  frequencyBalance: Record<string, number>
  stereoWidth: number
  suggestions: MixSuggestion[]
}

export interface MixSuggestion {
  type: 'eq' | 'compression' | 'stereo' | 'level'
  target: string
  recommendation: string
  parameters?: Record<string, number>
}

export interface ApiResponse<T> {
  success: boolean
  data?: T
  error?: {
    code: string
    message: string
    details?: Record<string, string>
  }
  meta?: {
    requestId: string
    processingTime?: number
    progress?: number
  }
}
