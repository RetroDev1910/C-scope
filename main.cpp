#include <SDL2/SDL.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <string>

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

const int BUFFER_SIZE = 8192;
float audioBuffer[BUFFER_SIZE];
int bufferIndex = 0;

void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount) {
    ma_decoder* pDecoder = (ma_decoder*)pDevice->pUserData;
    if (pDecoder == NULL) return;

    ma_decoder_read_pcm_frames(pDecoder, pOutput, frameCount, NULL);

    float* floatOutput = (float*)pOutput;
    int channels = pDevice->playback.channels;

    for (ma_uint32 i = 0; i < frameCount; ++i) {
        audioBuffer[bufferIndex] = floatOutput[i * channels];
        bufferIndex = (bufferIndex + 1) % BUFFER_SIZE;

        float rightSample = (channels > 1) ? floatOutput[i * channels + 1] : floatOutput[i * channels];
        audioBuffer[bufferIndex] = rightSample;
        bufferIndex = (bufferIndex + 1) % BUFFER_SIZE;
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <audio_file.wav>\n";
        return 1;
    }

    ma_decoder decoder;
    if (ma_decoder_init_file(argv[1], NULL, &decoder) != MA_SUCCESS) {
        std::cerr << "Failed to load audio file: " << argv[1] << "\n";
        return -1;
    }

    ma_device_config deviceConfig = ma_device_config_init(ma_device_type_playback);
    deviceConfig.playback.format   = ma_format_f32;
    deviceConfig.playback.channels = decoder.outputChannels;
    deviceConfig.sampleRate        = decoder.outputSampleRate;
    deviceConfig.dataCallback      = data_callback;
    deviceConfig.pUserData         = &decoder;

    ma_device device;
    if (ma_device_init(NULL, &deviceConfig, &device) != MA_SUCCESS) {
        std::cerr << "Failed to open playback device.\n";
        ma_decoder_uninit(&decoder);
        return -1;
    }

    ma_device_start(&device);

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << "\n";
        ma_device_uninit(&device);
        ma_decoder_uninit(&decoder);
        return -1;
    }

    SDL_Window* window = SDL_CreateWindow("C++ Scope",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          800, 800, SDL_WINDOW_SHOWN);

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_Texture* trailTexture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888,
                                                  SDL_TEXTUREACCESS_TARGET, 800, 800);
    SDL_SetTextureBlendMode(trailTexture, SDL_BLENDMODE_BLEND);

    enum Mode { OSCILLOSCOPE, VECTORSCOPE };
    Mode currentMode = VECTORSCOPE;
    int trailAlpha = 45; // Lower alpha = longer phosphor trail/glow

    // Helper lambda to update window title with current settings
    auto updateWindowTitle = [&](Mode mode, int alpha) {
        std::string modeStr = (mode == OSCILLOSCOPE) ? "Oscilloscope" : "Vectorscope";
        std::string persistStr;
        if (alpha <= 15) persistStr = "Max (Long Trails)";
        else if (alpha <= 45) persistStr = "High";
        else if (alpha <= 100) persistStr = "Medium";
        else persistStr = "Low (Short Trails)";

        std::string title = "C++ Scope | Mode: " + modeStr + " | Persistence: " + persistStr + " (Alpha: " + std::to_string(alpha) + ")";
        SDL_SetWindowTitle(window, title.c_str());
    };

    updateWindowTitle(currentMode, trailAlpha);

    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                running = false;
            } else if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_o) {
                    currentMode = OSCILLOSCOPE;
                    updateWindowTitle(currentMode, trailAlpha);
                } else if (e.key.keysym.sym == SDLK_v) {
                    currentMode = VECTORSCOPE;
                    updateWindowTitle(currentMode, trailAlpha);
                } else if (e.key.keysym.sym == SDLK_UP) {
                    // Increase persistence (decrease alpha so trails fade slower)
                    trailAlpha = std::max(5, trailAlpha - 5);
                    updateWindowTitle(currentMode, trailAlpha);
                } else if (e.key.keysym.sym == SDLK_DOWN) {
                    // Decrease persistence (increase alpha so trails fade faster)
                    trailAlpha = std::min(200, trailAlpha + 5);
                    updateWindowTitle(currentMode, trailAlpha);
                }
            }
        }

        // Draw fade rectangle to persistence texture
        SDL_SetRenderTarget(renderer, trailTexture);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, trailAlpha);
        SDL_RenderFillRect(renderer, NULL);

        // Draw neon green lines
        SDL_SetRenderDrawColor(renderer, 50, 255, 120, 220);

        int width = 800, height = 800;
        int numFrames = BUFFER_SIZE / 2;

        if (currentMode == OSCILLOSCOPE) {
            float xStep = (float)width / numFrames;
            for (int i = 0; i < numFrames - 1; ++i) {
                int bufIdx1 = (bufferIndex + (i * 2)) % BUFFER_SIZE;
                int bufIdx2 = (bufferIndex + ((i + 1) * 2)) % BUFFER_SIZE;

                int x1 = (int)(i * xStep);
                int y1 = (int)((height / 2) - (audioBuffer[bufIdx1] * (height / 3)));
                int x2 = (int)((i + 1) * xStep);
                int y2 = (int)((height / 2) - (audioBuffer[bufIdx2] * (height / 3)));

                SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
            }
        } else {
            for (int i = 0; i < numFrames - 1; ++i) {
                int bufIdxL = (bufferIndex + (i * 2)) % BUFFER_SIZE;
                int bufIdxR = (bufferIndex + (i * 2) + 1) % BUFFER_SIZE;

                float leftVal  = audioBuffer[bufIdxL];
                float rightVal = audioBuffer[bufIdxR];

                int x1 = (int)((width / 2) + (leftVal * (width * 0.4f)));
                int y1 = (int)((height / 2) - (rightVal * (height * 0.4f)));

                int nextIdxL = (bufferIndex + ((i + 1) * 2)) % BUFFER_SIZE;
                int nextIdxR = (bufferIndex + ((i + 1) * 2) + 1) % BUFFER_SIZE;

                int x2 = (int)((width / 2) + (audioBuffer[nextIdxL] * (width * 0.4f)));
                int y2 = (int)((height / 2) - (audioBuffer[nextIdxR] * (height * 0.4f)));

                SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
            }
        }

        SDL_SetRenderTarget(renderer, NULL);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, trailTexture, NULL, NULL);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(trailTexture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    ma_device_uninit(&device);
    ma_decoder_uninit(&decoder);

    return 0;
}
