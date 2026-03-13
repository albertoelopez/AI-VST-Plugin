# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

AI-powered VST3 plugin for music generation, stem separation, and mix analysis. Built with JUCE (C++), Fastify (Node.js API), and FastAPI (Python ML inference), using the HeartMuLa 3B model for music generation.

## Architecture

Three-tier architecture:

1. **JUCE C++ Plugin** (`plugin/`) - VST3 plugin with audio processing and UI
2. **Fastify API Gateway** (`services/api/`) - Node.js REST API (port 3001)
3. **FastAPI ML Service** (`services/inference/`) - Python inference server (port 8080)
4. **Shared Packages** (`packages/`) - TypeScript types and utilities
5. **Web UI** (`apps/ui/`) - React development interface

### Key Communication Flow

- Plugin uses `ApiClient` (JUCE C++) to communicate with API Gateway via HTTP
- API Gateway forwards ML requests to inference service
- Plugin stores generation/stem/mix history in `HistoryManager` (ValueTree-based)
- UI panels: `GenerationPanel`, `StemSeparationPanel`, `MixAnalysisPanel`

## Common Commands

### TypeScript/Node.js Development

```bash
npm install                    # Install all workspace dependencies
npm run dev                    # Start all services in dev mode (uses Turbo)
npm run build                  # Build all packages and services
npm test                       # Run all tests (Jest + Playwright)
npm run test:unit              # Run Jest unit tests only
npm run test:e2e               # Run Playwright E2E tests only
npm run test:coverage          # Run tests with coverage
npm run lint                   # Lint TypeScript code
npm run typecheck              # Type-check without emitting
npm run format                 # Format code with Prettier
```

### Individual Service Commands

```bash
# API Gateway (services/api/)
cd services/api
npm run dev                    # Start in watch mode (tsx)
npm run build                  # Compile to dist/
npm test                       # Run Jest tests

# Web UI (apps/ui/)
cd apps/ui
npm run dev                    # Start Vite dev server
npm run build                  # Build for production
npm run preview               # Preview production build
npm run test:e2e              # Run Playwright E2E tests
```

### Running a Single Test File

```bash
# Jest (unit tests)
cd services/api
npx jest src/routes/routes.test.ts

# Playwright (E2E tests)
npx playwright test apps/ui/tests/e2e/generation.spec.ts
```

### C++ Plugin Development

```bash
# Build plugin (Release mode)
npm run plugin:build
# OR manually:
cd plugin && ./build.sh

# Build in Debug mode
npm run plugin:build:debug
# OR manually:
cd plugin && ./build.sh Debug

# Run plugin tests
cd plugin/build
ctest

# Run standalone plugin
./plugin/build/AIVST_artefacts/Release/Standalone/AI\ VST

# Clean plugin build
npm run plugin:clean
```

**Important**: JUCE must be cloned into `plugin/JUCE/` before building. The build script auto-clones JUCE 7.0.9 if missing.

### Python Inference Service

```bash
cd services/inference
pip install -r requirements.txt
pip install basic-pitch          # For MIDI extraction
python main.py                   # Start on port 8080
```

## Development Workflow

### Prerequisites

- **HeartMuLa Model**: Clone the HeartMuLa repository into `heartlib/` at project root
- **JUCE Framework**: Auto-installed by `plugin/build.sh` or clone manually to `plugin/JUCE/`

### Starting Full Stack

1. Start inference service: `cd services/inference && python main.py`
2. Start API gateway: `cd services/api && npm run dev`
3. Launch plugin: `./plugin/build/AIVST_artefacts/Release/Standalone/AI\ VST`

Or use the web UI for development:
```bash
cd apps/ui && npm run dev
```

### Plugin Architecture Details

**PluginProcessor** (`plugin/Source/PluginProcessor.h/cpp`)
- Main audio processor, manages recording/playback
- Owns `ApiClient` and `HistoryManager`
- Handles audio buffer management for generated/recorded audio

**ApiClient** (`plugin/Source/ApiClient.h/cpp`)
- HTTP client using JUCE's URL class with CURL backend
- All API calls are async with callback-based responses
- Returns typed result structs: `GenerationResult`, `StemSeparationResult`, `MixAnalysisResult`, `MixProcessResult`

