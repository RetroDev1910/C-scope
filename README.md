
## C++scope - C++ Audio Oscilloscope & Vectorscope (Linux / SDL2)
<img width="250" height="250" alt="pixil-frame-0(1)" src="https://github.com/user-attachments/assets/8d292a33-1675-48a3-8e94-43ec1efd6c37" />

* A lightweight, real-time audio oscilloscope and vectorscope application written in **C++** using **SDL2** for graphics and **miniaudio** for audio decoding and playback. It simulates a classic analog cathode-ray tube (CRT) display with adjustable phosphor persistence glow.

---

## Features

* **Dual Display Modes:**
  * **O Mode (Oscilloscope):** Traditional time-domain waveform display (Amplitude vs. Time).
  * **V Mode (Vectorscope):** X-Y phase correlation / Lissajous figure display driven by stereo channels (Left channel = X, Right channel = Y).
* **Phosphor Persistence Glow:** Simulates CRT decay trails using alpha-blended frame accumulation.
* **Interactive Keyboard Controls:** Adjust trail length and switch modes on the fly while audio is playing.

---

## Prerequisites

Before building, ensure you have a C++ compiler (`g++`), GNU Make, and the SDL2 development libraries installed on your Linux system.

## Debian / Ubuntu / Linux Mint / Pop!_OS
sudo apt update
sudo apt install build-essential libsdl2-dev

---

## Compile
Compile with command
g++ main.cpp -o c++oscope -lSDL2 -lpthread -ldl -lm

---

## Run
./cpposcope (Audio File path)
