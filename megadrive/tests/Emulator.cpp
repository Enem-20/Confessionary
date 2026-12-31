// Linux host test. Drives the packaged cartridge through BlastEm's libretro ABI.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace {
namespace fs = std::filesystem;
constexpr unsigned width = 320, height = 224;
using Frame = std::array<std::uint32_t, width * height>;
struct GameInfo { const char* path; const void* data; std::size_t size; const char* meta; };
struct AVInfo { unsigned width, height, maxWidth, maxHeight; float aspect; double fps, sampleRate; };

void check(bool condition, const char* description) {
    if (!condition) {
        std::fprintf(stderr, "%s\n", description);
        std::exit(1);
    }
}

struct Signal {
    unsigned count{};
    double sum{}, squares{};
    void sample(std::int16_t value) {
        ++count;
        sum += value;
        squares += double(value) * value;
    }
    double rms() const {
        check(count > 1000, "Insufficient audio samples");
        const auto mean = sum / count;
        return std::sqrt(std::max(0., squares / count - mean * mean));
    }
};

struct Host {
    Frame frame{};
    Signal audio;
    void (*run)(){};
    unsigned buttons{}, format{};
    bool presented{};
    fs::path output;

    void advance(unsigned frames, unsigned keys = 0) {
        buttons = keys;
        while (frames--) {
            presented = false;
            run();
            check(presented, "Missing 320x224 frame from BlastEm");
        }
    }
    void tap(unsigned keys) {
        advance(3, keys);
        advance(12);
    }
    void capture(const char* name) const {
        if (output.empty()) return;
        auto path = output / (std::string(name) + ".ppm");
        auto* file = std::fopen(path.c_str(), "wb");
        check(file, "Cannot open screenshot");
        std::fprintf(file, "P6\n%u %u\n255\n", width, height);
        for (auto p : frame) for (int shift : {16, 8, 0}) std::fputc((p >> shift) & 255, file);
        check(!std::ferror(file) && !std::fclose(file), "Cannot write screenshot");
    }
    unsigned changes(const Frame& prior, unsigned x0, unsigned y0, unsigned x1, unsigned y1) const {
        unsigned result{};
        for (unsigned y = y0; y < y1; ++y)
            for (unsigned i = y * width + x0; i < y * width + x1; ++i)
                result += (frame[i] ^ prior[i]) & 0xffffffu ? 1 : 0;
        return result;
    }
    unsigned panel(const Frame& prior) const { return changes(prior, 8, 88, 312, 200); }
} host;

bool environment(unsigned cmd, void* data) {
    if (cmd == 2 || cmd == 3) { // No overscan or frame duplication.
        *static_cast<bool*>(data) = false;
        return true;
    }
    if (cmd == 10) {
        std::memcpy(&host.format, data, sizeof(host.format));
        return host.format == 1; // XRGB8888
    }
    return cmd == 11 || cmd == 37;
}

void video(const void* data, unsigned w, unsigned h, std::size_t pitch) {
    if (!data || host.format != 1 || w != width || (h != height && h != 240) || pitch < width * 4) return;
    auto* row = static_cast<const unsigned char*>(data) + (h - height) / 2 * pitch;
    for (unsigned y = 0; y < height; ++y)
        std::memcpy(host.frame.data() + y * width, row + y * pitch, width * 4);
    host.presented = true;
}
void sample(std::int16_t left, std::int16_t) { host.audio.sample(left); }
std::size_t batch(const std::int16_t* samples, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) host.audio.sample(samples[2 * i]);
    return count;
}
std::int16_t input(unsigned port, unsigned device, unsigned index, unsigned key) {
    return port == 0 && device == 1 && index == 0 && key < 16 && (host.buttons & (1u << key));
}

template<class Signature>
Signature* symbol(void* library, const char* name) {
    auto* address = reinterpret_cast<Signature*>(dlsym(library, name));
    check(address != nullptr, name);
    return address;
}

