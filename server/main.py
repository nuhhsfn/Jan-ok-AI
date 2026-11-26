
import os
import io
import json
import wave
import base64
import array
import shutil
import tempfile
import threading
import sys

from typing import Optional

import pyttsx3
import ollama

from fastapi import FastAPI, UploadFile, File, Form, HTTPException
from fastapi.responses import StreamingResponse, Response
from pydantic import BaseModel, Field

from faster_whisper import WhisperModel
from pydub import AudioSegment

from memory_engine import MemoryEngine


# ======================================================
# CONFIGURATION
# ======================================================

app = FastAPI(
    title="JANCOK AI Backend",
    version="2.1.0"
)

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

DATABASE_PATH = os.path.join(
    BASE_DIR,
    "jancok_memory.db"
)

DEBUG_AUDIO_PATH = os.path.join(
    BASE_DIR,
    "debug_last.wav"
)

OLLAMA_HOST = "http://127.0.0.1:11434"
MODEL = "jancok"

SAMPLE_RATE = 16000
AUDIO_CHANNELS = 1
AUDIO_SAMPLE_WIDTH = 2

MAX_UPLOAD_BYTES = 10 * 1024 * 1024
MAX_HISTORY = 12

SYSTEM_PROMPT = """
Kamu adalah JANCOK AI.

Kamu merupakan asisten AI pribadi yang komunikatif,
cerdas, santai, dan menggunakan bahasa Indonesia.

ATURAN:
1. Jawab menggunakan bahasa Indonesia.
2. Jawab dengan jelas dan tidak bertele-tele.
3. Pahami konteks percakapan sebelumnya.
4. Gunakan informasi memori pengguna jika relevan.
5. Jangan mengarang informasi pribadi pengguna.
6. Jika tidak mengetahui sesuatu, katakan dengan jujur.
7. Jangan mengulang jawaban yang sama tanpa alasan.
8. Gunakan gaya bahasa yang natural seperti asisten pribadi.
"""

ollama_client = ollama.Client(
    host=OLLAMA_HOST
)

memory_engine = MemoryEngine(
    DATABASE_PATH,
    max_history=MAX_HISTORY,
    max_long_term=100
)

whisper_model = None

whisper_lock = threading.Lock()
tts_lock = threading.Lock()


# ======================================================
# REQUEST MODELS
# ======================================================

class ChatRequest(BaseModel):
    message: str = Field(min_length=1)
    session_id: str = "default"


class ChatResponse(BaseModel):
    reply: str


class ResetMemoryRequest(BaseModel):
    session_id: str = "default"


class LongTermMemoryRequest(BaseModel):
    session_id: str = "default"
    category: str = "general"
    fact: str = Field(min_length=1)


# ======================================================
# NDJSON EVENT
# ======================================================

def ndjson_event(event_type, **data):
    payload = {
        "type": event_type,
        **data
    }

    return (
        json.dumps(
            payload,
            ensure_ascii=False
        ) + "\n"
    )


# ======================================================
# WHISPER MODEL
# ======================================================

def get_whisper():
    global whisper_model

    with whisper_lock:
        if whisper_model is None:
            print("[WHISPER] Loading model...")

            whisper_model = WhisperModel(
                "base",
                device="cpu",
                compute_type="int8"
            )

            print("[WHISPER] Model loaded")

    return whisper_model


# ======================================================
# AUDIO DIAGNOSTIC + TRANSCRIPTION
# ======================================================

