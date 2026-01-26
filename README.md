# AI VST Plugin

An AI-powered VST plugin for music generation, stem separation, and intelligent mix analysis using the HeartMuLa 3B model.

![AI VST](https://img.shields.io/badge/VST3-Compatible-blue) ![License](https://img.shields.io/badge/License-MIT-green) ![Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20macOS%20%7C%20Windows-lightgrey)

## Features

### 🎵 Music Generation
- Generate melodies, drums, bass, and full arrangements from text prompts
- Customizable key, tempo, and generation parameters
- Real-time progress tracking

### 🎚️ Stem Separation
- Separate audio into 4 stems: vocals, drums, bass, other
- Powered by Demucs htdemucs model
- Export stems as WAV audio files
- **MIDI extraction** from melodic stems using basic-pitch

### 🎛️ Mix Analysis & Enhancement
- Analyze loudness (LUFS), dynamic range, and stereo width
- AI-powered audio enhancements:
  - EQ Optimization
  - Dynamic Compression
  - Stereo Enhancement
- Download processed audio

## Architecture

```
ai_vst/
├── plugin/                 # JUCE C++ VST Plugin
│   ├── Source/            # Plugin source code
│   └── CMakeLists.txt     # CMake build configuration
├── services/
│   ├── api/               # Fastify API Gateway (Node.js)
│   └── inference/         # FastAPI Inference Service (Python)
├── packages/              # Shared TypeScript packages
└── apps/                  # Web UI (React)
```

## Prerequisites

- **CMake** 3.22+
- **C++ Compiler** with C++17 support
- **Node.js** 18+
- **Python** 3.10+
- **CUDA** (optional, for GPU acceleration)

### External Dependencies

Clone these into the project root:

```bash
# JUCE Framework
git clone https://github.com/juce-framework/JUCE.git plugin/JUCE

# HeartMuLa Model (requires access)
git clone <heartlib-repo-url> heartlib
```

## Installation

### 1. Install Node.js Dependencies

```bash
npm install
```

### 2. Install Python Dependencies

```bash
cd services/inference
pip install -r requirements.txt
pip install basic-pitch  # For MIDI extraction
```

### 3. Build the Plugin

```bash
cd plugin
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

The VST3 plugin will be installed to `~/.vst3/AI VST.vst3`

## Running the Services

### Start the Inference Service (Port 8080)

```bash
cd services/inference
python main.py
```

### Start the API Gateway (Port 3000)

```bash
cd services/api
npm run dev
```

### Launch the Plugin

```bash
./plugin/build/AIVST_artefacts/Release/Standalone/AI\ VST
```

Or load `AI VST.vst3` in your DAW.

## Usage

### Generate Tab
1. Enter a text prompt describing the music you want
2. Select type (Melody, Drums, Bass, Full)
3. Choose key and tempo
4. Click **Generate**
5. Click **Download** when complete

### Stems Tab
1. Drop an audio file or click **Browse**
2. Click **Separate Stems**
3. Toggle which stems to export (Vocals, Drums, Bass, Other)
4. Select export options: **WAV Audio** and/or **MIDI Notes**
5. Click **Export Stems**

### Mix Tab
1. Drop an audio file or click **Browse**
2. Click **Analyze Mix** to see loudness, dynamic range, and stereo width
3. Select enhancements: EQ, Compression, Stereo
4. Click **Apply Enhancements**
5. Click **Download Processed** to save the enhanced audio

## Development

### Project Structure

| Directory | Description |
|-----------|-------------|
| `plugin/Source/` | JUCE C++ plugin code |
| `services/api/` | Fastify API gateway |
| `services/inference/` | FastAPI ML inference |
| `packages/types/` | Shared TypeScript types |

### Key Files

- `plugin/Source/PluginProcessor.cpp` - Audio processing
- `plugin/Source/PluginEditor.cpp` - UI layout
- `plugin/Source/GenerationPanel.cpp` - Music generation UI
- `plugin/Source/StemSeparationPanel.cpp` - Stem separation UI
- `plugin/Source/MixAnalysisPanel.cpp` - Mix analysis UI
- `services/inference/main.py` - ML model inference

### Running Tests

```bash
# TypeScript tests
npm test

# Plugin tests
cd plugin/build
ctest
```

## API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/health` | GET | Health check |
| `/generations` | POST | Start music generation |
| `/generations/:id` | GET | Get generation status |
| `/stems/separate` | POST | Start stem separation |
| `/stems/:id` | GET | Get separation status |
| `/mix/analyze` | POST | Analyze audio mix |
| `/mix/process` | POST | Apply enhancements |
| `/mix/:id` | GET | Get processing status |

## Tech Stack

- **Plugin**: JUCE 7, C++17
- **API**: Fastify, TypeScript
- **Inference**: FastAPI, PyTorch, torchaudio
- **ML Models**: HeartMuLa 3B, Demucs, basic-pitch
- **Build**: CMake, Turborepo

## License

MIT License - see [LICENSE](LICENSE) for details.

## Acknowledgments

- [JUCE](https://juce.com/) - Cross-platform C++ framework
- [HeartMuLa](https://github.com/xai4se/heartmula) - Music generation model
- [Demucs](https://github.com/facebookresearch/demucs) - Source separation
- [basic-pitch](https://github.com/spotify/basic-pitch) - Audio to MIDI
