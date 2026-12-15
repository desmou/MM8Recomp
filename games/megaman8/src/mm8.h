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
// DrawSprite(r4: the object) makes a group of commands for one object: an origin where the object is in the
// picture (its place in the stage, less the camera's, plus the shake at 0x06067396 and 0x06067398), by
// LocalCoordinates, then the pieces of its frame of animation, each placed from that origin. Its call of
// LocalCoordinates returns here, the object in r13.
constexpr uint32_t kDrawSpriteOrigin = 0x06011176;
constexpr uint32_t kStageLoopAfterDrawSprites = 0x0020A2AA; // where DrawSprites returns to in the stage's main loop
// The title screen is a stage of its own whose camera moves by itself, 11 dots a frame, and is put back 0x400
// dots when it reaches 0x500: its two layers of streaks repeat every two screens (0x200 dots), from the stage's
// second screen on (the first, left of x 0x100, is empty). Its routine (0x0020952C, 2NDREAD.PRG) does that and
// then calls DrawSprites and UpdateLayers. (The same is done at 0x00278F50, in a loop of its own that takes a
// number from 0 to 7 and draws its sprites from x and y 0x100: not seen running, so which screen it is, is not
// known.)
constexpr uint32_t kTitleAfterDrawSprites = 0x0020956E; // where DrawSprites returns to in the title screen's routine
constexpr int kTitleRepeatsTiles = 32;                  // the streaks repeat every so many tiles
constexpr uint32_t kWeaponGetAfterDrawSprites = 0x00278F68; // and in the routine of the screen that shows a weapon got
constexpr int kWeaponGetRepeatsTiles = 64;              // whose streaks repeat every so many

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
// byte: what the player is doing. 0 and 1 while a stage starts (1: beaming in, at the start and again after a
// life is lost), 2 in play, 3 losing a life. Each has its own table of routines, picked by the byte after it.
constexpr uint32_t kPlayerState = 0x01;
constexpr uint8_t kPlayerInPlay = 2;
constexpr uint32_t kPlayerWasX = 0x34; // word: where the player was the frame before
constexpr uint32_t kPlayerWasY = 0x36;

// How the stage stands: which gauges are shown, and more
constexpr uint32_t kStageNumber = 0x0602DA86; // byte: 0 the opening stage, 1 Frost Man's, 2 Clown Man's, ... (tools/devsaves.py)
constexpr uint32_t kStage = 0x0602DA98;
constexpr uint32_t kStageBoss = 0x00;         // long: not 0 while the boss's gauge is shown
constexpr uint32_t kStageLifeGauge = 0x0F;    // byte: not 0 while the player's life gauge is shown
constexpr uint32_t kStageWeaponGauge = 0x10;  // byte: the weapon's
constexpr uint32_t kStageCountGauge = 0x13;   // byte: the frame with a number under them
constexpr uint32_t kStageSides = 0x1A;        // byte: 2 when the picture's sides do not hold the player

// KeepPlayerIn (2NDREAD.PRG), once a frame: a camera that moves by itself carries the player with it; then the
// player is kept 16 dots inside the picture's left and right edges (pushed back by up to 8 dots a frame), and
// then, from kKeepPlayerInRest, inside its top and bottom. The first part is what the lift is checked against.
constexpr uint32_t kKeepPlayerIn = 0x0020EDEC;
constexpr uint32_t kKeepPlayerInSize = 0x96;
constexpr uint64_t kKeepPlayerInHash = 0x193E13744E324488ull;
constexpr uint32_t kKeepPlayerInRest = 0x0020EE82; // r4: the player, r5: layer 0, r7: -8, r14: kStage

// LeavePictureDead(r4: the player) (2NDREAD.PRG), once a frame: no life left when the player touches a deadly
// tile, is 8 dots or more left of the picture (pushed out of it by a camera that moves by itself), or is more
// than 0x110 dots below its top. Its first instruction loads r6 with layer 0.
constexpr uint32_t kLeavePictureDead = 0x0020DEB0;
constexpr uint32_t kLeavePictureDeadSize = 0x82;
constexpr uint64_t kLeavePictureDeadHash = 0x872D5F6B6416505Dull;

// --- The gauges ---------------------------------------------------------------------------------------------
//
// Sprite commands are made in a list in work RAM, as the VDP1 has them, and copied to it. A group of them
// starts with BeginCommands, has a command for its origin (LocalCoordinates(r4: which command, r5: x, r6: y)
// makes one, and the caller counts it), and ends with EndCommands(r4: priority), which links the group in.
constexpr uint32_t kCommands = 0x0605F568;     // 32 bytes each; room for about 1,000
constexpr uint32_t kCommandCount = 0x06067392; // word
constexpr uint32_t kBeginCommands = 0x060097A6;
constexpr uint32_t kLocalCoordinates = 0x060098C4;
constexpr uint32_t kLocalCoordinatesSize = 0x1E;
constexpr uint64_t kLocalCoordinatesHash = 0xCC0672B675E859C1ull;
constexpr uint32_t kEndCommands = 0x060097E0;

