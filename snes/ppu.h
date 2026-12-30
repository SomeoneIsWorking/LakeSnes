
#ifndef PPU_H
#define PPU_H

#include <stdint.h>
#include <stdbool.h>

typedef struct Ppu Ppu;

// Widest margin rendered on each side of the 256-pixel view. Sprite x is 9 bits, so a wider
// margin could not tell a right-margin sprite from one far off the left edge.
#define PPU_MAX_MARGIN 128
// Most extra lines rendered above or below the native ones (ppu_setExtraLines).
#define PPU_MAX_EXTRA_LINES 192
#define PPU_MARGIN_TILE_VRAM (-1)
#define PPU_MARGIN_TILE_TRANSPARENT (-2)
// A background pixel in a margin.
typedef struct PpuMarginPixel {
  int layer;
  // tilemap coordinates, scroll applied, unwrapped
  int x;
  int y;
  // screen column (negative in the left margin) and line (below 1 or past the last line on an
  // extra line)
  int screenX;
  int line;
  // the tilemap word the hardware would read there
  uint16_t tilemapAddress;
} PpuMarginPixel;
// Asked once for each 8 by 8 tile a run of margin or extra-line pixels crosses. Returns the tilemap
// word for the pixel, PPU_MARGIN_TILE_VRAM to read the tilemap as the hardware
// would, or PPU_MARGIN_TILE_TRANSPARENT.
typedef int (*PpuMarginTile)(void* context, const PpuMarginPixel* pixel);

#include "snes.h"
#include "statehandler.h"

typedef struct BgLayer {
  uint16_t hScroll;
  uint16_t vScroll;
  bool tilemapWider;
  bool tilemapHigher;
  uint16_t tilemapAdr;
  uint16_t tileAdr;
  bool bigTiles;
  bool mosaicEnabled;
} BgLayer;

typedef struct Layer {
  bool mainScreenEnabled;
  bool subScreenEnabled;
  bool mainScreenWindowed;
  bool subScreenWindowed;
} Layer;

typedef struct WindowLayer {
  bool window1enabled;
  bool window2enabled;
  bool window1inversed;
  bool window2inversed;
  uint8_t maskLogic;
} WindowLayer;

