#pragma once
#define MINIAUDIO_IMPLEMENTATION
#include "libs/miniaudio.h"
#include <iostream>
#include <string>
#include <vector>

class AudioSystem {
private:
    ma_engine engine;
    ma_sound ambientOcean;
    ma_sound ambientBubbles;
    std::vector<ma_sound*> activeOneShots;
    bool initialized = false;
    bool oceanLoaded = false;
    bool bubblesLoaded = false;

    void cleanupFinishedOneShots() {
        for (size_t i = 0; i < activeOneShots.size(); ) {
            ma_sound* s = activeOneShots[i];
            if (!ma_sound_is_playing(s)) {
                ma_sound_uninit(s);
                delete s;
                activeOneShots.erase(activeOneShots.begin() + i);
            } else {
                ++i;
            }
        }
    }

public:
    bool init() {
        if (ma_engine_init(nullptr, &engine) != MA_SUCCESS) {
            std::cerr << "[Audio] Failed to initialize miniaudio engine\n";
            return false;
        }
        initialized = true;
        return true;
    }

    void playOceanLoop(const std::string& path, float volume = 0.25f) {
        if (!initialized) return;
        if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, &ambientOcean) == MA_SUCCESS) {
            ma_sound_set_looping(&ambientOcean, MA_TRUE);
            ma_sound_set_volume(&ambientOcean, volume);
            ma_sound_start(&ambientOcean);
            oceanLoaded = true;
        } else {
            std::cerr << "[Audio] Could not load ocean file: " << path << "\n";
        }
    }

    void playBubblesLoop(const std::string& path, float volume = 0.14f) {
        if (!initialized) return;
        if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_STREAM, nullptr, nullptr, &ambientBubbles) == MA_SUCCESS) {
            ma_sound_set_looping(&ambientBubbles, MA_TRUE);
            ma_sound_set_volume(&ambientBubbles, volume);
            ma_sound_start(&ambientBubbles);
            bubblesLoaded = true;
        } else {
            std::cerr << "[Audio] Could not load bubbles file: " << path << "\n";
        }
    }

    void setAmbientVolumes(float oceanVol, float bubblesVol) {
        if (oceanLoaded) ma_sound_set_volume(&ambientOcean, oceanVol);
        if (bubblesLoaded) ma_sound_set_volume(&ambientBubbles, bubblesVol);
    }

    void playOneShot(const std::string& path, float volume = 0.85f) {
        if (!initialized) return;
        cleanupFinishedOneShots();

        ma_sound* sound = new ma_sound();
        if (ma_sound_init_from_file(&engine, path.c_str(), 0, nullptr, nullptr, sound) == MA_SUCCESS) {
            ma_sound_set_volume(sound, volume);
            ma_sound_start(sound);
            activeOneShots.push_back(sound);
        } else {
            delete sound;
            std::cerr << "[Audio] Could not play sound: " << path << "\n";
        }
    }

    void update() {
        if (!initialized) return;
        cleanupFinishedOneShots();
    }

    void shutdown() {
        for (ma_sound* s : activeOneShots) {
            ma_sound_stop(s);
            ma_sound_uninit(s);
            delete s;
        }
        activeOneShots.clear();

        if (oceanLoaded) {
            ma_sound_stop(&ambientOcean);
            ma_sound_uninit(&ambientOcean);
            oceanLoaded = false;
        }
        if (bubblesLoaded) {
            ma_sound_stop(&ambientBubbles);
            ma_sound_uninit(&ambientBubbles);
            bubblesLoaded = false;
        }
        if (initialized) {
            ma_engine_uninit(&engine);
            initialized = false;
        }
    }
};