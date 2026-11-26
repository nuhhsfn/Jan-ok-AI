# JANCOK AI

### Embedded AI Voice Assistant Powered by ESP32-S3

<p align="center">
  <strong>Giving Embedded Systems a Voice.</strong>
</p>

<p align="center">
  An experimental AI voice assistant combining ESP32-S3, speech recognition, local LLM inference, and voice interaction.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-ESP32--S3-blue?style=for-the-badge" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/Firmware-PlatformIO-orange?style=for-the-badge" alt="PlatformIO">
  <img src="https://img.shields.io/badge/Backend-FastAPI-009688?style=for-the-badge" alt="FastAPI">
  <img src="https://img.shields.io/badge/AI-Ollama-black?style=for-the-badge" alt="Ollama">
</p>

---

## Table of Contents

- [About the Project](#about-the-project)
- [Project Goals](#project-goals)
- [Key Features](#key-features)
- [System Architecture](#system-architecture)
- [How It Works](#how-it-works)
- [Hardware Requirements](#hardware-requirements)
- [Hardware Connections](#hardware-connections)
- [Software and Technologies](#software-and-technologies)
- [Project Structure](#project-structure)
- [Requirements](#requirements)
- [Installation](#installation)
  - [Clone the Repository](#1-clone-the-repository)
  - [Backend Setup](#2-backend-setup)
  - [Ollama Setup](#3-ollama-setup)
  - [Firmware Setup](#4-firmware-setup)
- [Configuration](#configuration)
- [Running the Project](#running-the-project)
- [API Endpoints](#api-endpoints)
- [Development Roadmap](#development-roadmap)
- [Troubleshooting](#troubleshooting)
- [Security Notes](#security-notes)
- [Contributing](#contributing)
- [License](#license)
- [Acknowledgements](#acknowledgements)

---

## About the Project

**JANCOK AI** is an experimental embedded AI voice assistant built using the ESP32-S3 microcontroller.

The project aims to create a compact interactive device capable of receiving voice commands, processing natural language, and responding through text and audio.

Unlike conventional AI applications that run entirely on a computer or smartphone, JANCOK AI uses an embedded device as its primary user interface.

The ESP32-S3 handles hardware interaction, audio recording, display rendering, and communication, while a separate computer runs the AI backend and language model.

The backend is built with Python and FastAPI, with Ollama providing local Large Language Model (LLM) inference.

JANCOK AI is designed as a modular project, allowing its firmware, backend, audio processing, and user interface to be developed independently.

### Project Information

| Item | Description |
|---|---|
| Project Name | JANCOK AI |
| Project Type | Embedded AI Voice Assistant |
| Main Controller | ESP32-S3 |
| Firmware Framework | Arduino |
| Development Environment | PlatformIO |
| Backend Framework | FastAPI |
| AI Runtime | Ollama |
| Database | SQLite |
| Communication | Wi-Fi / HTTP |
| Display | ST7735 TFT 128×160 |
| Project Status | Under Development |

---

## Project Goals

The main objectives of JANCOK AI are:

1. Build an AI voice assistant using an ESP32-S3 microcontroller.
2. Implement voice input and audio output through I2S peripherals.
3. Integrate a local LLM through an external backend.
4. Provide a visual conversation interface using a TFT display.
5. Implement persistent conversation memory.
6. Develop a modular and maintainable embedded firmware architecture.

---

## Key Features

### 1. Voice Interaction

- Capture voice input using an INMP441 digital microphone.
- Record audio in 16-bit PCM format.
- Use a 16 kHz sample rate.
- Send recorded audio to the backend for processing.

### 2. Speech Recognition

- Convert recorded voice into text.
- Support Indonesian language recognition.
- Process audio through the backend speech recognition pipeline.

### 3. AI Conversation

- Integrate Ollama for local LLM inference.
- Generate natural-language responses.
- Maintain a session identifier for conversation handling.
- Stream responses from the backend where supported.

### 4. Text-to-Speech and Audio Output

- Support audio response playback.
- Use the MAX98357A I2S audio amplifier.
- Output audio through an external speaker.

### 5. Conversation Memory

- Store conversation data using SQLite.
- Maintain conversation context through the backend.
- Support persistent memory between interactions.

### 6. TFT User Interface

- Display AI responses on an ST7735 TFT.
- Provide a dedicated chat interface.
- Support progressive response rendering.
- Integrate a visual assistant character.

### 7. Character Animation

- Provide an animated visual identity for the assistant.
- Connect character states with assistant interactions.
- Display character expressions and activity states.

### 8. Embedded System Integration

- Run the firmware on ESP32-S3.
- Use PlatformIO as the primary development environment.
- Separate hardware drivers, AI communication, and UI modules.

---

## System Architecture

JANCOK AI uses a client-server architecture.

The ESP32-S3 acts as the embedded client, while the computer acts as the AI processing server.

```text
                  USER
                    |
          +---------+---------+
          |                   |
          v                   v
      MICROPHONE           DISPLAY
       INMP441             ST7735
          |                   |
          v                   |
      ESP32-S3                 |
          |                   |
          | HTTP / Wi-Fi      |
          v                   |
     FASTAPI BACKEND          |
          |                   |
     +----+-------------------+
     |                        |
     v                        v
SPEECH RECOGNITION        CONVERSATION
     |                      MEMORY
     v                        |
TRANSCRIBED TEXT              |
     |                        |
     +-----------+------------+
                 |
                 v
             OLLAMA
                 |
                 v
           LANGUAGE MODEL
                 |
                 v
            AI RESPONSE
                 |
          +------+------+
          |             |
          v             v
     TEXT RESPONSE   AUDIO RESPONSE
          |             |
          v             v
      ESP32-S3       AUDIO OUTPUT
          |             |
          v             v
       ST7735        MAX98357A
                         |
                         v
                      SPEAKER
```

### Architecture Components

| Component | Responsibility |
|---|---|
| ESP32-S3 | Main embedded controller |
| INMP441 | Digital audio input |
| ST7735 | Visual conversation interface |
| FastAPI | Backend API and request handling |
| Speech Recognition | Voice-to-text processing |
| Ollama | Local LLM inference |
| SQLite | Persistent conversation storage |
| MAX98357A | Digital audio amplification |
| Speaker | Audio output |

**Important:** The ESP32-S3 does not run the language model directly. AI inference and backend processing take place on a separate computer.

---

## How It Works

The typical voice interaction process follows these steps:

1. The user speaks into the INMP441 microphone.
2. The ESP32-S3 records audio for approximately four seconds.
3. The firmware converts the captured samples into a WAV audio file.
4. The recorded audio is sent to the FastAPI backend through Wi-Fi.
5. The backend performs speech recognition.
6. The recognized text is passed to the Ollama language model.
7. The AI generates a response using the available conversation context.
8. The backend returns the response to the ESP32-S3.
9. The TFT display renders the response.
10. Audio output is handled through the speaker subsystem.

---

## Hardware Requirements

The following components are used in the current hardware design.

| No. | Component | Purpose |
|---|---|---|
| 1 | ESP32-S3-DevKitC-1 | Main microcontroller |
| 2 | INMP441 | Digital microphone |
| 3 | MAX98357A | I2S audio amplifier |
| 4 | Speaker | Audio output |
| 5 | ST7735 TFT 1.8" | Display interface |
| 6 | Push Buttons | Physical navigation and interaction |
| 7 | USB Cable | Programming and power |

### Main Controller

**ESP32-S3-DevKitC-1**

The ESP32-S3 is responsible for:

- Audio capture.
- Audio playback control.
- Wi-Fi communication.
- Backend request handling.
- TFT rendering.
- Button input.
- Assistant character and UI management.

---

## Hardware Connections

### 1. INMP441 Microphone

| INMP441 Pin | ESP32-S3 GPIO |
|---|---|
| VDD | 3V3 |
| GND | GND |
| SCK / BCLK | GPIO 16 |
| WS / LRCLK | GPIO 15 |
| SD | GPIO 17 |
| L/R | GND |

The microphone uses the I2S digital audio interface.

The L/R pin is connected to GND to select the left audio channel.

### 2. MAX98357A Audio Amplifier

| MAX98357A Pin | ESP32-S3 GPIO |
|---|---|
| BCLK | GPIO 38 |
| LRC | GPIO 39 |
| DIN | GPIO 40 |
| VIN | Suitable module supply |
| GND | GND |

Connect the speaker to the amplifier output terminals.

Follow the power requirements of your specific MAX98357A module.

### 3. ST7735 TFT Display

| ST7735 Pin | ESP32-S3 GPIO |
|---|---|
| CS | GPIO 8 |
| DC | GPIO 9 |
| RST | GPIO 10 |
| MOSI | GPIO 11 |
| SCLK | GPIO 12 |
| VCC | Suitable display supply |
| GND | GND |
| LED / BL | According to display module |

### 4. Physical Buttons

| Button | ESP32-S3 GPIO |
|---|---|
| UP | GPIO 4 |
| DOWN | GPIO 5 |
| OK | GPIO 6 |
| BACK | GPIO 7 |

Button input configuration must match the firmware implementation.

---

## Software and Technologies

### Embedded Firmware

| Technology | Usage |
|---|---|
| C++ | Firmware development |
| Arduino Framework | Embedded framework |
| PlatformIO | Build and upload environment |
| ESP32 Arduino Core | ESP32-S3 support |
| I2S Driver | Audio communication |
| SPI | TFT communication |
| ArduinoJson | JSON processing |

### Backend

| Technology | Usage |
|---|---|
| Python | Backend programming |
| FastAPI | REST API framework |
| Uvicorn | ASGI server |
| SQLite | Conversation database |
| HTTP | ESP32-to-backend communication |

### AI Processing

| Technology | Usage |
|---|---|
| Ollama | Local LLM runtime |
| JANCOK Model | Configured language model |
| Whisper-based Recognition | Speech-to-text processing |
| Text-to-Speech | Audio response generation |

---

## Project Structure

The following is the recommended repository organization. Adjust it to match the actual files in your project.

```text
JANCOK-AI/
│
├── firmware/
│   │
│   ├── include/
│   │
│   ├── lib/
│   │
│   ├── src/
│   │   │
│   │   ├── main.cpp
│   │   │
│   │   ├── ai/
│   │   │   ├── ai_client.cpp
│   │   │   └── ai_client.h
│   │   │
│   │   ├── audio/
│   │   │   ├── microphone.cpp
│   │   │   ├── microphone.h
│   │   │   ├── speaker.cpp
│   │   │   └── speaker.h
│   │   │
│   │   ├── character/
│   │   │   ├── jancok.cpp
│   │   │   └── character_state.cpp
│   │   │
│   │   ├── core/
│   │   │   └── display.cpp
│   │   │
│   │   └── ui/
│   │       └── chat/
│   │           ├── chat_ui.cpp
│   │           └── chat_ui.h
│   │
│   └── platformio.ini
│
├── server/
│   │
│   ├── main.py
│   ├── requirements.txt
│   ├── .env.example
│   │
│   └── [backend modules]
│
├── docs/
│   ├── images/
│   ├── architecture/
│   └── hardware/
│
├── .gitignore
├── LICENSE
└── README.md
```

### Directory Description

| Directory | Description |
|---|---|
| `firmware/` | ESP32-S3 firmware project |
| `firmware/src/ai/` | AI backend communication |
| `firmware/src/audio/` | Microphone and speaker drivers |
| `firmware/src/character/` | Assistant character logic |
| `firmware/src/core/` | Core hardware functionality |
| `firmware/src/ui/` | Display and user interface |
| `server/` | Python FastAPI backend |
| `docs/` | Project documentation and diagrams |

---

## Requirements

Before running JANCOK AI, prepare the following software.

### Hardware Development

- Visual Studio Code
- PlatformIO IDE extension
- ESP32 platform support
- USB data cable

### Backend Development

- Python 3
- pip
- FastAPI
- Uvicorn
- Ollama
- Required Python dependencies

### Network

- A Wi-Fi network accessible by both the ESP32-S3 and backend computer.
- A reachable local IP address for the backend computer.
- TCP port `8001` available for the backend service.

---

## Installation

### 1. Clone the Repository

```bash
git clone https://github.com/YOUR_USERNAME/JANCOK-AI.git
```

Navigate into the repository:

```bash
cd JANCOK-AI
```

### 2. Backend Setup

Navigate to the backend directory:

```bash
cd server
```

Create a Python virtual environment:

```bash
python -m venv venv
```

Activate the environment on Windows:

```powershell
venv\Scripts\activate
```

Install the backend dependencies:

```bash
pip install -r requirements.txt
```

> Make sure `requirements.txt` contains all dependencies used by the backend.

### 3. Ollama Setup

Install Ollama on the backend computer.

Verify the installation:

```bash
ollama --version
```

Check available models:

```bash
ollama list
```

JANCOK AI uses a model configured as:

```text
jancok
```

Make sure the configured model exists in Ollama before starting the backend.

Test the model:

```bash
ollama run jancok
```

### 4. Firmware Setup

Open the `firmware` directory using Visual Studio Code.

Make sure the PlatformIO extension is installed.

Check the project configuration in:

```text
firmware/platformio.ini
```

Build the firmware:

```bash
pio run
```

Upload it to the ESP32-S3:

```bash
pio run -t upload
```

Open Serial Monitor:

```bash
pio device monitor -b 115200
```

---

## Configuration

### Backend Configuration

The backend is configured to use the following development settings:

| Parameter | Value |
|---|---|
| Backend Host | `0.0.0.0` |
| Backend Port | `8001` |
| Ollama Host | `http://127.0.0.1:11434` |
| AI Model | `jancok` |
| Database | `jancok_memory.db` |
| Voice Processing | Enabled |
| Conversation Memory | Enabled |

These values describe the current development setup. Change them if your environment uses different settings.

### ESP32-S3 Configuration

The firmware must point to the backend computer's local IP address.

Current development configuration:

```cpp
#define SERVER_IP "192.168.1.9"
#define SERVER_PORT 8001

#define CHAT_PATH "/chat"
#define VOICE_PATH "/voice/stream"

#define SESSION_ID "jancok-device"
```

**Important:** Replace `192.168.1.9` with your backend computer's actual local IP address.

Do not use `127.0.0.1` as the ESP32 backend address. That address refers to the ESP32 itself, not the computer.

### Audio Configuration

| Parameter | Value |
|---|---|
| Sample Rate | 16000 Hz |
| Audio Channels | Mono |
| Sample Format | PCM |
| Bit Depth | 16-bit |
| Recording Duration | 4 seconds |
| Audio Container | WAV |

---

## Running the Project

JANCOK AI requires the backend computer and ESP32-S3 to run simultaneously.

### Step 1 — Start Ollama

Make sure the Ollama service is running and the `jancok` model is available.

### Step 2 — Start FastAPI Backend

Open a terminal in the `server` directory:

```powershell
python -m uvicorn main:app --host 0.0.0.0 --port 8001
```

Expected backend address:

```text
http://127.0.0.1:8001
```

API documentation:

```text
http://127.0.0.1:8001/docs
```

### Step 3 — Connect ESP32-S3

Make sure the ESP32-S3:

- Is connected to the configured Wi-Fi network.
- Uses the correct backend IP address.
- Has the correct hardware connections.
- Has the latest firmware uploaded.

### Step 4 — Monitor the Device

Open PlatformIO Serial Monitor:

```bash
pio device monitor -b 115200
```

Check the connection and audio processing logs.

### Step 5 — Start Voice Interaction

Once the device and backend are connected, use the configured interaction controls to start voice recording.

The device should capture audio, send it to the backend, and display the generated response.

---

## API Endpoints

The current firmware communicates with the backend using HTTP.

| Method | Endpoint | Purpose |
|---|---|---|
| POST | `/chat` | Text-based AI conversation |
| POST | `/voice/stream` | Voice input processing and streamed response |

For detailed API information, open:

```text
http://localhost:8001/docs
```

The request and response formats are defined by the backend implementation.

---

## Development Roadmap

JANCOK AI is actively being developed. The following roadmap represents the planned development direction.

### Core System

- [x] ESP32-S3 firmware foundation
- [x] FastAPI backend foundation
- [x] Ollama integration
- [x] SQLite conversation memory foundation
- [x] Voice processing backend foundation
- [ ] Reliable end-to-end voice interaction
- [ ] Improve audio capture quality
- [ ] Improve backend communication reliability

### User Interface

- [x] ST7735 display integration
- [x] Chat interface foundation
- [ ] Progressive text rendering improvements
- [ ] Character animation improvements
- [ ] Character expression system
- [ ] Interactive text chat

### Audio System

- [x] INMP441 microphone integration
- [x] MAX98357A audio output integration
- [ ] Improve microphone signal quality
- [ ] Improve speech recognition accuracy
- [ ] Improve audio playback reliability

### System Improvements

- [x] Conversation memory foundation
- [ ] Settings engine
- [ ] Wi-Fi manager interface
- [ ] Connection status monitoring
- [ ] Error handling and recovery
- [ ] Firmware and backend integration
- [ ] Final hardware testing

---

## Troubleshooting

### 1. ESP32-S3 Cannot Connect to Backend

Possible causes:

- Incorrect backend IP address.
- ESP32-S3 and computer are connected to different networks.
- Backend is not running.
- Firewall blocks TCP port `8001`.

Check the backend computer's IP address:

```powershell
ipconfig
```

Update `SERVER_IP` in the firmware.

### 2. Backend Cannot Connect to Ollama

Check whether Ollama is running:

```bash
ollama list
```

Verify that the configured model exists.

The default Ollama API address is:

```text
http://127.0.0.1:11434
```

### 3. Voice Recognition Returns an Empty Transcript

Possible causes:

- Microphone wiring problems.
- Incorrect I2S configuration.
- Incorrect microphone channel selection.
- Poor audio signal quality.
- Incorrect audio sample interpretation.
- Excessive background noise.

Check the audio capture diagnostics before changing speech recognition settings.

### 4. No Audio Output

Check:

- MAX98357A wiring.
- Speaker connections.
- I2S output configuration.
- Amplifier power supply.
- Audio buffer and playback implementation.

### 5. TFT Display Does Not Work

Check:

- SPI wiring.
- CS, DC, and RST GPIO configuration.
- Display driver initialization.
- Display module power requirements.

---

## Security Notes

Before publishing this project publicly:

- Never commit Wi-Fi passwords.
- Never commit API keys or private credentials.
- Do not upload personal conversation databases.
- Keep local configuration files out of version control.
- Use `.env.example` for non-secret configuration templates.
- Review backend access controls before exposing the server outside your local network.

---

## Contributing

Contributions and suggestions are welcome.

If you want to improve JANCOK AI:

1. Fork this repository.
2. Create a new branch.
3. Implement your changes.
4. Test your changes.
5. Submit a Pull Request.

For bug reports and feature requests, use the GitHub Issues section.

---

## License

This project is currently under development.

A license has not yet been selected. Until a license is added, do not assume that the code is available for unrestricted reuse, modification, or redistribution.

---

## Acknowledgements

JANCOK AI is built with the support of several open-source technologies and communities.

- [Espressif Systems](https://www.espressif.com/)
- [PlatformIO](https://platformio.org/)
- [Arduino](https://www.arduino.cc/)
- [FastAPI](https://fastapi.tiangolo.com/)
- [Ollama](https://ollama.com/)
- [Python](https://www.python.org/)

---

<p align="center">
  <strong>JANCOK AI</strong>
  <br>
  Giving Embedded Systems a Voice.
  <br><br>
  Built with ESP32-S3, Python, and AI.
</p>
