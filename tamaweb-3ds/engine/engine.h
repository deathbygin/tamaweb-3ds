// Host-facing API of the runtime.
#pragma once
#include "core.h"
struct EngineConfig { string data; bool bytecode = false; bool network = false; string preload; };
bool engineInit(const EngineConfig& cfg);
void engineShutdown();
bool engineWantsReload();
// Runs one frame. Returns the list of repainted page rectangles (pixels are in enginePage()).
const vector<RectI>& engineFrame(double nowMs);
Surface& enginePage();
struct LiveCanvas { Canvas2D* c; float x, y, w, h; }; vector<LiveCanvas> engineLiveCanvases();
void engineTouch(int type, float x, float y);   // 0 down 1 move 2 up
void engineKey(const char* key, bool down);
void engineScroll(float dy);
bool engineEval(const string& js, string& out);
extern JSContext* jsctx;
struct EngineStats { double js = 0, style = 0, layout = 0, paint = 0; int rects = 0, px = 0; }; extern EngineStats estats;
// Scene description for a GPU compositor: backdrop colour, scrolling pattern tile, then sprites, in paint order.
struct BackLayer { enum T { Tile, Sprite } t; string key; Mat m; float w = 0, h = 0; float tw = 0, th = 0, ox = 0, oy = 0; Element* e = nullptr; };
void engineBackdrop(vector<BackLayer>& out, Color& bg);
const int BAKE_PAD = 10;
bool engineBake(const BackLayer& l, Surface& out);   // Tile: one tile at tw x th; Sprite: element with its shadow, BAKE_PAD around it