struct Ppu {
  Snes* snes;
  // vram access
  uint16_t vram[0x8000];
  uint16_t vramPointer;
  bool vramIncrementOnHigh;
  uint16_t vramIncrement;
  uint8_t vramRemapMode;
  uint16_t vramReadBuffer;
  // cgram access
  uint16_t cgram[0x100];
  uint8_t cgramPointer;
  bool cgramSecondWrite;
  uint8_t cgramBuffer;
  // oam access
  uint16_t oam[0x100];
  uint8_t highOam[0x20];
  uint8_t oamAdr;
  uint8_t oamAdrWritten;
  bool oamInHigh;
  bool oamInHighWritten;
  bool oamSecondWrite;
  uint8_t oamBuffer;
  // object/sprites
  bool objPriority;
  uint16_t objTileAdr1;
  uint16_t objTileAdr2;
  uint8_t objSize;
  uint8_t objPixelBuffer[256]; // line buffers
  uint8_t objPriorityBuffer[256];
  bool timeOver;
  bool rangeOver;
  bool objInterlace;
  // background layers
  BgLayer bgLayer[4];
  uint8_t scrollPrev;
  uint8_t scrollPrev2;
  uint8_t mosaicSize;
  uint8_t mosaicStartLine;
  // layers
  Layer layer[5];
  // mode 7
  int16_t m7matrix[8]; // a, b, c, d, x, y, h, v
  uint8_t m7prev;
  bool m7largeField;
  bool m7charFill;
  bool m7xFlip;
  bool m7yFlip;
  bool m7extBg;
  // mode 7 internal
  int32_t m7startX;
  int32_t m7startY;
  // windows
  WindowLayer windowLayer[6];
  uint8_t window1left;
  uint8_t window1right;
  uint8_t window2left;
  uint8_t window2right;
  // color math
  uint8_t clipMode;
  uint8_t preventMathMode;
  bool addSubscreen;
  bool subtractColor;
  bool halfColor;
  bool mathEnabled[6];
  uint8_t fixedColorR;
  uint8_t fixedColorG;
  uint8_t fixedColorB;
  // settings
  bool forcedBlank;
  uint8_t brightness;
  uint8_t mode;
  bool bg3priority;
  bool evenFrame;
  bool pseudoHires;
  bool overscan;
  bool frameOverscan; // if we are overscanning this frame (determined at 0,225)
  bool interlace;
  bool frameInterlace; // if we are interlacing this frame (determined at start vblank)
  bool directColor;
  // latching
  uint16_t hCount;
  uint16_t vCount;
  bool hCountSecond;
  bool vCountSecond;
  bool countersLatched;
  uint8_t ppu1openBus;
  uint8_t ppu2openBus;
  // render caches, derived from the registers above
  uint32_t brightScale;
  int layerCache[4];
  uint16_t bgPixelBuf[4];
  uint8_t bgPrioBuf[4];
  bool bgWindowState[6]; // 0-3 (bg) 4 (spr) 5 (colorwind)
  // pixel buffer (xbgr)
  // times 2 for even and odd frame
  uint8_t pixelBuffer[512 * 4 * 239 * 2];
  // margins: rendered only when marginWidth > 0, never touching the native buffers above;
  // marginShift moves the view right, widening the left margin by as much as the right narrows
  int marginWidth;
  int marginShift;
  PpuMarginTile marginTile;
  void* marginContext;
  uint8_t objMarginPixelBuffer[2 * PPU_MAX_MARGIN];
  uint8_t objMarginPriorityBuffer[2 * PPU_MAX_MARGIN];
  // per line, even and odd frame: left margin then right margin, one XRGB word per pixel
  uint32_t marginBuffer[239 * 2][2 * PPU_MAX_MARGIN];
  // extra lines: extraAbove lines at screen lines extraAnchor - extraAbove .. extraAnchor - 1,
  // rendered right after line extraAnchor with its state, and extraBelow lines after line 224 with
  // its state; every background pixel asks the margin provider, no sprites are drawn
  int extraAbove;
  int extraBelow;
  int extraAnchor;
  bool onExtraLine;
  // the margin provider's last word per layer and the 8-pixel tile it is for
  int marginWord[4];
  int marginWordX[4];
  int marginWordY[4];
  // what is added to a background's scroll in the frame drawn, outside the machine's state
  int layerOffsetX[4];
  int layerOffsetY[4];
  // even and odd frame: the lines above, then those below, each left margin to right margin
  uint32_t extraBuffer[2][2 * PPU_MAX_EXTRA_LINES][256 + 2 * PPU_MAX_MARGIN];
};

Ppu* ppu_init(Snes* snes);
void ppu_free(Ppu* ppu);
void ppu_reset(Ppu* ppu);
void ppu_handleState(Ppu* ppu, StateHandler* sh);
bool ppu_checkOverscan(Ppu* ppu);
void ppu_handleVblank(Ppu* ppu);
void ppu_handleFrameStart(Ppu* ppu);
void ppu_runLine(Ppu* ppu, int line);
uint8_t ppu_read(Ppu* ppu, uint8_t adr);
void ppu_write(Ppu* ppu, uint8_t adr, uint8_t val);
void ppu_latchHV(Ppu* ppu);
void ppu_putPixels(Ppu* ppu, uint8_t* pixels);
// width 0 turns the margins off; provider may be NULL to read the tilemap as the hardware would
void ppu_setMargins(Ppu* ppu, int width, PpuMarginTile provider, void* context);
// -width to width: the left margin is width + shift columns, the right width - shift
void ppu_setMarginShift(Ppu* ppu, int shift);
// Moves what background `layer` (0 to 3) shows by x and y pixels, as a larger scroll would. Where that brings in
// what the native view of the layer does not hold, the margin provider is asked, on the native columns and lines
// too. 0, 0 draws as the hardware does. Mode 7 ignores it.
void ppu_setLayerOffset(Ppu* ppu, int layer, int x, int y);
// writes (256 + 2 * width) * 2 XRGB words per line, 480 lines, laid out like ppu_putPixels
void ppu_putWidePixels(Ppu* ppu, uint8_t* pixels);
// above and below 0 to PPU_MAX_EXTRA_LINES, anchor 0 to 223 (a 0-based screen line); 0 lines turn
// them off. The native lines are untouched.
void ppu_setExtraLines(Ppu* ppu, int above, int below, int anchor);
// writes the lines above, then those below, each as two rows of (256 + 2 * width) * 2 XRGB words
// laid out like ppu_putWidePixels' rows
void ppu_putExtraLines(Ppu* ppu, uint8_t* pixels);

#endif
