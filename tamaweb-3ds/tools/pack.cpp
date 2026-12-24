// Asset converter: images -> images.twp (palettised, zlib), sounds -> IMA ADPCM. Runs on the build machine.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <unordered_map>
#include <filesystem>
#include <algorithm>
#define STB_IMAGE_IMPLEMENTATION
#include "../vendor/stb/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/stb/stb_image_write.h"
#define DR_MP3_IMPLEMENTATION
#include "../vendor/stb/dr_mp3.h"
#define STB_VORBIS_HEADER_ONLY
#include "../vendor/stb/stb_vorbis.c"
namespace fs = std::filesystem; typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; using std::string; using std::vector;
struct Ent { string name; u16 nw, nh, w, h; u8 type, opaque; u16 pal; u32 off, csz; };
static void p16(string& o, u16 v) { o.append((char*)&v, 2); } static void p32(string& o, u32 v) { o.append((char*)&v, 4); }
static vector<u32> shrink(const vector<u32>& s, int w, int h, int W, int H) { vector<u32> o(W * H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { double x0 = (double)x * w / W, x1 = (double)(x + 1) * w / W, y0 = (double)y * h / H, y1 = (double)(y + 1) * h / H, c[4] = { 0,0,0,0 }, t = 0; for (int j = (int)y0; j < y1 && j < h; j++) for (int i = (int)x0; i < x1 && i < w; i++) { double k = (std::min<double>(x1, i + 1) - std::max<double>(x0, i)) * (std::min<double>(y1, j + 1) - std::max<double>(y0, j)); u32 v = s[j * w + i]; double a = v >> 24; for (int q = 0; q < 3; q++) c[q] += (v >> q * 8 & 255) * a * k; c[3] += a * k; t += k; } u32 v = 0; if (c[3] > 0) for (int q = 0; q < 3; q++) v |= (u32)std::min(255.0, c[q] / c[3] + .5) << q * 8; v |= (u32)std::min(255.0, c[3] / t + .5) << 24; o[y * W + x] = v; } return o; }
static const int IDX[16] = { -1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8 }; static int STEP[89];
static bool sound(const string& in, const string& out) { int ch = 0, rate = 0; int64_t n = 0; short* pcm = nullptr; drmp3_int16* mp = nullptr; if (in.size() > 4 && in.substr(in.size() - 4) == ".mp3") { drmp3_config c; drmp3_uint64 f; mp = drmp3_open_file_and_read_pcm_frames_s16(in.c_str(), &c, &f, nullptr); if (!mp) return false; pcm = mp; ch = c.channels; rate = c.sampleRate; n = f; } else { n = stb_vorbis_decode_filename(in.c_str(), &ch, &rate, &pcm); if (n <= 0) return false; }
  FILE* f = fopen(out.c_str(), "wb"); if (!f) return false; u32 hd[4] = { 0x4e535754, (u32)rate, (u32)ch, (u32)n }; fwrite(hd, 4, 4, f); int idx[2] = { 0,0 }; const int B = 1024; for (int64_t b = 0; b < n; b += B) for (int k = 0; k < ch; k++) { int pr = pcm[b * ch + k]; u8 blk[4 + B / 2] = { 0 }; blk[0] = pr & 255; blk[1] = pr >> 8 & 255; blk[2] = idx[k]; for (int i = 0; i < B; i++) { int s = b + i < n ? pcm[(b + i) * ch + k] : 0; int st = STEP[idx[k]], d = s - pr, c = 0; if (d < 0) { c = 8; d = -d; } int df = st >> 3; if (d >= st) { c |= 4; d -= st; df += st; } if (d >= st >> 1) { c |= 2; d -= st >> 1; df += st >> 1; } if (d >= st >> 2) { c |= 1; df += st >> 2; } pr += c & 8 ? -df : df; pr = std::max(-32768, std::min(32767, pr)); idx[k] = std::max(0, std::min(88, idx[k] + IDX[c])); blk[4 + i / 2] |= c << (i & 1 ? 4 : 0); } fwrite(blk, 1, sizeof blk, f); }
  fclose(f); printf("  %-52s %5d Hz %d ch %6.1f s\n", in.c_str(), rate, ch, (double)n / rate); if (mp) drmp3_free(mp, nullptr); else free(pcm); return true; }
// Windows refuses paths over 260 characters unless they are absolute and prefixed.
static string longp(string p) {
#ifdef _WIN32
  p = "\\\\?\\" + fs::absolute(p).lexically_normal().make_preferred().string(); while (p.back() == '\\') p.pop_back();
#endif
  return p; }
static string at(const string& r, string f) {
#ifdef _WIN32
  for (auto& c : f) if (c == '/') c = '\\'; return r + "\\" + f;
#else
  return r + "/" + f;
#endif
}
int main(int ac, char** av) { if (ac < 3) return 1; string root = longp(av[1]), out = longp(av[2]); double s = 7; { static const int T[89] = { 7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767 }; memcpy(STEP, T, sizeof T); } (void)s;
  vector<string> files; for (auto& e : fs::recursive_directory_iterator(at(root, "resources"))) if (!e.is_directory()) { string q = e.path().string().substr(root.size() + 1); for (auto& c : q) if (c == '\\') c = '/'; files.push_back(q); } files.push_back("android-icon-36x36.png"); files.push_back("android-icon-48x48.png"); std::sort(files.begin(), files.end()); vector<Ent> es; string blob; size_t rawb = 0; int npal = 0, nsnd = 0;
  for (auto& f : files) { string ext = fs::path(f).extension().string(); if (ext == ".ogg" || ext == ".mp3") { string o = at(out, f + ".snd"); fs::create_directories(fs::path(o).parent_path()); if (!sound(at(root, f), o)) { fprintf(stderr, "sound failed %s\n", f.c_str()); return 1; } nsnd++; continue; } if (ext != ".png" && ext != ".jpg") continue; int w, h, c; u8* p = stbi_load(at(root, f).c_str(), &w, &h, &c, 4); if (!p) { fprintf(stderr, "image failed %s: %s\n", f.c_str(), stbi_failure_reason()); return 1; } vector<u32> px((u32*)p, (u32*)p + (size_t)w * h); stbi_image_free(p); Ent e; e.name = f; e.nw = w; e.nh = h; int cap = f.find("ui/shell_background") != string::npos ? 640 : f.find("ui/logo_") != string::npos ? 496 : 0; if (cap && std::max(w, h) > cap) { int W = w >= h ? cap : w * cap / h, H = w >= h ? h * cap / w : cap; px = shrink(px, w, h, W, H); w = W; h = H; } e.w = w; e.h = h; e.opaque = 1; for (auto& v : px) { if (!(v >> 24)) v = 0; if (v >> 24 != 255) e.opaque = 0; }
    std::unordered_map<u32, int> m; vector<u32> pal; vector<u8> ix(px.size()); bool ok = true; for (size_t i = 0; i < px.size() && ok; i++) { auto it = m.find(px[i]); int k; if (it == m.end()) { if (pal.size() == 256) { ok = false; break; } k = pal.size(); m[px[i]] = k; pal.push_back(px[i]); } else k = it->second; ix[i] = k; } string raw; if (ok) { e.type = 0; e.pal = pal.size(); raw.assign((char*)pal.data(), pal.size() * 4); raw.append((char*)ix.data(), ix.size()); npal++; } else { e.type = 1; e.pal = 0; raw.assign((char*)px.data(), px.size() * 4); } rawb += raw.size(); int cs; u8* z = stbi_zlib_compress((u8*)raw.data(), raw.size(), &cs, 16); e.off = blob.size(); e.csz = cs; blob.append((char*)z, cs); free(z); es.push_back(e); }
  string t; size_t ts = 0; for (auto& e : es) ts += 2 + e.name.size() + 8 + 2 + 2 + 8; for (auto& e : es) { p16(t, e.name.size()); t += e.name; p16(t, e.nw); p16(t, e.nh); p16(t, e.w); p16(t, e.h); t += (char)e.type; t += (char)e.opaque; p16(t, e.pal); p32(t, e.off + 12 + ts); p32(t, e.csz); } if (t.size() != ts) { fprintf(stderr, "table size\n"); return 1; } FILE* f = fopen(at(out, "images.twp").c_str(), "wb"); u32 h[3] = { 0x4b505754, (u32)es.size(), (u32)ts }; fwrite(h, 4, 3, f); fwrite(t.data(), 1, t.size(), f); fwrite(blob.data(), 1, blob.size(), f); fclose(f); printf("%zu images (%d paletted), %.1f MB packed, %.1f MB raw; %d sounds\n", es.size(), npal, blob.size() / 1e6, rawb / 1e6, nsnd); return 0; }
