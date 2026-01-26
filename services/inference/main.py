from fastapi import FastAPI, BackgroundTasks, HTTPException, UploadFile, File
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel
from typing import Optional, Dict
import torch
import torchaudio
import uuid
import os
import sys
import shutil
from pathlib import Path

HEARTLIB_PATH = Path(__file__).parent.parent.parent / "heartlib"
sys.path.insert(0, str(HEARTLIB_PATH / "src"))

from heartlib import HeartMuLaGenPipeline

app = FastAPI(title="HeartMuLa Inference Service")

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

OUTPUT_DIR = Path(__file__).parent / "outputs"
OUTPUT_DIR.mkdir(exist_ok=True)

app.mount("/outputs", StaticFiles(directory=str(OUTPUT_DIR)), name="outputs")

MODEL_PATH = str(HEARTLIB_PATH / "ckpt")
pipeline: Optional[HeartMuLaGenPipeline] = None
separator = None
jobs: Dict[str, dict] = {}
stem_jobs: Dict[str, dict] = {}

UPLOAD_DIR = Path(__file__).parent / "uploads"
UPLOAD_DIR.mkdir(exist_ok=True)


class GenerateRequest(BaseModel):
    prompt: str
    type: str = "melody"
    key: str = "C"
    tempo: int = 120
    max_length_ms: int = 30000
    temperature: float = 1.0
    topk: int = 50
    cfg_scale: float = 1.5


class JobStatus(BaseModel):
    id: str
    status: str
    progress: float
    audioUrl: Optional[str] = None
    error: Optional[str] = None


def get_pipeline():
    global pipeline
    if pipeline is None:
        print("Loading HeartMuLa pipeline...")
        device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
        pipeline = HeartMuLaGenPipeline.from_pretrained(
            MODEL_PATH,
            device={"mula": device, "codec": device},
            dtype={"mula": torch.bfloat16 if torch.cuda.is_available() else torch.float32,
                   "codec": torch.float32},
            version="3B",
            lazy_load=True,
        )
        print("HeartMuLa pipeline loaded!")
    return pipeline


def get_separator():
    global separator
    if separator is None:
        print("Loading Demucs separator...")
        from demucs.pretrained import get_model
        from demucs.apply import apply_model
        separator = get_model("htdemucs")
        device = torch.device("cuda" if torch.cuda.is_available() else "cpu")
        separator.to(device)
        print("Demucs separator loaded!")
    return separator


def audio_to_midi(audio_path: Path, output_path: Path, sample_rate: int = 44100):
    try:
        from basic_pitch.inference import predict_and_save
        from basic_pitch import ICASSP_2022_MODEL_PATH
        predict_and_save(
            [str(audio_path)],
            str(output_path.parent),
            save_midi=True,
            sonify_midi=False,
            save_model_outputs=False,
            save_notes=False,
            model_or_model_path=ICASSP_2022_MODEL_PATH,
        )
        generated_midi = output_path.parent / f"{audio_path.stem}_basic_pitch.mid"
        if generated_midi.exists():
            generated_midi.rename(output_path)
            return True
    except Exception as e:
        print(f"MIDI conversion error for {audio_path}: {e}")
    return False


def run_stem_separation(job_id: str, input_path: Path):
    try:
        stem_jobs[job_id]["status"] = "processing"
        stem_jobs[job_id]["progress"] = 0.1

        from demucs.apply import apply_model

        sep = get_separator()
        device = next(sep.parameters()).device

        stem_jobs[job_id]["progress"] = 0.2

        waveform, sr = torchaudio.load(str(input_path))
        if sr != sep.samplerate:
            resampler = torchaudio.transforms.Resample(sr, sep.samplerate)
            waveform = resampler(waveform)

        if waveform.dim() == 1:
            waveform = waveform.unsqueeze(0)
        if waveform.shape[0] == 1:
            waveform = waveform.repeat(2, 1)

        stem_jobs[job_id]["progress"] = 0.4

        ref = waveform.mean(0)
        waveform = (waveform - ref.mean()) / ref.std()

        with torch.no_grad():
            sources = apply_model(sep, waveform.unsqueeze(0).to(device), progress=False)[0]

        sources = sources * ref.std() + ref.mean()

        stem_jobs[job_id]["progress"] = 0.6

        stem_names = sep.sources
        stem_urls = {}
        midi_urls = {}

        for i, name in enumerate(stem_names):
            stem_path = OUTPUT_DIR / f"{job_id}_{name}.wav"
            torchaudio.save(str(stem_path), sources[i].cpu(), sep.samplerate)
            stem_urls[name] = f"/outputs/{job_id}_{name}.wav"

        stem_jobs[job_id]["progress"] = 0.8
        stem_jobs[job_id]["stems"] = stem_urls

        melodic_stems = ["vocals", "bass", "other"]
        for name in melodic_stems:
            if name in stem_urls:
                stem_audio_path = OUTPUT_DIR / f"{job_id}_{name}.wav"
                midi_path = OUTPUT_DIR / f"{job_id}_{name}.mid"
                if audio_to_midi(stem_audio_path, midi_path, sep.samplerate):
                    midi_urls[name] = f"/outputs/{job_id}_{name}.mid"

        stem_jobs[job_id]["progress"] = 1.0
        stem_jobs[job_id]["status"] = "completed"
        stem_jobs[job_id]["midi"] = midi_urls

    except Exception as e:
        stem_jobs[job_id]["status"] = "failed"
        stem_jobs[job_id]["error"] = str(e)
        print(f"Stem separation error: {e}")


