#include "core.h"
#include "raster.h"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../vendor/stb/stb_truetype.h"
#pragma GCC diagnostic pop
struct FontFace { string data; stbtt_fontinfo f; bool ok = false; float asc = 0, desc = 0, gap = 0, upm = 1000; std::unordered_map<u32, int> gid; std::unordered_map<int, float> adv; };
enum { F_PIXEL, F_OLD, F_FA, F_SANS, F_N }; static FontFace face[F_N];
static bool load(FontFace& f, const string& p) { bool ok = false; f.data = plat.readFile(p, ok); if (!ok) { logf("font missing %s", p.c_str()); return false; } if (!stbtt_InitFont(&f.f, (const u8*)f.data.data(), 0)) { logf("font bad %s", p.c_str()); return false; } int a, d, g; stbtt_GetFontVMetrics(&f.f, &a, &d, &g); f.upm = 1.f / stbtt_ScaleForMappingEmToPixels(&f.f, 1); f.asc = a / f.upm; f.desc = -d / f.upm; f.gap = g / f.upm; f.ok = true; return true; }
bool fontsInit(const string& d) { bool r = load(face[F_PIXEL], d + "pixel.otf"); load(face[F_OLD], d + "pixelold.ttf"); load(face[F_FA], d + "fa.otf"); load(face[F_SANS], d + "sans.ttf"); return r; }
static int gidOf(FontFace& f, u32 cp) { if (!f.ok) return 0; auto it = f.gid.find(cp); if (it != f.gid.end()) return it->second; return f.gid[cp] = stbtt_FindGlyphIndex(&f.f, cp); }
static int pick(const Style& s, u32 cp, int& g) { if (s.font == 1) { g = gidOf(face[F_FA], cp); if (g) return F_FA; } if (cp == 0x221e) { g = gidOf(face[F_OLD], cp); if (g) return F_OLD; } if (s.font != 2) { g = gidOf(face[F_PIXEL], cp); if (g) return F_PIXEL; } g = gidOf(face[F_SANS], cp); if (g) return F_SANS; g = gidOf(face[F_PIXEL], cp); if (g) return F_PIXEL; return -1; }
static FontFace& prim(const Style& s) { return face[s.font == 1 ? F_FA : s.font == 2 ? F_SANS : F_PIXEL]; }
FM fontMetrics(const Style& s) { FontFace& f = prim(s); return { roundf(f.asc * s.fontSize), roundf(f.desc * s.fontSize), f.gap * s.fontSize }; }
static float advOf(int fi, int g) { FontFace& f = face[fi]; auto it = f.adv.find(g); if (it != f.adv.end()) return it->second; int a, l; stbtt_GetGlyphHMetrics(&f.f, g, &a, &l); return f.adv[g] = a / f.upm; }
float glyphAdvance(const Style& s, u32 cp) { if (cp == 0x200b || cp == 0xfe0f || cp == 0x200d) return 0; int g; int f = pick(s, cp == 0xa0 ? ' ' : cp, g); float w = f < 0 ? s.fontSize * .6f : advOf(f, g) * s.fontSize; if (cp == ' ' || cp == 0xa0) w += s.wordSp; return w + s.letterSp; }
float textWidth(const Style& s, const char* t, int n) { float w = 0; const char* e = t + n; while (t < e) w += glyphAdvance(s, utf8next(t, e)); return w; }
struct Glyph { int w = 0, h = 0, ox = 0, oy = 0; vector<u8> a; };
static std::unordered_map<uint64_t, Glyph> cache; static size_t cbytes = 0;
static const Glyph& glyph(int fi, int g, float size, bool bold, bool ital) { uint64_t k = (uint64_t)g | (uint64_t)fi << 17 | (uint64_t)(int)lroundf(size * 4) << 20 | (uint64_t)bold << 40 | (uint64_t)ital << 41; auto it = cache.find(k); if (it != cache.end()) return it->second; if (cbytes > 700000) { cache.clear(); cbytes = 0; }
  Glyph o; FontFace& f = face[fi]; float sc = size / f.upm; stbtt_vertex* v = nullptr; int n = stbtt_GetGlyphShape(&f.f, g, &v);
  if (n > 0) { if (ital) for (int i = 0; i < n; i++) { v[i].x += (short)(v[i].y * .2f); v[i].cx += (short)(v[i].cy * .2f); v[i].cx1 += (short)(v[i].cy1 * .2f); }
    float x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9; auto mm = [&](float x, float y) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }; for (int i = 0; i < n; i++) { mm(v[i].x, v[i].y); if (v[i].type >= STBTT_vcurve) mm(v[i].cx, v[i].cy); if (v[i].type == STBTT_vcubic) mm(v[i].cx1, v[i].cy1); }
    int ix0 = (int)floorf(x0 * sc), iy0 = (int)floorf(-y1 * sc), ix1 = (int)ceilf(x1 * sc), iy1 = (int)ceilf(-y0 * sc); o.w = ix1 - ix0; o.h = iy1 - iy0; o.ox = ix0; o.oy = iy0;
    if (o.w > 0 && o.h > 0 && o.w < 400 && o.h < 400) { o.a.assign(o.w * o.h, 0); stbtt__bitmap b; b.w = o.w; b.h = o.h; b.stride = o.w; b.pixels = o.a.data(); stbtt_Rasterize(&b, .3f, v, n, sc, sc, 0, 0, ix0, iy0, 1, nullptr);
      if (bold) { float ex = size / 24 ; if (ex < .55f) ex = .55f; int wi = (int)ceilf(ex); int nw = o.w + wi; vector<u8> r(nw * o.h, 0); for (int y = 0; y < o.h; y++) for (int x = 0; x < nw; x++) { float m = 0; for (int d = 0; d <= wi; d++) { int sx = x - d; if (sx < 0 || sx >= o.w) continue; float cov = d <= (int)ex ? 1 : ex - (int)ex; m = std::max(m, o.a[y * o.w + sx] * cov); if (d == wi && cov < 1) { float s0 = sx + 1 < o.w ? o.a[y * o.w + sx + 1] : 0; m = std::max(m, std::min(255.f, s0 + o.a[y * o.w + sx] * cov)); } } r[y * nw + x] = (u8)m; } o.w = nw; o.a.swap(r); } } else o.w = o.h = 0; stbtt_FreeShape(&f.f, v); }
  cbytes += o.a.size() + 64; return cache[k] = o; }
