#pragma once

#include <Alpha/Engine/MegaDrive.hpp>

namespace Church::Font {
namespace MD = Alpha::Engine::MegaDrive;
using MD::Byte;

// Each glyph is five pixels wide, with an extra column and row for the shadow.
// ASCII A-Z, then Russian capitals in Unicode order. The same tile is shared
// by upper and lower case, so both alphabets stay resident in VRAM.
struct Bitmap { Byte rows[7]; };
inline constexpr Bitmap shapes[]{
    {}, {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,14}, {17,17,17,31,17,17,17}, {14,4,4,4,4,4,14},
    {7,2,2,2,2,18,12}, {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,25,21,19,19,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4}, {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4}, {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
    // А..Я, Ё
    {14,17,17,31,17,17,17}, {31,16,16,30,17,17,30}, {30,17,17,30,17,17,30},
    {31,16,16,16,16,16,16}, {6,10,10,10,10,31,17}, {31,16,16,30,16,16,31},
    {21,21,21,14,21,21,21}, {14,17,1,6,1,17,14}, {17,17,19,21,25,17,17},
    {10,4,17,19,21,25,17}, {17,18,20,24,20,18,17}, {7,9,9,9,9,9,17},
    {17,27,21,21,17,17,17}, {17,17,17,31,17,17,17}, {14,17,17,17,17,17,14},
    {31,17,17,17,17,17,17}, {30,17,17,30,16,16,16}, {14,17,16,16,16,17,14},
    {31,4,4,4,4,4,4}, {17,17,17,15,1,1,14}, {4,14,21,21,21,14,4},
    {17,17,10,4,10,17,17}, {18,18,18,18,18,31,1}, {17,17,17,15,1,1,1},
    {21,21,21,21,21,21,31}, {21,21,21,21,21,31,1}, {24,8,8,14,9,9,14},
    {17,17,17,29,21,21,29}, {16,16,16,30,17,17,30}, {14,17,1,7,1,17,14},
    {18,21,21,29,21,21,18}, {15,17,17,15,5,9,17}, {10,0,31,16,30,16,31},
    // 0..9, punctuation and ornaments
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14},
    {0,0,0,0,0,6,6}, {0,0,0,0,6,6,4}, {4,4,4,4,4,0,4}, {14,17,1,2,4,0,4},
    {4,4,8}, {0,4,4,0,4,4}, {0,0,0,31}, {0,4,4,31,4,4}, {1,1,2,4,8,16,16},
    {0,16,24,28,24,16}, {0,1,3,7,3,1}, {4,14,27,17,27,14,4},
    {4,4,31,4,4,4,4}, {0,4,4,0,4,4,8}, {10,10}, {0,0,0,0,0,0,21},
    {0,0,17,10,4,10,17}
};
constexpr unsigned count = sizeof shapes / sizeof(Bitmap);
constexpr char32_t punctuation[] = U".,!?’:-+/><◇†;\"…×";
static_assert(count == 69 + sizeof punctuation / sizeof(char32_t));

constexpr Byte glyph(char32_t c) {
    if (c == U' ') return 0;
    if (c >= U'a' && c <= U'z') c -= 32;
    if (c >= U'а' && c <= U'я') c -= 32;
    if (c >= U'A' && c <= U'Z') return 1 + c - U'A';
    if (c >= U'А' && c <= U'Я') return 27 + c - U'А';
    if (c == U'Ё' || c == U'ё') return 59;
    if (c >= U'0' && c <= U'9') return 60 + c - U'0';
    if (c == U'\'') c = U'’';
    for (unsigned i = 0; punctuation[i]; ++i)
        if (punctuation[i] == c) return 70 + i;
    return 73;
}

constexpr unsigned first = 1321;
constexpr Byte rule = count * 2;
constexpr Byte cross = rule + 1;
constexpr Byte corner = rule + 2;
constexpr Byte full = rule + 3;
constexpr Byte empty = rule + 4;
static_assert(first + empty < 1536);
struct Patterns { MD::Tile tiles[empty + 1]{}; };

consteval Patterns patterns() {
    Patterns result;
    for (unsigned i = 0; i < rule; ++i) {
        auto& tile = result.tiles[i];
        for (unsigned y = 0; y < 8; ++y) {
            unsigned pixels = 0;
            for (unsigned x = 0; x < 8; ++x) {
                const bool ink = y < 7 && (shapes[i % count].rows[y] & (64 >> x));
                const bool shade = y && (shapes[i % count].rows[y-1] & (128 >> x));
                pixels = pixels * 16 + (ink ? (i < count ? 2 : 3) : shade ? 6 : 1);
            }
            tile.rows[y] = pixels;
        }
    }
    result.tiles[rule] = {{0x11111111,0x11111111,0x11111111,0x33333333,0x66666666,0x11111111,0x11111111,0x11111111}};
    result.tiles[cross] = {{0x11188111,0x11133111,0x18333381,0x13333331,0x11133111,0x11133111,0x11133111,0x11133111}};
    result.tiles[corner] = {{0x11133111,0x11311311,0x13177131,0x31788713,0x31788713,0x13177131,0x11311311,0x11133111}};
    result.tiles[full] = {{0x11111111,0x11111111,0x44444441,0x48888841,0x44444441,0x44444441,0x66666661,0x11111111}};
    result.tiles[empty] = {{0x11111111,0x11111111,0x77777771,0x76666671,0x76666671,0x77777771,0x66666661,0x11111111}};
    return result;
}

inline void upload() {
    static constexpr MD::Word palette[]{0x000,0x422,0xcee,0x08e,0x8e6,0x46e,0x200,0x206,0xeee};
    static constexpr auto art = patterns();
    for (unsigned i = 1; i < 9; ++i) MD::color(48+i, palette[i]);
    for (unsigned i = 0; i <= empty; ++i) MD::tile(first+i, art.tiles[i]);
}
}
