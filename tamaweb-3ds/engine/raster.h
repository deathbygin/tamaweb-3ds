#pragma once
#include "core.h"
struct RRect { float x0, y0, x1, y1; float r[4][2]; bool round = false; };   // tl,tr,br,bl radii (x,y)
struct Painter { Surface* t; Mat m; RectI clip; vector<RRect> rc;            // m maps local px -> target px
  void span(int y, int x0, int x1, u32 c); void spanC(int y, int x0, const u8* cov, int n, u32 c); void spanP(int y, int x0, const u32* src, int n, const u8* cov = nullptr);
  void mask(int x, int y, int w, int h, const u8* a, int stride, u32 c);
  bool clipCov(int y, int x0, int n, u8* out);                              // rounded clip coverage; false == all inside
};
void rrRow(const RRect& r, int y, int x0, int n, u8* cov);                    // coverage of a row (0..255), x0 absolute
RRect mkRR(float x, float y, float w, float h, const float rad[4][2]); 
void fillRR(Painter& p, const RRect& r, std::function<void(int y, int x0, int n, u32* out)> shader, bool solid, u32 col);