void drawText(Painter& p, const Style& s, float x, float y, const char* t, int n, Color c) { if (!c.a) return; const char* e = t + n; float ts = s.fontSize * p.m.a; bool scaled = fabsf(p.m.a - 1) > 1e-3f || fabsf(p.m.d - 1) > 1e-3f; float ky = p.m.a != 0 ? p.m.d / p.m.a : 1; (void)ky; u32 col = premul(c);
  while (t < e) { u32 cp = utf8next(t, e); float ad = glyphAdvance(s, cp); if (cp == ' ' || cp == 0xa0 || ad == 0) { x += ad; continue; } int g; int f = pick(s, cp, g); if (f >= 0 && ts > 1) { const Glyph& G = glyph(f, g, scaled ? fabsf(ts) : s.fontSize, s.bold && f != F_FA, s.italic && f != F_FA); if (G.w) { float px, py; p.m.pt(x, y, px, py); p.mask((int)lroundf(px) + G.ox, (int)lroundf(py) + G.oy, G.w, G.h, G.a.data(), G.w, col); } } x += ad; } }
string applyTransform(const Style& s, const string& t) { if (!s.textTransform) return t; string o; o.reserve(t.size()); const char* p = t.data(), *e = p + t.size(); bool st = true; while (p < e) { u32 c = utf8next(p, e); bool lo = (c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7), up = (c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7); if (s.textTransform == 1) { if (c == 0xdf) { o += "SS"; continue; } if (lo) c -= 32; else if (c == 0x131) c = 'I'; } else if (s.textTransform == 2) { if (up) c += 32; } else if (st && lo) c -= 32; st = c == ' ' || c == '\n'; utf8put(o, c); } return o; }
