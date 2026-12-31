#pragma once

#include <Alpha/Engine/GameAudio.hpp>
#include <array>

namespace Mobile {
namespace detail {

// A short, damped contact noise. Confirm has a brighter attack than cancel.
// Encode each 28-sample block directly into the SPU format used by GameAudio.
consteval auto click(bool confirm) {
    constexpr unsigned blocks = 32, frames = blocks * 28;
    std::array<unsigned char, blocks * 16> bytes{};
    std::uint32_t noise = confirm ? 113u : 271u;
    double contact = 0, body = 0, speed = 0;
    for (unsigned block = 0; block < blocks; ++block) {
        int pcm[28]{};
        int peak = 0;
        for (unsigned i = 0; i < 28; ++i) {
            const unsigned frame = block * 28 + i;
            noise = noise * 1664525u + 1013904223u;
            const double impulse = int(noise >> 16) - 32768;
            contact += (impulse - contact) * (confirm ? .36 : .18);
            speed += (contact - body) * (confirm ? .052 : .018) - speed * .12;
            body += speed;
            const double attack = frame < 24 ? double(frame) / 24 : 1.0;
            const double tail = double(frames - frame) / frames;
            const int sample = int((body + contact * .28) * attack * tail * tail * tail);
            pcm[i] = sample < -28000 ? -28000 : sample > 28000 ? 28000 : sample;
            const int magnitude = pcm[i] < 0 ? -pcm[i] : pcm[i];
            if (peak < magnitude) peak = magnitude;
        }
        unsigned shift = 0;
        while (shift < 12 && peak <= 7 * (2048 >> shift)) ++shift;
        const int scale = 4096 >> shift;
        bytes[block * 16] = static_cast<unsigned char>(shift);
        for (unsigned i = 0; i < 28; ++i) {
            const int quantized = (pcm[i] + (pcm[i] < 0 ? -scale : scale) / 2) / scale;
            bytes[block * 16 + 2 + i / 2] |= (quantized & 15) << (4 * (i & 1));
        }
    }
    bytes[(blocks - 1) * 16 + 1] = 1;
    return bytes;
}

}

class Cues {
    Alpha::Engine::Sound accept_{}, cancel_{};
public:
    Alpha::Engine::Status open(Alpha::Engine::GameAudio& audio) {
        alignas(4) static constexpr auto accept = detail::click(true);
        alignas(4) static constexpr auto cancel = detail::click(false);
        auto first = audio.uploadSound(accept.data(), accept.size());
        if (!first) return Alpha::Engine::fail(first.error());
        auto second = audio.uploadSound(cancel.data(), cancel.size());
        if (!second) return Alpha::Engine::fail(second.error());
        accept_ = *first;
        cancel_ = *second;
        return {};
    }
    Alpha::Engine::Status play(Alpha::Engine::GameAudio& audio, bool confirm) const {
        return audio.play(confirm ? accept_ : cancel_, 48000, confirm ? 0x1000 : 0x1800);
    }
};

}
