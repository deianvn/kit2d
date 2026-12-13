#include "kit2d/core.hpp"
#include "TestSupport.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>

namespace {

    struct WaveFile {
        const char* path { "audio-test.wav" };

        WaveFile() {
            std::ofstream file(path, std::ios::binary);
            const auto number = [&](unsigned value, int bytes) {
                for (int i = 0; i < bytes; ++i)
                    file.put(static_cast<char>((value >> (i * 8)) & 255));
            };
            file.write("RIFF", 4);
            number(36 + 960, 4);
            file.write("WAVEfmt ", 8);
            number(16, 4);
            number(1, 2);
            number(1, 2);
            number(48000, 4);
            number(96000, 4);
            number(2, 2);
            number(16, 2);
            file.write("data", 4);
            number(960, 4);
            for (int i = 0; i < 480; ++i)
                number(i % 2 ? 1000 : 0, 2);
            if (!file)
                throw std::runtime_error { "Cannot create test WAV" };
        }

        ~WaveFile() {
            std::remove(path);
        }
    };

}

int main() {
    try {
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
        kit2d::Kit kit { 0 };
        WaveFile file;
        kit2d::Audio audio;
        kit2d::Sound empty;
        test::checkThrows<std::logic_error>([&] { audio.play(empty); });
        test::checkThrows<std::runtime_error>([] {
            kit2d::Sound missing { "missing-audio-test.wav" };
        });
        kit2d::Sound sound { file.path };
        test::check(sound.isLoaded(), "WAV must load");
        const auto first = audio.play(sound, 0.5f, true);
        const auto second = audio.play(sound, 1.0f, true);
        audio.pause(first);
        test::check(!audio.isPlaying(first) && audio.isPlaying(second),
            "Pausing one voice must not pause another");
        audio.resume(first);
        test::check(audio.isPlaying(first), "Paused voice must resume");
        sound = {};
        SDL_Delay(50);
        test::check(audio.isPlaying(first), "Looping voices must retain sound data");
        audio.stop(first);
        test::check(!audio.isPlaying(first) && audio.isPlaying(second),
            "Stopping one voice must preserve another");
        audio.stopAll();
        test::check(!audio.isPlaying(second), "Stop all must stop every voice");
        audio.pause(first);
        audio.resume(first);
        audio.stop(first);
        test::checkThrows<std::invalid_argument>([&] { audio.setVolume(-1.0f); });
        test::checkThrows<std::invalid_argument>([&] {
            audio.setVolume(std::numeric_limits<float>::quiet_NaN());
        });
        kit2d::AssetManager assets;
        assets.loadSound(file.path);
        assets.process();
        const auto& sample = assets.getSound(file.path);
        const auto loop = audio.play(sample, 0.5f, true);
        const auto once = audio.play(sample);
        const auto another = audio.play(sample);
        for (int i = 0; i < 100 && audio.isPlaying(once); ++i)
            SDL_Delay(5);
        for (int i = 0; i < 100 && audio.isPlaying(another); ++i)
            SDL_Delay(5);
        test::check(!audio.isPlaying(once) && !audio.isPlaying(another) && audio.isPlaying(loop),
            "Finishing adjacent one-shots must preserve the active loop");
        audio.resume(once);
        test::check(!audio.isPlaying(once), "A finished playback cannot be resumed");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