// DrawGauges, once a frame from the stage's main loop, after UpdateLayers: one group with its origin at the
// picture's corner. In it: what the stage's code has asked to be written on the picture (DrawMessages); then
// each gauge that kStage says is shown. Each gauge is a frame from a table of pieces (x, y, character) and
// what it holds: the count's (at x 12 to 44, under the life gauge), the boss's (at x 284 to 316), the player's
// life (at x 11 to 44) and the weapon's (beside it).
constexpr uint32_t kDrawGauges = 0x06011280;
constexpr uint32_t kDrawGaugesSize = 0x56;
constexpr uint64_t kDrawGaugesHash = 0x73E5C77BB983C7B4ull;
constexpr uint32_t kDrawMessages = 0x06011758;
constexpr uint32_t kDrawCountGauge = 0x060116BC;
constexpr uint32_t kDrawBossGauge = 0x06011538;
constexpr uint32_t kDrawLifeGauge = 0x060112D6;
constexpr uint32_t kDrawWeaponGauge = 0x060113CE;

// ReadyBlock(r4: the object): one of the blocks that fly in and spell READY when a stage starts. It holds a
// place in the picture (longs at +0x14 and +0x18, 16.16) and every frame takes its place in the stage from
// the camera's: layer 0's x and y and those. (About two dozen routines place an object so.)
constexpr uint32_t kReadyBlock = 0x0025DA8C;
constexpr uint32_t kReadyBlockSize = 0x4E;
constexpr uint64_t kReadyBlockHash = 0x6A4744DDAAB0E0C6ull;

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
// The list. The first byte of each: 0x80 while the object is out, or a number of calls of ComeOutIn to wait
// before it may come out again (every call counts all of them down). An object that goes away by itself has
// the address of its place in the list at +8 and clears the byte (0x060147AE), or sets it to wait (0x0601479E).
constexpr uint32_t kComeOutList = 0x0605E870;
constexpr uint32_t kComeOutEntrySize = 8;
constexpr uint32_t kComeOutKind = 0x03; // byte: 0xFF ends the list
//
// Many objects test where they are against the 4:3 picture by code of their own, with layer 0's x, and go when
// they are outside it (the platform that rises at the first gap of Tengu Man's stage, 0x00263CE8: less than 56
// dots left of the picture, or 0x178 or more right of its left edge). So does the game's own code for many
// more: there are about 240 reads of the camera's x in the two programs.

// HitPlayer(r4: an object) -> r0: 2 when the object touches the player and has hurt them, 0 otherwise. A hit
// takes the object's strength (+0x45) from the player's life (+0x47) and sets the byte after kPlayerState to 8,
// which in play is the routine for being thrown back. It does not look at kPlayerState: while the player beams
// in, 8 is another routine, which moves them 8 dots a frame for good. No stage has an enemy that reaches the
// player then, with a 4:3 picture.
constexpr uint32_t kHitPlayer = 0x06015700;
constexpr uint32_t kHitPlayerSize = 0xAC;
constexpr uint64_t kHitPlayerHash = 0xF1E7DFB6F058FC75ull;

// DamageObject(r4: an object, r5: the weapon) -> r0: what a shot did to it. The object's kind (+0x44) and the
// weapon pick a byte from the table at 0x00296A08: 0x80 nothing (r0 0), 0x82 r0 1, 0x81 r0 3 (with a flash,
// 0x0601454C r5 7); else that much is taken from its life (+0x47, as the player's), with the hit's sound and flash
// (0x0601454C r5 8: sound effect 8), and r0 is 2 while life is left and 4 when it is gone (the object is
// destroyed). Its one caller in 2NDREAD.PRG loads it from 0x0020F29C.
constexpr uint32_t kDamageObject = 0x060157C0;
constexpr uint32_t kDamageObjectSize = 0x80;
constexpr uint64_t kDamageObjectHash = 0xF14F9005CDA5E5BEull;
constexpr uint32_t kObjectDestroyed = 4;

// --- Sound effects ----------------------------------------------------------------------------------------------
//
// PlaySound(r4: the effect) puts a request in the queue at 0x06073244 (EnqueueSound 0x0600BEB6, kind 0) and
// sends the queue to the sound driver at once (0x0600BC8C: a sequence start, 0x0601713C, for each). A second
// entry at 0x0600C3A0 takes a volume in r5 as well (the objects' sounds: an enemy hit, 8, comes that way);
// 0x0600C3BA stops one. Effects found: 0x18 a shot, 0x19 the buster charging, 0x1A its full charge (stopped
// on release), 0x1B the half-charged shot, 0x1C the full one (or 0x3D or 0x3E, picked at random by the shot:
// 0x06014166), 0x01 a jump (or 0x3C), 0x02 landing.
constexpr uint32_t kPlaySound = 0x0600C358;
constexpr uint32_t kPlaySoundSize = 0x14;
constexpr uint64_t kPlaySoundHash = 0x97BED3575E241DACull;
// Where the full-charged shot asks for its sound: PlaySound's return address is one of these
constexpr uint32_t kFullShotSound = 0x0025A7AC;  // (0x1C)
constexpr uint32_t kFullShotSound2 = 0x0025A7BE; // (0x3D or 0x3E)