def prompt_to_tags(prompt: str, music_type: str, key: str, tempo: int) -> str:
    tags = []

    type_tags = {
        "melody": ["melodic", "instrumental"],
        "drums": ["drums", "percussion", "rhythmic"],
        "bass": ["bass", "low-frequency"],
        "full": ["full-arrangement", "complete"],
    }
    tags.extend(type_tags.get(music_type, ["instrumental"]))

    key_tags = {
        "C": "c-major", "Cm": "c-minor",
        "D": "d-major", "Dm": "d-minor",
        "E": "e-major", "Em": "e-minor",
        "F": "f-major", "Fm": "f-minor",
        "G": "g-major", "Gm": "g-minor",
        "A": "a-major", "Am": "a-minor",
        "B": "b-major", "Bm": "b-minor",
    }
    if key in key_tags:
        tags.append(key_tags[key])

    if tempo < 80:
        tags.append("slow")
    elif tempo < 120:
        tags.append("moderate-tempo")
    elif tempo < 150:
        tags.append("upbeat")
    else:
        tags.append("fast")

    prompt_lower = prompt.lower()
    mood_keywords = {
        "happy": "happy", "sad": "melancholic", "chill": "chill",
        "energetic": "energetic", "calm": "calm", "dark": "dark",
        "uplifting": "uplifting", "romantic": "romantic",
        "epic": "epic", "dramatic": "dramatic",
    }
    for keyword, tag in mood_keywords.items():
        if keyword in prompt_lower:
            tags.append(tag)

    instrument_keywords = {
        "piano": "piano", "guitar": "guitar", "synth": "synthesizer",
        "violin": "violin", "strings": "strings", "brass": "brass",
        "flute": "flute", "drums": "drums", "bass": "bass-guitar",
    }
    for keyword, tag in instrument_keywords.items():
        if keyword in prompt_lower:
            tags.append(tag)

    return ",".join(tags)


def prompt_to_lyrics(prompt: str) -> str:
    return f"""[Intro]

[Verse]
{prompt}

[Outro]
"""


def run_generation(job_id: str, request: GenerateRequest):
    try:
        jobs[job_id]["status"] = "processing"
        jobs[job_id]["progress"] = 0.1

        pipe = get_pipeline()
        jobs[job_id]["progress"] = 0.2

        tags = prompt_to_tags(request.prompt, request.type, request.key, request.tempo)
        lyrics = prompt_to_lyrics(request.prompt)

        jobs[job_id]["progress"] = 0.3

        mp3_file = OUTPUT_DIR / f"{job_id}.mp3"
        wav_file = OUTPUT_DIR / f"{job_id}.wav"

        with torch.no_grad():
            pipe(
                {"lyrics": lyrics, "tags": tags},
                max_audio_length_ms=request.max_length_ms,
                save_path=str(mp3_file),
                topk=request.topk,
                temperature=request.temperature,
                cfg_scale=request.cfg_scale,
            )

        jobs[job_id]["progress"] = 0.9

        import subprocess
        subprocess.run([
            "ffmpeg", "-y", "-i", str(mp3_file),
            "-acodec", "pcm_s16le", "-ar", "48000", str(wav_file)
        ], check=True, capture_output=True)

        jobs[job_id]["status"] = "completed"
        jobs[job_id]["progress"] = 1.0
        jobs[job_id]["audioUrl"] = f"/outputs/{job_id}.wav"

    except Exception as e:
        jobs[job_id]["status"] = "failed"
        jobs[job_id]["error"] = str(e)
        print(f"Generation error: {e}")


@app.get("/health")
async def health():
    return {"status": "ok", "model": "HeartMuLa-oss-3B"}


@app.post("/generate", response_model=JobStatus)
async def generate(request: GenerateRequest, background_tasks: BackgroundTasks):
    job_id = str(uuid.uuid4())
    jobs[job_id] = {
        "id": job_id,
        "status": "pending",
        "progress": 0.0,
        "audioUrl": None,
        "error": None,
    }

    background_tasks.add_task(run_generation, job_id, request)

    return JobStatus(**jobs[job_id])


@app.get("/jobs/{job_id}", response_model=JobStatus)
async def get_job(job_id: str):
    if job_id not in jobs:
        raise HTTPException(status_code=404, detail="Job not found")
    return JobStatus(**jobs[job_id])


class StemJobStatus(BaseModel):
    id: str
    status: str
    progress: float
    stems: Optional[Dict[str, str]] = None
    midi: Optional[Dict[str, str]] = None
    error: Optional[str] = None


class MixJobStatus(BaseModel):
    id: str
    status: str
    progress: float
    outputUrl: Optional[str] = None
    error: Optional[str] = None