def transcribe_audio(audio_path):

    print("\n========== AUDIO DIAGNOSTIC ==========")

    try:
        # ==============================================
        # READ WAV
        # ==============================================

        with wave.open(audio_path, "rb") as wav_file:

            channels = wav_file.getnchannels()
            sample_width = wav_file.getsampwidth()
            sample_rate = wav_file.getframerate()
            frame_count = wav_file.getnframes()

            if sample_rate <= 0:
                print("[ERROR] Invalid sample rate")
                return ""

            duration = frame_count / sample_rate

            raw_audio = wav_file.readframes(frame_count)

        print("Channels     :", channels)
        print("Sample width :", sample_width)
        print("Sample rate  :", sample_rate)
        print("Frames       :", frame_count)
        print("Duration     :", duration, "seconds")

        # ==============================================
        # VALIDATE WAV
        # ==============================================

        if channels != 1:
            print("[ERROR] Audio must be mono")
            return ""

        if sample_width != 2:
            print("[ERROR] Audio must be PCM 16-bit")
            return ""

        if sample_rate != 16000:
            print("[ERROR] Audio must be 16000 Hz")
            return ""

        if not raw_audio:
            print("[ERROR] Audio data is empty")
            return ""

        # ==============================================
        # READ PCM SAMPLES
        # ==============================================

        samples = array.array("h")
        samples.frombytes(raw_audio)

        if sys.byteorder != "little":
            samples.byteswap()

        if len(samples) == 0:
            print("[ERROR] No samples")
            return ""

        sample_values = [int(x) for x in samples]

        minimum = min(sample_values)
        maximum = max(sample_values)

        peak = max(abs(x) for x in sample_values)

        rms = (
            sum(x * x for x in sample_values)
            / len(sample_values)
        ) ** 0.5

        clipped = sum(
            1 for x in sample_values
            if abs(x) >= 32000
        )

        zero_samples = sum(
            1 for x in sample_values
            if x == 0
        )

        dc_offset = (
            sum(sample_values) / len(sample_values)
        )

        print("Sample count :", len(samples))
        print("Minimum      :", minimum)
        print("Maximum      :", maximum)
        print("Peak         :", peak)
        print("RMS          :", round(rms, 2))
        print("Clipped      :", clipped)
        print("Zero samples :", zero_samples)
        print("DC offset    :", round(dc_offset, 2))

        # ==============================================
        # RMS PER 0.5 SECOND
        # ==============================================

        print("\n========== AUDIO LEVEL ==========")

        chunk_size = 8000

        for i in range(0, len(sample_values), chunk_size):

            chunk = sample_values[
                i:i + chunk_size
            ]

            chunk_rms = (
                sum(x * x for x in chunk)
                / len(chunk)
            ) ** 0.5

            print(
                f"[AUDIO {i // chunk_size}] RMS:",
                round(chunk_rms, 2)
            )

        print("=================================")

        # ==============================================
        # SAVE DEBUG WAV
        # ==============================================

        shutil.copyfile(
            audio_path,
            DEBUG_AUDIO_PATH
        )

        print("[AUDIO] Debug file:", DEBUG_AUDIO_PATH)

    except Exception as error:

        print("[WAV ERROR]", str(error))
        return ""

    # ==============================================
    # WHISPER TRANSCRIPTION
    # ==============================================

    try:

        print("\n========== WHISPER ==========")

        model = get_whisper()

        segments, info = model.transcribe(
            audio_path,
            language="id",
            beam_size=5,
            vad_filter=False,
            condition_on_previous_text=False
        )

        print("[WHISPER] Language:", info.language)

        print(
            "[WHISPER] Probability:",
            info.language_probability
        )

        transcript_parts = []

        for segment in segments:

            segment_text = segment.text.strip()

            print(
                "[WHISPER SEGMENT]",
                segment.start,
                segment.end,
                repr(segment_text)
            )

            if segment_text:
                transcript_parts.append(segment_text)

        transcript = " ".join(
            transcript_parts
        ).strip()

        print("[WHISPER RESULT]", repr(transcript))

        print("=============================")

        if not transcript:
            print("[WHISPER] No speech recognized")
            return ""

        return transcript

    except Exception as error:

        print("[WHISPER ERROR]", str(error))
        return ""


# ======================================================
# CONVERSATION MEMORY
# ======================================================

def build_messages(message, session_id):

    history = memory_engine.get_conversation(
        session_id
    )

    memory_context = memory_engine.build_memory_context(
        session_id
    )

    system_content = SYSTEM_PROMPT

    if memory_context:
        system_content += "\n\n" + memory_context

    messages = [
        {
            "role": "system",
            "content": system_content
        }
    ]

    messages.extend(history)

    messages.append(
        {
            "role": "user",
            "content": message
        }
    )

    return messages


# ======================================================
# LONG-TERM MEMORY EXTRACTION
# ======================================================

MEMORY_TRIGGER_PHRASES = [
    "ingat bahwa",
    "ingat ya",
    "tolong ingat",
    "simpan ke memori",
    "catat bahwa",
    "jangan lupa bahwa",
    "aku ingin kamu ingat",
    "mulai sekarang ingat"
]


