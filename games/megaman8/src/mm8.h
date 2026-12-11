// SPDX-License-Identifier: GPL-3.0-only
// Mega Man 8 (Saturn, USA, T-1216H V1.000): what its code and memory have been found to be, by reading the
// program as it runs (1STREAD.PRG at 0x06008000, 2NDREAD.PRG at 0x00200000). Addresses are the Saturn's.
#pragma once

#include <cstdint>

namespace mm8 {

// --- The stage's scroll screens ---------------------------------------------------------------------------
//
// A stage is drawn on up to three of the VDP2's scroll screens (NBG0, NBG1, NBG2), each a layer of the stage
// with a camera of its own. Every frame the game draws the part of each layer that the picture shows into a
// buffer in work RAM, 32 characters across and 16 down (a character is 16 by 16 dots), and has the whole
// buffer copied to the screen's one page of video memory. It draws 22 columns from the buffer's left edge
// (352 dots), starting at the column the camera is in, and moves the screen by the camera's last four bits.

// UpdateLayers: for each layer that is on, draws its window and gives the screen its scroll and priority
constexpr uint32_t kUpdateLayers = 0x06011BC8;
// DrawWindow(r4: the layer, r5: which, 0-2): the 22 columns, by two calls of DrawColumn each
constexpr uint32_t kDrawWindow = 0x06011E44;
// DrawColumn(r4: how many rows): that many characters downwards from kDraw's place in the stage
constexpr uint32_t kDrawColumn = 0x06011F0E;
// (DrawWindow, DrawColumn and their constants: what the lift of DrawWindow is checked against)
constexpr uint32_t kDrawWindowSize = 0x194;
constexpr uint64_t kDrawWindowHash = 0x2C4A09F70ABDE51Full;

// The layers: 0x30 bytes each
constexpr uint32_t kLayers = 0x0602FEF0;
constexpr uint32_t kLayerSize = 0x30;
constexpr uint32_t kLayerOn = 0x00;       // byte
constexpr uint32_t kLayerPriority = 0x05; // byte
constexpr uint32_t kLayerX = 0x06;        // word: the camera, in dots of the stage
constexpr uint32_t kLayerY = 0x08;        // word

// What DrawWindow and DrawColumn work with
constexpr uint32_t kDraw = 0x0607381C;
constexpr uint32_t kDrawLayout = 0x08; // long: the layer's layout (UpdateLayers sets it before DrawWindow)

// A layer's layout: which screen of the stage is where, 32 screens across. A screen is 16 by 16 tiles, a word
// each (kScreens: 512 bytes a screen): the tile's number in its low 12 bits, bits 12 and 13 for the pattern
// name's special priority and colour calculation. A tile's character and palette are in kTiles (4 bytes each:
// the character number, a word, then the palette, a byte).
constexpr uint32_t kScreens = 0x06036438;
constexpr uint32_t kTiles = 0x06055038;

// The buffers: two sets (kBufferSet says which is being drawn), three layers each, 0x800 bytes each: rows of
// 32 pattern names of two words
constexpr uint32_t kBufferSet = 0x0602D915; // byte
constexpr uint32_t kBuffers = 0x0602B46C;   // long [2][3]
constexpr uint32_t kBufferRowBytes = 0x80;
constexpr int kWindowColumns = 22, kWindowRows = 16;

} // namespace mm8
