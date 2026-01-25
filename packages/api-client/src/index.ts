import type { ApiResponse, GenerationRequest, GenerationResult, StemSeparationResult, MixAnalysis } from '@ai-vst/types'

export class ApiClient {
  private baseUrl: string
  private apiKey: string

  constructor(config: { baseUrl: string; apiKey: string }) {
    this.baseUrl = config.baseUrl
    this.apiKey = config.apiKey
  }

  private async request<T>(
    endpoint: string,
    options: RequestInit = {}
  ): Promise<ApiResponse<T>> {
    const response = await fetch(`${this.baseUrl}${endpoint}`, {
      ...options,
      headers: {
        'Content-Type': 'application/json',
        Authorization: `Bearer ${this.apiKey}`,
        ...options.headers,
      },
    })

    return response.json()
  }

  async generate(request: GenerationRequest): Promise<ApiResponse<GenerationResult>> {
    return this.request<GenerationResult>('/generations', {
      method: 'POST',
      body: JSON.stringify(request),
    })
  }

  async getGeneration(id: string): Promise<ApiResponse<GenerationResult>> {
    return this.request<GenerationResult>(`/generations/${id}`)
  }

  async separateStems(audioUrl: string): Promise<ApiResponse<StemSeparationResult>> {
    return this.request<StemSeparationResult>('/stems/separate', {
      method: 'POST',
      body: JSON.stringify({ audioUrl }),
    })
  }

  async analyzeMix(audioUrl: string): Promise<ApiResponse<MixAnalysis>> {
    return this.request<MixAnalysis>('/mix/analyze', {
      method: 'POST',
      body: JSON.stringify({ audioUrl }),
    })
  }
}

export const createApiClient = (config: { baseUrl: string; apiKey: string }) => {
  return new ApiClient(config)
}