def should_extract_memory(message):

    text = message.lower()

    return any(
        phrase in text
        for phrase in MEMORY_TRIGGER_PHRASES
    )


def extract_and_save_memories(message, session_id):

    if not should_extract_memory(message):
        return

    prompt = f"""
Analisis pesan pengguna berikut.

Ambil informasi yang memang diminta untuk diingat
dalam jangka panjang.

Pesan:
{message}

Keluarkan JSON dengan format:
{{
    "memories": [
        {{
            "category": "preference",
            "fact": "informasi yang perlu disimpan"
        }}
    ]
}}

Jika tidak ada informasi yang perlu disimpan:
{{"memories": []}}

Jangan menambahkan informasi yang tidak disebutkan pengguna.
"""

    try:

        result = ollama_client.chat(
            model=MODEL,
            messages=[
                {
                    "role": "system",
                    "content": (
                        "Kamu adalah sistem ekstraksi memori. "
                        "Keluarkan JSON valid saja."
                    )
                },
                {
                    "role": "user",
                    "content": prompt
                }
            ],
            format="json",
            options={
                "temperature": 0
            }
        )

        content = result["message"]["content"]

        data = json.loads(content)

        memories = data.get("memories", [])

        for item in memories[:5]:

            category = str(
                item.get("category", "general")
            ).strip()

            fact = str(
                item.get("fact", "")
            ).strip()

            if fact:

                memory_engine.save_long_term(
                    session_id,
                    category,
                    fact
                )

    except Exception as error:

        print(
            "[MEMORY EXTRACTION ERROR]",
            str(error)
        )


# ======================================================
# CHAT
# ======================================================

def ask_jancok(message, session_id="default"):

    messages = build_messages(
        message,
        session_id
    )

    result = ollama_client.chat(
        model=MODEL,
        messages=messages
    )

    reply = result["message"]["content"].strip()

    memory_engine.save_conversation(
        session_id,
        message,
        reply
    )

    extract_and_save_memories(
        message,
        session_id
    )

    return reply


# ======================================================
# TEXT TO SPEECH
# ======================================================

def create_pcm_audio(text):
    """
    Menghasilkan PCM mono 16-bit 16kHz.
    """

    if not text.strip():
        return b""

    temp_path = None

    with tts_lock:

        try:

            file_descriptor, temp_path = tempfile.mkstemp(
                suffix=".wav"
            )

            os.close(file_descriptor)

            engine = pyttsx3.init()

            engine.setProperty(
                "rate",
                165
            )

            engine.setProperty(
                "volume",
                1.0
            )

            engine.save_to_file(
                text,
                temp_path
            )

            engine.runAndWait()
            engine.stop()

            audio = AudioSegment.from_file(
                temp_path,
                format="wav"
            )

            audio = (
                audio
                .set_frame_rate(SAMPLE_RATE)
                .set_channels(AUDIO_CHANNELS)
                .set_sample_width(AUDIO_SAMPLE_WIDTH)
            )

            return audio.raw_data

        finally:

            if temp_path and os.path.exists(temp_path):

                try:
                    os.remove(temp_path)

                except OSError:
                    pass


def pcm_to_wav(pcm_data):

    output = io.BytesIO()

    with wave.open(output, "wb") as wav_file:

        wav_file.setnchannels(AUDIO_CHANNELS)
        wav_file.setsampwidth(AUDIO_SAMPLE_WIDTH)
        wav_file.setframerate(SAMPLE_RATE)

        wav_file.writeframes(pcm_data)

    return output.getvalue()


def stream_audio_events(text, chunk_size=2048):

    pcm_data = create_pcm_audio(text)

    if not pcm_data:

        yield ndjson_event(
            "audio_end",
            total_bytes=0
        )

        return

    total_bytes = len(pcm_data)

    yield ndjson_event(
        "audio_start",
        sample_rate=SAMPLE_RATE,
        channels=AUDIO_CHANNELS,
        bits_per_sample=16,
        total_bytes=total_bytes
    )

    for offset in range(0, total_bytes, chunk_size):

        chunk = pcm_data[
            offset:offset + chunk_size
        ]

        encoded = base64.b64encode(
            chunk
        ).decode("ascii")

        yield ndjson_event(
            "audio_chunk",
            data=encoded
        )

    yield ndjson_event(
        "audio_end",
        total_bytes=total_bytes
    )


# ======================================================
# STREAMING CHAT + VOICE
# ======================================================

