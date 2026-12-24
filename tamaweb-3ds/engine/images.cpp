#include "core.h"
#include <cstdio>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_STDIO
#define STBI_NO_THREAD_LOCALS
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include "../vendor/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#define STBI_WRITE_NO_STDIO
#include "../vendor/stb/stb_image_write.h"
#pragma GCC diagnostic pop
struct PEnt { string name; u16 nw, nh, w, h; u8 type, opaque; u16 pal; u32 off, csz; };
static vector<PEnt> pack; static std::unordered_map<string, int> pidx; static FILE* pf; static std::unordered_map<string, std::weak_ptr<ImageRes>> live; static std::unordered_map<string, ImageRef> keep; static vector<ImageRes*> decoded; static size_t limit_ = 24 << 20, used = 0; static u32 tick = 0;
static std::unordered_map<string, ImageRef> regd;
bool imagesInit(const char* p) { pf = fopen(p, "rb"); if (!pf) return false; u32 h[3]; if (fread(h, 4, 3, pf) != 3 || h[0] != 0x4b505754) return false; vector<u8> t(h[2]); if (fread(t.data(), 1, t.size(), pf) != t.size()) return false; const u8* q = t.data(); auto r16 = [&]() { u16 v; memcpy(&v, q, 2); q += 2; return v; }; auto r32 = [&]() { u32 v; memcpy(&v, q, 4); q += 4; return v; }; pack.reserve(h[1]); for (u32 i = 0; i < h[1]; i++) { PEnt e; int n = r16(); e.name.assign((const char*)q, n); q += n; e.nw = r16(); e.nh = r16(); e.w = r16(); e.h = r16(); e.type = *q++; e.opaque = *q++; e.pal = r16(); e.off = r32(); e.csz = r32(); pidx[e.name] = i; pack.push_back(e); } return true; }
void imageCacheLimit(size_t b) { limit_ = b; } size_t imageCacheUsed() { return used; }
string b64enc(const u8* d, size_t n) { static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; string o; o.reserve((n + 2) / 3 * 4); for (size_t i = 0; i < n; i += 3) { u32 v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0); o += T[v >> 18]; o += T[v >> 12 & 63]; o += i + 1 < n ? T[v >> 6 & 63] : '='; o += i + 2 < n ? T[v & 63] : '='; } return o; }
string b64dec(const string& s) { string o; o.reserve(s.size() * 3 / 4); u32 v = 0; int b = 0; for (char c : s) { int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' || c == '-' ? 62 : c == '/' || c == '_' ? 63 : -1; if (d < 0) continue; v = v << 6 | d; b += 6; if (b >= 8) { b -= 8; o += (char)(v >> b & 255); } } return o; }
static void compact(Bitmap& b) { // palettise when possible to save memory
  std::unordered_map<u32, int> m; vector<u8> ix(b.px.size()); vector<u32> pal; u32 last = 0; int li = -1; for (size_t i = 0; i < b.px.size(); i++) { u32 v = b.px[i]; if (!(v >> 24)) v = 0; if (li < 0 || v != last) { auto it = m.find(v); if (it == m.end()) { if (pal.size() == 256) return; m[v] = li = pal.size(); pal.push_back(v); } else li = it->second; last = v; } ix[i] = li; } b.idx.swap(ix); b.pal.swap(pal); vector<u32>().swap(b.px); }
static void opq(Bitmap& b) { b.opaque = true; for (u32 v : b.px) if (v >> 24 != 255) { b.opaque = false; return; } }
shared_ptr<Bitmap> decodeImage(const u8* d, size_t n) { int w, h, c; u8* p = stbi_load_from_memory(d, n, &w, &h, &c, 4); if (!p) return nullptr; auto b = std::make_shared<Bitmap>(); b->w = w; b->h = h; b->px.resize((size_t)w * h); memcpy(b->px.data(), p, (size_t)w * h * 4); stbi_image_free(p); opq(*b); compact(*b); return b; }
static shared_ptr<Bitmap> loadPack(int i) { PEnt& e = pack[i]; vector<u8> z(e.csz); fseek(pf, e.off, SEEK_SET); if (fread(z.data(), 1, e.csz, pf) != e.csz) return nullptr; auto b = std::make_shared<Bitmap>(); b->w = e.w; b->h = e.h; b->opaque = e.opaque; size_t px = (size_t)e.w * e.h; if (e.type == 0) { vector<u8> raw(e.pal * 4 + px); int r = stbi_zlib_decode_buffer((char*)raw.data(), raw.size(), (const char*)z.data(), z.size()); if (r != (int)raw.size()) return nullptr; b->pal.resize(e.pal); memcpy(b->pal.data(), raw.data(), e.pal * 4); raw.erase(raw.begin(), raw.begin() + e.pal * 4); b->idx.swap(raw); } else { b->px.resize(px); if (stbi_zlib_decode_buffer((char*)b->px.data(), px * 4, (const char*)z.data(), z.size()) != (int)px * 4) return nullptr; } return b; }
ImageRef imageGet(const string& u0) { string u = u0; if (u.compare(0, 2, "./") == 0) u = u.substr(2); if (u.empty() || u == "undefined" || u == "null") return nullptr; auto g = regd.find(u); if (g != regd.end()) return g->second; auto it = live.find(u); if (it != live.end()) if (auto s = it->second.lock()) return s; auto k = keep.find(u); if (k != keep.end()) return k->second; auto r = std::make_shared<ImageRes>(); r->key = u; auto p = pidx.find(u); if (p != pidx.end()) { r->packIndex = p->second; r->natW = pack[p->second].nw; r->natH = pack[p->second].nh; r->ok = true; keep[u] = r; return r; }
  if (u.compare(0, 5, "data:") == 0) { size_t c = u.find(','); if (c != string::npos) { string raw = u.compare(0, c, "") && u.substr(0, c).find("base64") != string::npos ? b64dec(u.substr(c + 1)) : u.substr(c + 1); r->bmp = decodeImage((const u8*)raw.data(), raw.size()); if (r->bmp) { r->ok = true; r->natW = r->bmp->w; r->natH = r->bmp->h; r->permanent = true; } } live[u] = r; return r; }
  if (u.compare(0, 5, "sdmc:") == 0) { bool ok = false; string d = plat.readFile(u, ok); if (ok) { r->bmp = decodeImage((const u8*)d.data(), d.size()); if (r->bmp) { r->ok = true; r->natW = r->bmp->w; r->natH = r->bmp->h; r->permanent = true; } } live[u] = r; return r; }
  return r; }
static void trimTo(size_t lim, ImageRes* except) { while (used > lim) { ImageRes* o = nullptr; for (auto* x : decoded) if (x != except && (!o || x->lastUse < o->lastUse)) o = x; if (!o) break; used -= o->bmp->bytes(); o->bmp = nullptr; decoded.erase(std::find(decoded.begin(), decoded.end(), o)); } }
shared_ptr<Bitmap> imagePixels(const ImageRef& r) { if (!r) return nullptr; r->lastUse = ++tick; if (r->bmp) return r->bmp; if (r->packIndex < 0) return nullptr; PEnt& e = pack[r->packIndex]; trimTo(limit_ > (size_t)e.w * e.h ? limit_ - (size_t)e.w * e.h : 0, r.get()); r->bmp = loadPack(r->packIndex); if (r->bmp) { used += r->bmp->bytes(); decoded.push_back(r.get()); } else logf("image decode failed: %s", r->key.c_str()); return r->bmp; }
ImageRef imageRegister(const string& u, shared_ptr<Bitmap> b) { auto r = std::make_shared<ImageRes>(); r->key = u; r->bmp = b; r->ok = b != nullptr; if (b) { r->natW = b->w; r->natH = b->h; } r->permanent = true; regd[u] = r; return r; }
// palette recolour. Shares the source image when nothing matches, so untouched sprites cost nothing.
ImageRef imageRecolor(const ImageRef& s, const vector<std::pair<u32, u32>>& map, const string& key) { auto g = regd.find(key); if (g != regd.end()) return g->second; auto b = imagePixels(s); if (!b) return s; auto conv = [&](u32 v) { u32 k = (v & 255) << 16 | (v & 0xff00) | (v >> 16 & 255); if (!(v >> 24)) return v; for (auto& m : map) if (m.first == k) return (v & 0xff000000) | (m.second >> 16 & 255) | (m.second & 0xff00) | (m.second & 255) << 16; return v; }; bool ch = false; if (b->isPal()) { for (u32 v : b->pal) if (conv(v) != v) { ch = true; break; } } else for (u32 v : b->px) if (conv(v) != v) { ch = true; break; } if (!ch) { regd[key] = s; return s; } auto o = std::make_shared<Bitmap>(*b); for (u32& v : o->pal) v = conv(v); for (u32& v : o->px) v = conv(v); auto r = imageRegister(key, o); r->natW = s->natW; r->natH = s->natH; return r; }
static void wcb(void* c, void* d, int n) { ((string*)c)->append((char*)d, n); }
string encodePNG(const u32* p, int w, int h) { string o; stbi_write_png_to_func(wcb, &o, w, h, 4, p, w * 4); return o; }