mix_jobs: Dict[str, dict] = {}


class ProcessMixRequest(BaseModel):
    eq: bool = True
    compression: bool = True
    stereo: bool = True


def apply_eq_optimization(waveform: torch.Tensor, sr: int) -> torch.Tensor:
    from torchaudio.functional import highpass_biquad, lowpass_biquad, bass_biquad, treble_biquad
    processed = highpass_biquad(waveform, sr, 30.0)
    processed = lowpass_biquad(processed, sr, 18000.0)
    processed = bass_biquad(processed, sr, gain=1.5, central_freq=100.0)
    processed = treble_biquad(processed, sr, gain=2.0, central_freq=8000.0)
    return processed


def apply_compression(waveform: torch.Tensor, threshold: float = 0.5, ratio: float = 4.0) -> torch.Tensor:
    abs_wave = torch.abs(waveform)
    mask = abs_wave > threshold
    compressed = waveform.clone()
    compressed[mask] = torch.sign(waveform[mask]) * (threshold + (abs_wave[mask] - threshold) / ratio)
    makeup_gain = 1.0 / (threshold + (1.0 - threshold) / ratio)
    compressed = compressed * makeup_gain * 0.9
    return compressed


def apply_stereo_enhancement(waveform: torch.Tensor, width: float = 1.3) -> torch.Tensor:
    if waveform.shape[0] < 2:
        return waveform
    mid = (waveform[0] + waveform[1]) / 2
    side = (waveform[0] - waveform[1]) / 2
    side = side * width
    left = mid + side
    right = mid - side
    return torch.stack([left, right])


def run_mix_processing(job_id: str, input_path: Path, eq: bool, compression: bool, stereo: bool):
    try:
        mix_jobs[job_id]["status"] = "processing"
        mix_jobs[job_id]["progress"] = 0.1

        waveform, sr = torchaudio.load(str(input_path))
        mix_jobs[job_id]["progress"] = 0.3

        if waveform.dim() == 1:
            waveform = waveform.unsqueeze(0)
        if waveform.shape[0] == 1:
            waveform = waveform.repeat(2, 1)

        if eq:
            waveform = apply_eq_optimization(waveform, sr)
            mix_jobs[job_id]["progress"] = 0.5

        if compression:
            waveform = apply_compression(waveform)
            mix_jobs[job_id]["progress"] = 0.7

        if stereo:
            waveform = apply_stereo_enhancement(waveform)
            mix_jobs[job_id]["progress"] = 0.85

        waveform = torch.clamp(waveform, -1.0, 1.0)

        output_path = OUTPUT_DIR / f"{job_id}_processed.wav"
        torchaudio.save(str(output_path), waveform, sr)

        mix_jobs[job_id]["progress"] = 1.0
        mix_jobs[job_id]["status"] = "completed"
        mix_jobs[job_id]["outputUrl"] = f"/outputs/{job_id}_processed.wav"

    except Exception as e:
        mix_jobs[job_id]["status"] = "failed"
        mix_jobs[job_id]["error"] = str(e)
        print(f"Mix processing error: {e}")


@app.post("/mix/process")
async def process_mix(background_tasks: BackgroundTasks, file: UploadFile = File(...),
                      eq: bool = True, compression: bool = True, stereo: bool = True):
    job_id = str(uuid.uuid4())

    input_path = UPLOAD_DIR / f"{job_id}_mix_input.wav"
    with open(input_path, "wb") as f:
        shutil.copyfileobj(file.file, f)

    mix_jobs[job_id] = {
        "id": job_id,
        "status": "pending",
        "progress": 0.0,
        "outputUrl": None,
        "error": None,
    }

    background_tasks.add_task(run_mix_processing, job_id, input_path, eq, compression, stereo)

    return MixJobStatus(**mix_jobs[job_id])


@app.get("/mix/{job_id}", response_model=MixJobStatus)
async def get_mix_job(job_id: str):
    if job_id not in mix_jobs:
        raise HTTPException(status_code=404, detail="Mix job not found")
    return MixJobStatus(**mix_jobs[job_id])


@app.post("/separate")
async def separate_stems(background_tasks: BackgroundTasks, file: UploadFile = File(...)):
    job_id = str(uuid.uuid4())

    input_path = UPLOAD_DIR / f"{job_id}_input.wav"
    with open(input_path, "wb") as f:
        shutil.copyfileobj(file.file, f)

    stem_jobs[job_id] = {
        "id": job_id,
        "status": "pending",
        "progress": 0.0,
        "stems": None,
        "error": None,
    }

    background_tasks.add_task(run_stem_separation, job_id, input_path)

    return StemJobStatus(**stem_jobs[job_id])


@app.get("/separate/{job_id}", response_model=StemJobStatus)
async def get_stem_job(job_id: str):
    if job_id not in stem_jobs:
        raise HTTPException(status_code=404, detail="Stem job not found")
    return StemJobStatus(**stem_jobs[job_id])


if __name__ == "__main__":
    import uvicorn
    port = int(os.environ.get("PORT", "8080"))
    get_pipeline()
    uvicorn.run(app, host="0.0.0.0", port=port)