void verify(unsigned rate) {
    // BlastEm maps Mega Drive A/B/C to libretro B/A/R.
    constexpr unsigned a = 1, start = 8, down = 32, right = 128, b = 256, c = 2048;
    for (unsigned i = 0; i < 120; ++i) host.run();
    host.advance(5);
    host.capture("church");
    const auto scene = host.frame;
    std::array<std::uint32_t, 64> palette{};
    unsigned colors{}, painted{};
    for (unsigned y = 24; y < 192; ++y) for (unsigned x = 24; x < 296; ++x) {
        const auto pixel = scene[y * width + x] & 0xffffff;
        painted += pixel != (scene[y * width] & 0xffffff);
        auto end = palette.begin() + colors;
        if (colors < palette.size() && std::find(palette.begin(), end, pixel) == end) palette[colors++] = pixel;
    }
    check(colors >= 16 && painted > 16000, "Church artwork missing");

    host.tap(start);
    host.capture("language");
    check(host.changes(scene, 0, 0, width, 16) + host.changes(scene, 0, 200, width, height) > 40,
          "Start did not change HUD language");
    host.tap(start);
    host.audio = {};
    host.tap(a);
    host.advance(2 * rate);
    host.capture("visitor");
    check(host.panel(scene) > 8000, "Entering the booth did not show a visitor");
    auto previous = host.frame;
    host.tap(a);
    host.capture("question");
    check(host.panel(previous) > 100, "No choice of replies");
    previous = host.frame;
    host.tap(down);
    host.capture("selection");
    check(host.panel(previous) > 8, "No selection change");
    previous = host.frame;
    host.tap(a);
    host.capture("verdict");
    check(host.panel(previous) > 100, "Verdict missing");
    // The first visitor of this seed is a penitent. Banishment causes an
    // intrusion after departure, leaving a trace that can be inspected.
    previous = host.frame;
    host.tap(a);
    host.advance(3 * rate);
    host.capture("intrusion");
    check(host.panel(previous) > 100, "No intrusion after a wrong verdict");
    const auto signal = host.audio.rms();
    check(signal > 25, "No audio during interaction");
    host.tap(b);
    check(host.panel(scene) < 1000, "Leaving the booth did not restore the scene");
    host.tap(c);
    host.capture("trace");
    check(host.panel(scene) > 8000, "No trace to inspect after intrusion");
    host.tap(b);
    host.capture("returned");
    check(host.panel(scene) < 1000, "Closing the trace did not restore the scene");

    // The pillar blocks the route directly right from spawn. Move down into
    // the central aisle before walking east.
    previous = host.frame;
    host.advance(2 * rate / 3, right);
    host.advance(rate / 3);
    check(host.changes(previous, 197, 96, 221, 124) < 5, "Player passed through the pillar");
    host.advance(2 * rate / 3, down);
    host.advance(rate / 3);
    check(host.changes(previous, 175, 124, 199, 150) > 32, "Player did not reach the central aisle");
    previous = host.frame;
    Frame last;
    unsigned changes{};
    for (unsigned i = 0; i < 2 * rate / 3; ++i) {
        std::copy_n(host.frame.begin() + 116 * width, 36 * width, last.begin() + 116 * width);
        host.advance(1, right);
        changes += host.changes(last, 177, 116, 221, 152) != 0;
    }
    host.capture("walk");
    const auto oldPixels = host.changes(previous, 177, 116, 195, 152);
    const auto newPixels = host.changes(previous, 196, 116, 221, 152);
    check(oldPixels > 32 && newPixels > 32, "Player did not walk to the right");
    // At 35 px/s plus acceleration, expect ~19 distinct pixel positions in 2/3 s.
    check(changes >= 15 && host.changes(previous, 205, 116, 221, 152) > 16, "Slow or stalled movement");
    check(host.changes(previous, 0, 24, width, 195) < 1200, "Unexpected scene change while walking");
    std::printf("%u Hz, %u colors, booth and reply passed, interaction RMS %.1f, %u walk updates in %u frames\n",
                rate, colors, signal, changes, 2 * rate / 3);
}
}

int main(int argc, char** argv) {
    fs::path core;
    bool pal{};
    for (int i = 2; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--core" && i + 1 < argc) core = argv[++i];
        else if (arg == "--output" && i + 1 < argc) host.output = argv[++i];
        else if (arg == "--pal") pal = true;
        else check(false, "Invalid emulator option");
    }
    check(argc >= 2 && !core.empty(), "Usage: Emulator ROM --core LIB [--output DIR] [--pal]");
    if (!host.output.empty()) fs::create_directories(host.output);
    const auto rom = fs::absolute(argv[1]);
    const auto size = fs::file_size(rom);
    check(size >= 512 && size <= (4u << 20), "Invalid cartridge size");
    std::vector<unsigned char> bytes(size);
    auto* file = std::fopen(rom.c_str(), "rb");
    check(file && std::fread(bytes.data(), 1, size, file) == size && !std::fclose(file), "Cannot read ROM");
    if (pal) std::memcpy(bytes.data() + 0x1f0, "E  ", 3); // In-memory region override only.

    auto* lib = dlopen(fs::absolute(core).c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!lib) check(false, dlerror());
    auto connect = [lib](const char* name, auto fn) { symbol<void(decltype(fn))>(lib, name)(fn); };
    connect("retro_set_environment", environment);
    connect("retro_set_video_refresh", video);
    connect("retro_set_audio_sample", sample);
    connect("retro_set_audio_sample_batch", batch);
    connect("retro_set_input_poll", +[] {});
    connect("retro_set_input_state", input);
    symbol<void()>(lib, "retro_init")();
    GameInfo game{rom.c_str(), bytes.data(), bytes.size(), nullptr};
    check(symbol<bool(const GameInfo*)>(lib, "retro_load_game")(&game), "BlastEm rejected ROM");
    host.run = symbol<void()>(lib, "retro_run");
    AVInfo av{};
    symbol<void(AVInfo*)>(lib, "retro_get_system_av_info")(&av);
    const unsigned rate = pal ? 50 : 60;
    check(std::abs(av.fps - rate) < 1, "Unexpected video standard");
    verify(rate);
    symbol<void()>(lib, "retro_unload_game")();
    symbol<void()>(lib, "retro_deinit")();
    dlclose(lib);
}
