#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

namespace kit2d {
    // Push interleaved signed 16-bit stereo audio. One frame is a pair of samples.
    class PcmStream {
    public:
        explicit PcmStream(int sampleRate);
        ~PcmStream();
        int sampleRate() const noexcept;
        std::size_t queuedFrames() const;
        void write(const std::int16_t* samples, std::size_t frames);
        void setPaused(bool paused);
        void clear();

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };
}