**HistoryManager** (`plugin/Source/HistoryManager.h/cpp`)
- Stores generation/stem/mix history using JUCE ValueTree
- Three separate trees: `generationHistory`, `stemHistory`, `mixHistory`
- Persists to plugin state automatically

**UI Panels**
- `GenerationPanel` - Text prompt → music generation
- `StemSeparationPanel` - Audio → 4 stems (vocals/drums/bass/other) + optional MIDI
- `MixAnalysisPanel` - Audio analysis (LUFS, dynamic range, stereo width) + enhancements

**CustomLookAndFeel** (`plugin/Source/CustomLookAndFeel.h/cpp`)
- Consistent dark theme across all UI components
- Custom knob rendering, button styles, panel backgrounds

### API Endpoints

All endpoints use `/api/v1/` prefix:

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/health` | GET | Health check (also at `/api/v1/health`) |
| `/api/v1/generations` | POST | Start music generation |
| `/api/v1/generations/:id` | GET | Poll generation status |
| `/api/v1/stems/separate` | POST | Start stem separation |
| `/api/v1/stems/:id` | GET | Poll separation status |
| `/api/v1/mix/analyze` | POST | Analyze audio mix |
| `/api/v1/mix/process` | POST | Apply enhancements (EQ/compression/stereo) |
| `/api/v1/mix/:id` | GET | Poll processing status |

### Workspace Structure

This is a **Turborepo monorepo** with npm workspaces:

- `apps/*` - Application code (UI)
- `packages/*` - Shared libraries (`types`, `ui-components`, `audio-utils`, `api-client`)
- `services/*` - Backend services (API gateway, inference)

**Build order** (managed by Turbo):
1. Packages build first (types, ui-components, etc.)
2. Services/apps depend on built packages

**Important**: Always run `npm run build` from root before testing to ensure packages are up-to-date.

### Testing Strategy

- **Unit tests**: Jest for TypeScript (services/api, packages)
- **E2E tests**: Playwright for UI workflows (apps/ui/tests/e2e/)
- **C++ tests**: CTest for plugin components (plugin/tests/)

The `playwright.config.ts` at root configures E2E tests to auto-start the Vite dev server on port 4173.

### TypeScript Configuration

Root `tsconfig.json` sets project defaults (ES2022, strict mode, bundler resolution). Each package/service extends this with their own `tsconfig.json`.

**Key settings**:
- `moduleResolution: "bundler"` - Modern module resolution
- `strict: true` - Full type safety
- `noUnusedLocals/Parameters: true` - Enforce clean code

## Common Patterns

### Adding a New API Endpoint

1. Define types in `packages/types/src/index.ts`
2. Add route handler in `services/api/src/routes/`
3. Register route in `services/api/src/server.ts`
4. Update `ApiClient.h/cpp` with C++ method + result struct
5. Add corresponding panel UI logic if needed

### Adding a New Plugin Panel

1. Create header/source files: `plugin/Source/MyPanel.h` and `plugin/Source/MyPanel.cpp`
2. Add to `CMakeLists.txt` in `target_sources(AIVST ...)`
3. Instantiate in `PluginEditor.cpp`
4. Use `processor.getApiClient()` for API calls
5. Use `processor.getHistoryManager()` to persist state

### Working with JUCE ValueTree (History)

```cpp
// Add item to history
auto item = juce::ValueTree("generation");
item.setProperty("id", generationId, nullptr);
item.setProperty("prompt", prompt, nullptr);
historyManager.addGeneration(item);

// Iterate history
for (int i = 0; i < historyManager.getGenerationHistory().getNumChildren(); i++) {
    auto item = historyManager.getGenerationHistory().getChild(i);
    auto id = item.getProperty("id").toString();
}
```

## Important Notes

- **API Gateway** runs on port 3001 by default (configurable via `PORT` env var)
- **Inference Service** runs on port 8080 (hardcoded in Python)
- **Plugin** connects to `http://localhost:3001` by default
- **File uploads** limited to 100MB (multipart config in API gateway)
- **VST3 install location**: `~/.vst3/AI VST.vst3` (Linux), `~/Library/Audio/Plug-Ins/VST3/` (macOS)
- **HeartMuLa model** requires separate cloning and is not included in this repo