def stream_jancok(
    message,
    session_id="default",
    transcript=None
):

    full_reply = ""

    try:

        if transcript is not None:

            yield ndjson_event(
                "transcript",
                text=transcript
            )

        messages = build_messages(
            message,
            session_id
        )

        stream = ollama_client.chat(
            model=MODEL,
            messages=messages,
            stream=True
        )

        for chunk in stream:

            token = (
                chunk
                .get("message", {})
                .get("content", "")
            )

            if not token:
                continue

            full_reply += token

            yield ndjson_event(
                "token",
                text=token
            )

        full_reply = full_reply.strip()

        memory_engine.save_conversation(
            session_id,
            message,
            full_reply
        )

        extract_and_save_memories(
            message,
            session_id
        )

        yield ndjson_event(
            "audio_generating"
        )

        for event in stream_audio_events(full_reply):
            yield event

        yield ndjson_event(
            "done",
            reply=full_reply
        )

    except Exception as error:

        print(
            "[STREAM ERROR]",
            str(error)
        )

        yield ndjson_event(
            "error",
            message=str(error)
        )


# ======================================================
# ROOT + HEALTH
# ======================================================

@app.get("/")
def root():

    return {
        "name": "JANCOK AI",
        "status": "online",
        "version": "2.1.0"
    }


@app.get("/health")
def health():

    ollama_status = False

    try:

        ollama_client.list()

        ollama_status = True

    except Exception:
        pass

    return {
        "status": "online",
        "ollama": ollama_status,
        "model": MODEL,
        "database": os.path.exists(DATABASE_PATH)
    }


# ======================================================
# CHAT ROUTES
# ======================================================

@app.post("/chat", response_model=ChatResponse)
def chat_endpoint(request: ChatRequest):

    message = request.message.strip()

    if not message:

        raise HTTPException(
            status_code=400,
            detail="Pesan tidak boleh kosong."
        )

    try:

        reply = ask_jancok(
            message,
            request.session_id
        )

        return ChatResponse(
            reply=reply
        )

    except Exception as error:

        print("[CHAT ERROR]", str(error))

        raise HTTPException(
            status_code=500,
            detail="Terjadi kesalahan saat memproses chat."
        )


@app.post("/chat/stream")
def chat_stream_endpoint(request: ChatRequest):

    message = request.message.strip()

    if not message:

        raise HTTPException(
            status_code=400,
            detail="Pesan tidak boleh kosong."
        )

    return StreamingResponse(
        stream_jancok(
            message,
            request.session_id
        ),
        media_type="application/x-ndjson",
        headers={
            "Cache-Control": "no-cache",
            "X-Accel-Buffering": "no"
        }
    )


# ======================================================
# VOICE STREAM ROUTE
# ======================================================

@app.post("/voice/stream")
async def voice_stream_endpoint(
    file: UploadFile = File(...),
    session_id: str = Form("default")
):

    audio_data = await file.read()

    if not audio_data:

        raise HTTPException(
            status_code=400,
            detail="File audio kosong."
        )

    if len(audio_data) > MAX_UPLOAD_BYTES:

        raise HTTPException(
            status_code=413,
            detail="Ukuran file audio terlalu besar."
        )

    suffix = os.path.splitext(
        file.filename or "audio.wav"
    )[1]

    if not suffix:
        suffix = ".wav"

    temp_path = None

    try:

        file_descriptor, temp_path = tempfile.mkstemp(
            suffix=suffix
        )

        with os.fdopen(file_descriptor, "wb") as temp_file:
            temp_file.write(audio_data)

        transcript = transcribe_audio(
            temp_path
        )

        if not transcript:

            raise HTTPException(
                status_code=422,
                detail="Suara tidak berhasil dikenali."
            )

        generator = stream_jancok(
            transcript,
            session_id,
            transcript=transcript
        )

        def response_generator():

            try:

                yield from generator

            finally:

                if temp_path and os.path.exists(temp_path):

                    try:
                        os.remove(temp_path)

                    except OSError:
                        pass

        return StreamingResponse(
            response_generator(),
            media_type="application/x-ndjson",
            headers={
                "Cache-Control": "no-cache",
                "X-Accel-Buffering": "no"
            }
        )

    except HTTPException:

        if temp_path and os.path.exists(temp_path):
            os.remove(temp_path)

        raise

    except Exception as error:

        if temp_path and os.path.exists(temp_path):
            os.remove(temp_path)

        print("[VOICE ERROR]", str(error))

        raise HTTPException(
            status_code=500,
            detail="Gagal memproses audio."
        )


