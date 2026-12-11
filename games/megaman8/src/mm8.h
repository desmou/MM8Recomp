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

// UpdateLayers, once a frame: for each layer that is on, draws its window and gives the screen its scroll and
// priority. Its first instruction saves r14.
constexpr uint32_t kUpdateLayers = 0x06011BC8;
constexpr uint32_t kUpdateLayersSize = 0x27C;
constexpr uint64_t kUpdateLayersHash = 0x4897969802847200ull;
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
// (what follows is known of layer 0, whose camera is the stage's; the other two are worked out from it)
constexpr uint32_t kLayerMove = 0x01;   // byte: how the camera moves (kCameraMoves)
constexpr uint32_t kLayerKeep = 0x03;   // byte: how it is kept in (kCameraKeeps)
constexpr uint32_t kLayerWasX = 0x0A;   // word: the camera the frame before
constexpr uint32_t kLayerWasY = 0x0C;   // word
constexpr uint32_t kLayerMaxXTo = 0x12; // word: where the limits are going (the stage sets these as it goes on) ...
constexpr uint32_t kLayerMinXTo = 0x14;
constexpr uint32_t kLayerMaxX = 0x1A; // word: ... and where they are now: the most and the least the camera may be
constexpr uint32_t kLayerMinX = 0x1C;
constexpr uint32_t kLayerMoveX = 0x26; // word: how far the camera goes each frame when it moves by itself
constexpr uint32_t kLayerMoveY = 0x28;

// What DrawWindow and DrawColumn work with
constexpr uint32_t kDraw = 0x0607381C;
constexpr uint32_t kDrawLayout = 0x08; // long: the layer's layout (UpdateLayers sets it before DrawWindow)

// A layer's layout: which screen of the stage is where, 32 screens across. A screen is 16 by 16 tiles, a word
// each (kScreens: 512 bytes a screen): the tile's number in its low 12 bits, bits 12 and 13 for the pattern
// name's special priority and colour calculation. A tile's character and palette are in kTiles (4 bytes each:
// the character number, a word, then the palette, a byte).
constexpr uint32_t kScreens = 0x06036438;
constexpr uint32_t kTiles = 0x06055038;
// The three layers' layouts, 32 rows of 32 bytes each. Screen 0 is empty, and is what is around a stage.
constexpr uint32_t kLayouts = 0x06054438;
constexpr uint32_t kLayoutSize = 0x400;

// The buffers: two sets (kBufferSet says which is being drawn), three layers each, 0x800 bytes each: rows of
// 32 pattern names of two words
constexpr uint32_t kBufferSet = 0x0602D915; // byte
constexpr uint32_t kBuffers = 0x0602B46C;   // long [2][3]
constexpr uint32_t kBufferRowBytes = 0x80;
constexpr int kWindowColumns = 22, kWindowRows = 16;

// --- The camera ---------------------------------------------------------------------------------------------
//
// UpdateCameras, once a frame: notes how far the player has moved since the frame before (kPlayerMoved), then
// UpdateCamera, MoveLayer1 and MoveLayer2 (it ends by going on into that one: not a call).
constexpr uint32_t kUpdateCameras = 0x06012590;
constexpr uint32_t kPlayerMoved = 0x0607382C; // words: across, down

// UpdateCamera(r4: layer 0): keeps the old place; moves the camera (kCameraMoves by kLayerMove:
// 0 puts it 160 dots left of the player, 1 moves it by itself); has the limits take a step towards where they
// are going (StepLimits: 2 dots a frame, more as the player moves, and at once when the camera is not held by
// them); keeps the camera within the limits (kCameraKeeps by kLayerKeep; some work the height out from x, for a
// slope); then ShakeCamera. The least x a camera may have is the left edge of what a 4:3 picture may show, and
// the most is 320 dots short of the right edge.
constexpr uint32_t kUpdateCamera = 0x060125BC;
constexpr uint32_t kCameraMoves = 0x0602B484; // long [2]: routines (r4: the layer)
constexpr uint32_t kStepLimits = 0x0601268E;
constexpr uint32_t kCameraKeeps = 0x0602B48C; // long [4]: routines (r4: the layer)
constexpr uint32_t kShakeCamera = 0x0601264E;
//
// A stage's own code moves the limits as the stage goes on, and in places sets both to one x and waits for the
// camera to be exactly there (a room the camera is locked in). So where the camera is must stay as the game
// works it out.

// The camera the sprites are placed by: the stage's main loop (2NDREAD.PRG) copies layer 0's x and y here each
// frame, then calls DrawSprites (the objects QueueSprite was given, each by DrawSprite) and then UpdateLayers
constexpr uint32_t kPictureX = 0x0602E20A; // word
constexpr uint32_t kPictureY = 0x0602E20C; // word
constexpr uint32_t kDrawSprites = 0x06010CA8;
constexpr uint32_t kDrawSpritesSize = 0x9A;
constexpr uint64_t kDrawSpritesHash = 0xFDA3CF20CF23CF2Full;
constexpr uint32_t kDrawSprite = 0x06011064;
constexpr uint32_t kStageLoopAfterDrawSprites = 0x0020A2AA; // where DrawSprites returns to in the stage's main loop