// QueuePolygon(r4: a polygon): adds a four-cornered shape of one colour to the frame's sprites. A polygon is 0x18
// bytes: its red, green and blue in bytes 4 to 6, and from +8 its four corners, x then y, a word each, by the
// 4:3 picture's dots. Its first instruction saves r14.
constexpr uint32_t kQueuePolygon = 0x060099D8;
constexpr uint32_t kQueuePolygonSize = 0x194;
constexpr uint64_t kQueuePolygonHash = 0xE98CD63A3EC4FBFDull;
constexpr uint32_t kPolygonCorners = 0x08;
// The wipes that close and open a screen (the pinwheel at a stage's start and nine more, each with a routine
// for closing and one for opening: the twenty are listed at 0x0602B208) are made of such polygons, black ones
// that cover the 4:3 picture bit by bit. Their code, from the first routine to the end of the last:
constexpr uint32_t kWipes = 0x0600E358;
constexpr uint32_t kWipesEnd = 0x06010570;

// FlockStart(r4: the object) (2NDREAD.PRG): the first routine of the birds of the opening stage. The one in the
// stage's list (its second byte there has bit 6 set) makes three more, each 0x14A dots right of layer 0's x (10
// dots outside the picture) at a height of its own, and they fly left across the picture. Its first instruction
// saves r14.
constexpr uint32_t kFlockStart = 0x0026B37C;
constexpr uint32_t kFlockStartSize = 0xEE;
constexpr uint64_t kFlockStartHash = 0x37792B806EE01D52ull;
// FlockFly(r4: the object): their routine from then on. The one from the list makes more as it goes, up to
// eight at a time, each at the same place by layer 0's x. Its first instruction saves r14 as well.
constexpr uint32_t kFlockFly = 0x0026B4FC;
constexpr uint32_t kFlockFlySize = 0x20C;
constexpr uint64_t kFlockFlyHash = 0x0ABF6C4E15A2A4E1ull;
constexpr uint32_t kFlockLeads = 0x40; // the bit of an object's byte 7 that says it is the one from the list

// --- The movies ---------------------------------------------------------------------------------------------
//
// PlayMovie(r4, r5, r6: the file's name, r7: whether Start ends it) plays a movie to its end: StartMovie
// (0x0600D7E8) opens the file (OpenFile, which keeps the name's address in kOpenedName) and sets up Sega's
// Cinepak player, then MovieTask (0x0600DA44) runs once a frame until the movie is over. The player decodes
// one frame at a time, in two halves (the lower one on the second SH-2), into kMovieBuffer; when the time for
// that frame has come MovieTask calls ShowFrame, which waits for the vertical blank and has the buffer copied
// to the VDP2's bitmap by DMA. The movies: LOGO.BIN (Capcom's logo) and ROCK8_0.CPK to ROCK8_4.CPK, all 320
// by 224 dots at 15 frames a second; the names are in the program.
constexpr uint32_t kPlayMovie = 0x0600D64C;
constexpr uint32_t kOpenedName = 0x06071074;   // long: the name of the file OpenFile (0x0600A19E) last opened
constexpr uint32_t kMoviePlaying = 0x06073394; // byte: not 0 while a movie plays
constexpr uint32_t kMoviePlayer = 0x06073400;  // long: the Cinepak player's handle
constexpr uint32_t kMovieShownBy = 0x06073404; // byte: 0 or 1: decoded to kMovieBuffer and copied; 2: decoded
                                               // straight into the VDP1's memory (ShowFrame is not called)
constexpr uint32_t kMovieDotBytes = 0x06073405; // byte: 2 (15-bit colour) or 4 (24-bit: 0x80BBGGRR)
constexpr uint32_t kMovieWidth = 0x0607338C;    // word
constexpr uint32_t kMovieHeight = 0x0607338E;   // word
constexpr uint32_t kMovieBuffer = 0x060B89CC;
// The player's handle starts with the address of its work area, and that has at 0x48 how many frames have
// been decoded: when ShowFrame is called the buffer holds the frame of that number less one, counted from 0
// (as an inspection of memory with the opening running showed, at three moments).
constexpr uint32_t kPlayerFrames = 0x48; // long
constexpr uint32_t kShowFrame = 0x0600DF4E;
constexpr uint32_t kShowFrameSize = 0x72; // (with the addresses it uses, which follow it)
constexpr uint64_t kShowFrameHash = 0x155428C821EB613Bull;

} // namespace mm8