# ======================================================
# LEGACY VOICE ROUTE
# ======================================================

@app.post("/voice")
async def voice_endpoint(
    file: UploadFile = File(...),
    session_id: str = Form("default")
):

    audio_data = await file.read()

    if not audio_data:

        raise HTTPException(
            status_code=400,
            detail="File audio kosong."
        )

    if len(audio_data) > MAX_UPLOAD_BYTES:

        raise HTTPException(
            status_code=413,
            detail="Ukuran file audio terlalu besar."
        )

    temp_path = None

    try:

        file_descriptor, temp_path = tempfile.mkstemp(
            suffix=".wav"
        )

        with os.fdopen(file_descriptor, "wb") as temp_file:
            temp_file.write(audio_data)

        transcript = transcribe_audio(
            temp_path
        )

        if not transcript:

            raise HTTPException(
                status_code=422,
                detail="Suara tidak berhasil dikenali."
            )

        reply = ask_jancok(
            transcript,
            session_id
        )

        pcm_data = create_pcm_audio(reply)

        wav_data = pcm_to_wav(pcm_data)

        return Response(
            content=wav_data,
            media_type="audio/wav",
            headers={
                "X-Transcript": transcript
            }
        )

    except HTTPException:
        raise

    except Exception as error:

        print("[VOICE ERROR]", str(error))

        raise HTTPException(
            status_code=500,
            detail="Gagal memproses voice."
        )

    finally:

        if temp_path and os.path.exists(temp_path):

            try:
                os.remove(temp_path)

            except OSError:
                pass


# ======================================================
# MEMORY ROUTES
# ======================================================

@app.post("/memory/reset")
def reset_memory(request: ResetMemoryRequest):
    """
    Menghapus riwayat percakapan sementara.
    Memori jangka panjang tetap disimpan.
    """

    deleted = memory_engine.clear_conversation(
        request.session_id
    )

    return {
        "status": "success",
        "deleted_messages": deleted,
        "message": "Riwayat percakapan berhasil dihapus."
    }


@app.post("/memory/save")
def save_memory_endpoint(request: LongTermMemoryRequest):

    saved = memory_engine.save_long_term(
        request.session_id,
        request.category,
        request.fact
    )

    return {
        "status": "success" if saved else "exists",
        "saved": saved,
        "message": (
            "Memori berhasil disimpan."
            if saved
            else "Memori tersebut sudah tersimpan."
        )
    }


@app.get("/memory")
def get_memory_endpoint(
    session_id: str = "default"
):

    memories = memory_engine.get_long_term(
        session_id
    )

    return {
        "session_id": session_id,
        "total": len(memories),
        "memories": memories
    }


@app.delete("/memory/{memory_id}")
def delete_memory_endpoint(
    memory_id: int,
    session_id: str = "default"
):

    deleted = memory_engine.delete_long_term(
        session_id,
        memory_id
    )

    if not deleted:

        raise HTTPException(
            status_code=404,
            detail="Memori tidak ditemukan."
        )

    return {
        "status": "success",
        "message": "Memori berhasil dihapus."
    }


@app.delete("/memory")
def clear_long_term_memory_endpoint(
    session_id: str = "default"
):

    deleted = memory_engine.clear_long_term(
        session_id
    )

    return {
        "status": "success",
        "deleted_memories": deleted,
        "message": "Semua memori jangka panjang berhasil dihapus."
    }


@app.get("/history")
def get_history_endpoint(
    session_id: str = "default"
):

    history = memory_engine.get_full_history(
        session_id
    )

    return {
        "session_id": session_id,
        "total": len(history),
        "history": history
    }


# ======================================================
# STARTUP
# ======================================================

@app.on_event("startup")
def startup_event():

    print("------------------------------------")
    print("       JANCOK AI BACKEND")
    print("------------------------------------")
    print("Model       :", MODEL)
    print("Ollama      :", OLLAMA_HOST)
    print("Database    :", DATABASE_PATH)
    print("Memory      : Enabled")
    print("Voice       : Enabled")
    print("Whisper     : Enabled")
    print("------------------------------------")