// MoveLayer1(r4: layer 1) and MoveLayer2(r4: layer 2): each keeps the layer's old place, then the routine that kLayerMove picks from the layer's table puts the layer where it belongs for
// layer 0's camera (half its x, a quarter, two thirds, ...: plus the layer's own offsets), or moves it by itself.
// Those routines write nothing but the layer's record.
constexpr uint32_t kMoveLayer1 = 0x0601299A;
constexpr uint32_t kLayer1Moves = 0x0602B49C; // long [12]: routines (r4: the layer)
constexpr uint32_t kMoveLayer2 = 0x06012BE6;
constexpr uint32_t kLayer2Moves = 0x0602B4CC; // long [14]

// --- The player ---------------------------------------------------------------------------------------------

constexpr uint32_t kPlayer = 0x0602FF98;
constexpr uint32_t kPlayerX = 0x0C; // word, in dots of the stage (the fraction is the word after)
constexpr uint32_t kPlayerY = 0x10; // word
constexpr uint32_t kPlayerWasX = 0x34; // word: where the player was the frame before
constexpr uint32_t kPlayerWasY = 0x36;
constexpr uint32_t kPlayerState = 0x0602DA98;
constexpr uint32_t kPlayerStateSides = 0x1A; // byte: 2 when the picture's sides do not hold the player

// KeepPlayerIn (2NDREAD.PRG), once a frame: a camera that moves by itself carries the player with it; then the
// player is kept 16 dots inside the picture's left and right edges (pushed back by up to 8 dots a frame), and
// then, from kKeepPlayerInRest, inside its top and bottom. The first part is what the lift is checked against.
constexpr uint32_t kKeepPlayerIn = 0x0020EDEC;
constexpr uint32_t kKeepPlayerInSize = 0x96;
constexpr uint64_t kKeepPlayerInHash = 0x193E13744E324488ull;
constexpr uint32_t kKeepPlayerInRest = 0x0020EE82; // r4: the player, r5: layer 0, r7: -8, r14: kPlayerState

// LeavePictureDead(r4: the player) (2NDREAD.PRG), once a frame: no life left when the player touches a deadly
// tile, is 8 dots or more left of the picture (pushed out of it by a camera that moves by itself), or is more
// than 0x110 dots below its top. Its first instruction loads r6 with layer 0.
constexpr uint32_t kLeavePictureDead = 0x0020DEB0;
constexpr uint32_t kLeavePictureDeadSize = 0x82;
constexpr uint64_t kLeavePictureDeadHash = 0x872D5F6B6416505Dull;

// --- Objects (enemies, shots, effects: the player's record starts the same way) ---------------------------------

constexpr uint32_t kObjectDrawn = 0x05; // byte: 1 when it was given to be drawn this frame
constexpr uint32_t kObjectX = 0x0C;     // word, in dots of the stage
constexpr uint32_t kObjectY = 0x10;     // word

// Where an object is, against the picture (320 by 240 from the camera). An object's own code calls these.
// Near(r4: object) -> r0: 1 when it is less than 56 dots outside the picture. (Most objects go when it is 0.)
constexpr uint32_t kNear = 0x06013E10;
constexpr uint32_t kNearSize = 0x40;
constexpr uint64_t kNearHash = 0x0048D6287FFADBF0ull;
// NearBy(r4: object, r5: dots across, r6: dots down) -> r0: the same, with the distances given
constexpr uint32_t kNearBy = 0x06013E52;
constexpr uint32_t kNearBySize = 0x4E;
constexpr uint64_t kNearByHash = 0xD5EA027F37853E4Bull;
// DrawIfNear(r4: object): gives it to be drawn (QueueSprite) when it is less than 32 dots outside the picture's
// sides and top (and less than 112 below it: the test is of a square, 0x180 dots each way)
constexpr uint32_t kDrawIfNear = 0x06013FCC;
constexpr uint32_t kDrawIfNearSize = 0x40;
constexpr uint64_t kDrawIfNearHash = 0xCE8E833DBB9DB700ull;
// DrawIfNearBy(r4: object, r5: dots): the same, with the distance given (the square is 320 and twice that)
constexpr uint32_t kDrawIfNearBy = 0x0601400C;
constexpr uint32_t kDrawIfNearBySize = 0x54;
constexpr uint64_t kDrawIfNearByHash = 0x93B956B504819F92ull;
// QueueSprite(r4: object): puts it in the list of its priority, to be drawn at the end of the frame
constexpr uint32_t kQueueSprite = 0x0601406C;

// A stage's objects are a list of where each first is (8 bytes each: a byte that says whether it is out, two
// bytes for the object, its kind (0xFF ends the list), x and y). An object comes out when its place is in a box
// given to ComeOutIn(r4: left, r5: right, r6: top, r7: bottom, and two words on the stack that are added to its
// place). ComeOutAsCameraMoves, once a frame: when the camera has moved across, the box is a strip 32 dots
// wide that starts 16 dots outside the picture's edge on the side it moves to, from 48 dots above the picture
// to 48 below it; when it has moved up or down, a strip above or below, from 48 dots left of the picture to 48
// right of it. ComeOutAll, when a stage starts: the box is everything less than 48 dots outside the picture.
constexpr uint32_t kComeOutAsCameraMoves = 0x060169F0;
constexpr uint32_t kComeOutAsCameraMovesSize = 0xB6;
constexpr uint64_t kComeOutAsCameraMovesHash = 0x85C144C6722C7BB2ull;
constexpr uint32_t kComeOutAll = 0x06016AA6;
constexpr uint32_t kComeOutAllSize = 0x30;
constexpr uint64_t kComeOutAllHash = 0xB45A85F1AFA37F18ull;
constexpr uint32_t kComeOutIn = 0x06016AD6;

} // namespace mm8
