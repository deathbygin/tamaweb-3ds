// Puts a 400x480 screenshot (top screen above, touch screen below) in a photo of a New 3DS XL and makes the white
// background around the console transparent. usage: frame template.png shot.png out.png
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb/stb_image.h"
#include "../vendor/stb/stb_image_write.h"
#include <vector>
#include <cmath>
#include <cstdio>
#include <algorithm>
using namespace std;
int main(int c, char** v) {
  int W, H, n, sw, sh; if (c < 4) return 1; auto* p = stbi_load(v[1], &W, &H, &n, 4); auto* s = stbi_load(v[2], &sw, &sh, &n, 4); if (!p || !s || sw != 400 || sh != 480) { puts("bad input"); return 1; }
  auto low = [&](int x, int y) { auto* q = p + (y * W + x) * 4; return min({ q[0], q[1], q[2] }); };
  auto dark = [&](int x, int y) { return low(x, y) < 70; };
  // Screen rectangles: walk out from a plain white spot (clear of the logo) in each screen to the black rim.
  struct R { int a, b, c, d; }; auto find = [&](int x, int y) { R r{ x, y, x, y }; while (!dark(r.a - 1, y)) r.a--; while (!dark(r.c, y)) r.c++; while (!dark(x, r.b - 1)) r.b--; while (!dark(x, r.d)) r.d++; return r; };
  R t = find(W / 4, H * 16 / 100), b = find(W / 2, H * 60 / 100); printf("top %d,%d-%d,%d bottom %d,%d-%d,%d\n", t.a, t.b, t.c, t.d, b.a, b.b, b.c, b.d);
  // Background: everything nearly white that is connected to the border.
  vector<char> out(W * H); vector<int> st; auto add = [&](int x, int y) { if (x < 0 || y < 0 || x >= W || y >= H || out[y * W + x] || low(x, y) < 244) return; out[y * W + x] = 1; st.push_back(y * W + x); };
  for (int x = 0; x < W; x++) add(x, 0), add(x, H - 1); for (int y = 0; y < H; y++) add(0, y), add(W - 1, y);
  while (!st.empty()) { int i = st.back(), x = i % W, y = i / W; st.pop_back(); add(x + 1, y); add(x - 1, y); add(x, y + 1); add(x, y - 1); }
  // Edge pixels mix the console with white: take the colour from further in and solve for the coverage.
  vector<float> px(W * H * 4); const int E = 3;
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float* o = &px[(y * W + x) * 4]; if (out[y * W + x]) continue; auto* q = p + (y * W + x) * 4; float a = 1, f[3] = { (float)q[0], (float)q[1], (float)q[2] }; int near = 99, dx = 0, dy = 0;
    for (int j = -E; j <= E; j++) for (int i = -E; i <= E; i++) { int X = x + i, Y = y + j; if (X < 0 || Y < 0 || X >= W || Y >= H || !out[Y * W + X]) continue; dx -= i; dy -= j; near = min(near, i * i + j * j); }
    if (near <= 5) { float l = hypotf(dx, dy); if (l > 0) { int X = min(W - 1, max(0, (int)lroundf(x + dx / l * 4))), Y = min(H - 1, max(0, (int)lroundf(y + dy / l * 4))); if (!out[Y * W + X]) { auto* k = p + (Y * W + X) * 4; float num = 0, den = 0; for (int i = 0; i < 3; i++) { num += (255.f - q[i]) * (255 - k[i]); den += (255.f - k[i]) * (255 - k[i]); } if (den > 3000) { a = min(1.f, max(0.f, num / den)); if (a < .97f) for (int i = 0; i < 3; i++) f[i] = k[i]; else a = 1; } } } }
    for (int i = 0; i < 3; i++) o[i] = f[i] * a; o[3] = a * 255; }
  int x0 = W, y0 = H, x1 = 0, y1 = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (px[(y * W + x) * 4 + 3] > 8) x0 = min(x0, x), x1 = max(x1, x + 1), y0 = min(y0, y), y1 = max(y1, y + 1);
  float k = 800.f / (t.c - t.a); const int M = 8; int OW = ceilf((x1 - x0) * k) + 2 * M, OH = ceilf((y1 - y0) * k) + 2 * M; vector<unsigned char> O(OW * OH * 4);
  for (int y = 0; y < OH; y++) for (int x = 0; x < OW; x++) { float X = (x - M + .5f) / k + x0 - .5f, Y = (y - M + .5f) / k + y0 - .5f, r[4] = {}; int ix = floorf(X), iy = floorf(Y); for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { int a = ix + i, b = iy + j; if (a < 0 || b < 0 || a >= W || b >= H) continue; float w = (i ? X - ix : 1 - X + ix) * (j ? Y - iy : 1 - Y + iy); for (int m = 0; m < 4; m++) r[m] += w * px[(b * W + a) * 4 + m]; }
    auto* o = &O[(y * OW + x) * 4]; if (r[3] > .5f) { for (int m = 0; m < 3; m++) o[m] = min(255.f, r[m] * 255 / r[3] + .5f); o[3] = min(255.f, r[3] + .5f); } }
  auto put = [&](R r, int sx, int sy, int w, int h) { float cx = ((r.a + r.c) / 2.f - x0) * k + M, cy = ((r.b + r.d) / 2.f - y0) * k + M; int L = lroundf(cx - w), T = lroundf(cy - h);
    int fw = ceilf((r.c - r.a) * k / 2) + 2, fh = ceilf((r.d - r.b) * k / 2) + 2; for (int y = cy - fh; y < cy + fh; y++) for (int x = cx - fw; x < cx + fw; x++) { auto* o = &O[(y * OW + x) * 4]; o[0] = o[1] = o[2] = 0; o[3] = 255; } // black rim under the picture
    for (int y = 0; y < 2 * h; y++) for (int x = 0; x < 2 * w; x++) { auto* q = s + ((sy + y / 2) * 400 + sx + x / 2) * 4; auto* o = &O[((T + y) * OW + L + x) * 4]; o[0] = q[0]; o[1] = q[1]; o[2] = q[2]; o[3] = 255; } printf("screen at %d,%d size %dx%d (hole %.1fx%.1f)\n", L, T, 2 * w, 2 * h, (r.c - r.a) * k, (r.d - r.b) * k); };
  put(t, 0, 0, 400, 240); put(b, 40, 240, 320, 240); printf("%dx%d\n", OW, OH); return !stbi_write_png(v[3], OW, OH, 4, O.data(), OW * 4); }
