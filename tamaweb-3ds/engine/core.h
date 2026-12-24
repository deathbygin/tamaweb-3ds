// Tamaweb 3DS - miniature web runtime: shared types.
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <map>
#include <algorithm>
#include <functional>
extern "C" {
#include "../vendor/quickjs/quickjs.h"
}
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t s32; typedef int16_t s16;
using std::string; using std::vector; using std::shared_ptr;

// ---------- atoms ----------
typedef u32 Atom;                       // 0 == empty
Atom atom(const char* s, size_t n);
inline Atom atom(const string& s) { return atom(s.data(), s.size()); }
inline Atom atom(const char* s) { return atom(s, strlen(s)); }
const string& atomStr(Atom a);

// ---------- basic values ----------
struct Color { u8 r = 0, g = 0, b = 0, a = 0;
  bool operator==(const Color& o) const { return r == o.r && g == o.g && b == o.b && a == o.a; }
  bool operator!=(const Color& o) const { return !(*this == o); } };
enum LenKind : u8 { L_AUTO, L_LEN, L_NONE, L_FIT, L_STRETCH };
struct Len { float px = 0, pct = 0; LenKind k = L_AUTO;
  static Len P(float p) { Len l; l.px = p; l.k = L_LEN; return l; }
  static Len Pc(float p) { Len l; l.pct = p; l.k = L_LEN; return l; }
  bool isAuto() const { return k != L_LEN; }
  // base<0 == indefinite
  float get(float base) const { return px + (pct ? pct * base / 100.f : 0); }
  bool definite(float base) const { return k == L_LEN && (pct == 0 || base >= 0); }
  bool operator==(const Len& o) const { return px == o.px && pct == o.pct && k == o.k; }
  bool operator!=(const Len& o) const { return !(*this == o); } };
struct RectF { float x = 0, y = 0, w = 0, h = 0; };
struct RectI { int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  bool empty() const { return x1 <= x0 || y1 <= y0; }
  RectI isect(const RectI& o) const { return { std::max(x0, o.x0), std::max(y0, o.y0), std::min(x1, o.x1), std::min(y1, o.y1) }; }
  RectI uni(const RectI& o) const { if (empty()) return o; if (o.empty()) return *this;
    return { std::min(x0, o.x0), std::min(y0, o.y0), std::max(x1, o.x1), std::max(y1, o.y1) }; }
  bool contains(const RectI& o) const { return x0 <= o.x0 && y0 <= o.y0 && x1 >= o.x1 && y1 >= o.y1; }
  int area() const { return empty() ? 0 : (x1 - x0) * (y1 - y0); } };
struct Mat { float a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;   // x'=a*x+c*y+e  y'=b*x+d*y+f
  Mat mul(const Mat& m) const { return { a * m.a + c * m.b, b * m.a + d * m.b, a * m.c + c * m.d, b * m.c + d * m.d, a * m.e + c * m.f + e, b * m.e + d * m.f + f }; }
  void pt(float x, float y, float& ox, float& oy) const { ox = a * x + c * y + e; oy = b * x + d * y + f; }
  float det() const { return a * d - b * c; }
  Mat inv() const { float D = det(); if (fabsf(D) < 1e-9f) return Mat{ 0,0,0,0,0,0 }; D = 1 / D;
    return { d * D, -b * D, -c * D, a * D, (c * f - d * e) * D, (b * e - a * f) * D }; }
  bool axisAligned() const { return fabsf(b) < 1e-4f && fabsf(c) < 1e-4f; }
  bool identity() const { return axisAligned() && fabsf(a - 1) < 1e-4f && fabsf(d - 1) < 1e-4f && fabsf(e) < 1e-3f && fabsf(f) < 1e-3f; } };
RectI mapRect(const Mat& m, const RectF& r);

// ---------- images ----------
// Pixels: either 8-bit palettised or RGBA8888 (non-premultiplied, byte order R,G,B,A)
struct Bitmap { int w = 0, h = 0;                 // stored size
  vector<u8> idx; vector<u32> pal; vector<u32> px; bool opaque = false;
  bool isPal() const { return !idx.empty(); }
  u32 at(int x, int y) const { return isPal() ? pal[idx[y * w + x]] : px[y * w + x]; }
  size_t bytes() const { return idx.size() + pal.size() * 4 + px.size() * 4; } };
struct ImageRes { string key; int natW = 0, natH = 0; bool ok = false;
  int packIndex = -1;                    // >=0 : reloadable from the asset pack
  shared_ptr<Bitmap> bmp; u32 lastUse = 0;
  bool permanent = false; };
typedef shared_ptr<ImageRes> ImageRef;
bool imagesInit(const char* packPath);
ImageRef imageGet(const string& url);           // pack path, data: url, blob:/tw: registered url
shared_ptr<Bitmap> imagePixels(const ImageRef& r);
ImageRef imageRegister(const string& url, shared_ptr<Bitmap> b);
ImageRef imageRecolor(const ImageRef& src, const vector<std::pair<u32, u32>>& map, const string& key);
shared_ptr<Bitmap> decodeImage(const u8* data, size_t n);
void imageCacheLimit(size_t bytes); size_t imageCacheUsed();
string encodePNG(const u32* rgba, int w, int h);
string b64enc(const u8* d, size_t n); string b64dec(const string& s);

// ---------- surfaces ----------
struct Surface { int w = 0, h = 0; int ox = 0, oy = 0; vector<u32> own; u32* p = nullptr; // premultiplied RGBA
  void alloc(int W, int H) { w = W; h = H; own.assign((size_t)W * H, 0); p = own.data(); }
  u32* row(int y) { return p + (size_t)y * w; } };
inline u32 mk(u8 r, u8 g, u8 b, u8 a) { return r | (g << 8) | (b << 16) | ((u32)a << 24); }
inline u32 premul(Color c) { u32 a = c.a; auto m = [a](u32 v) { return (v * a + 127) / 255; }; return mk(m(c.r), m(c.g), m(c.b), a); }
inline u32 mulA(u32 p, u32 a) { // a 0..256
  u32 rb = ((p & 0xff00ff) * a >> 8) & 0xff00ff, ag = (((p >> 8) & 0xff00ff) * a) & 0xff00ff00; return rb | ag; }
inline u32 over(u32 d, u32 s) { u32 sa = s >> 24; if (sa == 255) return s; if (!s) return d; return s + mulA(d, 256 - sa - (sa >> 7)); }

struct FilterOp { enum T : u8 { Blur, Bright, Contrast, Gray, Hue, Invert, Opacity, Saturate, Sepia, Shadow } t; float v = 0, x = 0, y = 0; Color c; };
typedef vector<FilterOp> FilterList;
void applyFilters(Surface& s, const FilterList& f);     // premultiplied in/out
bool parseFilter(const string& v, FilterList& out, Color cur, float em);

// ---------- style ----------
#define PROPS(X) \
 X(all,"all") X(display,"display") X(position,"position") X(overflow_x,"overflow-x") X(overflow_y,"overflow-y") X(box_sizing,"box-sizing") \
 X(flex_direction,"flex-direction") X(flex_wrap,"flex-wrap") X(justify_content,"justify-content") X(align_items,"align-items") X(align_self,"align-self") X(align_content,"align-content") \
 X(flex_grow,"flex-grow") X(flex_shrink,"flex-shrink") X(flex_basis,"flex-basis") X(order,"order") X(row_gap,"row-gap") X(column_gap,"column-gap") \
 X(width,"width") X(height,"height") X(min_width,"min-width") X(min_height,"min-height") X(max_width,"max-width") X(max_height,"max-height") X(aspect_ratio,"aspect-ratio") \
 X(margin_top,"margin-top") X(margin_right,"margin-right") X(margin_bottom,"margin-bottom") X(margin_left,"margin-left") \
 X(padding_top,"padding-top") X(padding_right,"padding-right") X(padding_bottom,"padding-bottom") X(padding_left,"padding-left") \
 X(top,"top") X(right,"right") X(bottom,"bottom") X(left,"left") X(z_index,"z-index") \
 X(border_top_width,"border-top-width") X(border_right_width,"border-right-width") X(border_bottom_width,"border-bottom-width") X(border_left_width,"border-left-width") \
 X(border_top_color,"border-top-color") X(border_right_color,"border-right-color") X(border_bottom_color,"border-bottom-color") X(border_left_color,"border-left-color") \
 X(border_top_style,"border-top-style") X(border_right_style,"border-right-style") X(border_bottom_style,"border-bottom-style") X(border_left_style,"border-left-style") \
 X(radius_tl,"border-top-left-radius") X(radius_tr,"border-top-right-radius") X(radius_br,"border-bottom-right-radius") X(radius_bl,"border-bottom-left-radius") \
 X(outline_width,"outline-width") X(outline_style,"outline-style") X(outline_color,"outline-color") X(outline_offset,"outline-offset") \
 X(background_color,"background-color") X(background_image,"background-image") X(background_position,"background-position") X(background_size,"background-size") X(background_repeat,"background-repeat") \
 X(color,"color") X(font_size,"font-size") X(font_family,"font-family") X(font_weight,"font-weight") X(font_style,"font-style") X(line_height,"line-height") X(letter_spacing,"letter-spacing") X(word_spacing,"word-spacing") \
 X(text_align,"text-align") X(text_transform,"text-transform") X(text_decoration,"text-decoration") X(text_overflow,"text-overflow") X(white_space,"white-space") X(text_shadow,"text-shadow") X(vertical_align,"vertical-align") \
 X(box_shadow,"box-shadow") X(opacity,"opacity") X(visibility,"visibility") X(pointer_events,"pointer-events") \
 X(transform,"transform") X(scale,"scale") X(translate,"translate") X(rotate,"rotate") X(transform_origin,"transform-origin") X(filter,"filter") X(backdrop_filter,"backdrop-filter") X(mask,"mask") X(will_change,"will-change") \
 X(object_fit,"object-fit") X(object_position,"object-position") X(image_rendering,"image-rendering") X(content,"content") X(list_style,"list-style") X(grid_template_columns,"grid-template-columns") \
 X(animation_name,"animation-name") X(animation_duration,"animation-duration") X(animation_delay,"animation-delay") X(animation_iteration_count,"animation-iteration-count") X(animation_direction,"animation-direction") X(animation_fill_mode,"animation-fill-mode") X(animation_timing_function,"animation-timing-function") X(animation_play_state,"animation-play-state") \
 X(transition,"transition") X(transition_duration,"transition-duration") X(transition_timing_function,"transition-timing-function") X(transition_property,"transition-property") X(transition_delay,"transition-delay") \
 X(background,"background") X(border,"border") X(border_top,"border-top") X(border_right,"border-right") X(border_bottom,"border-bottom") X(border_left,"border-left") X(border_width,"border-width") X(border_color,"border-color") X(border_style,"border-style") X(border_radius,"border-radius") \
 X(outline,"outline") X(margin,"margin") X(padding,"padding") X(flex,"flex") X(gap,"gap") X(animation,"animation") X(overflow,"overflow") X(font,"font") X(inset,"inset") X(tw_cache,"-tw-cache") X(tw_gpu,"-tw-gpu")
enum Prop : u16 {
#define X(a,b) P_##a,
  PROPS(X)
#undef X
  P_COUNT, P_CUSTOM, P_UNKNOWN };
extern const char* const kPropNames[];
Prop propByName(const string& name);

enum Display : u8 { D_INLINE, D_BLOCK, D_NONE, D_INLINE_BLOCK, D_FLEX, D_INLINE_FLEX, D_GRID, D_CONTENTS, D_LIST_ITEM };
enum Position : u8 { POS_STATIC, POS_RELATIVE, POS_ABSOLUTE, POS_FIXED, POS_STICKY };
enum Overflow : u8 { OV_VISIBLE, OV_HIDDEN, OV_AUTO };
enum Align : u8 { A_NORMAL, A_START, A_END, A_CENTER, A_BETWEEN, A_AROUND, A_EVENLY, A_STRETCH, A_BASELINE, A_AUTO };
enum BStyle : u8 { BS_NONE, BS_SOLID, BS_DASHED, BS_DOTTED };
enum WS : u8 { WS_NORMAL, WS_NOWRAP, WS_PRE, WS_PREWRAP };
struct GStop { Color c; Len p; bool has = false; bool cur = false; };
struct BgImage { enum T : u8 { Linear, Radial, Url } t = Linear; bool repeating = false; float angle = 180; vector<GStop> stops; string url; };
struct Shadow { float x = 0, y = 0, blur = 0, spread = 0; Color c; bool inset = false; };
struct TFn { enum T : u8 { Translate, Scale, Rotate, RotX, RotY, Matrix } t; Len x, y; float a = 0, b = 0; Mat m; };
typedef vector<TFn> TList;
struct Timing { float x1 = .25f, y1 = .1f, x2 = .25f, y2 = 1; bool linear = false; float ev(float t) const; };
struct AnimSpec { Atom name = 0; float dur = 0, delay = 0, iter = 1; bool alternate = false, reverse = false, fwd = false, back = false, paused = false; Timing tf; };
struct TransSpec { int prop = -1; float dur = 0, delay = 0; Timing tf; };   // prop -1 == all
typedef std::map<Atom, string> VarMap;

struct Style {
  // inherited
  Color color{ 0,0,0,255 }; float fontSize = 16, lineHeight = -1, letterSp = 0, wordSp = 0;    // lineHeight<0: normal
  u8 font = 0; bool bold = false, italic = false; u8 textAlign = A_START, textTransform = 0; WS ws = WS_NORMAL; bool visible = true, pointer = true, listNone = false;
  bool wkCenter = false, pixelated = false;
  shared_ptr<vector<Shadow>> textShadow; shared_ptr<VarMap> vars;
  // non-inherited
  Display display = D_INLINE; Position position = POS_STATIC; Overflow ox = OV_VISIBLE, oy = OV_VISIBLE; bool borderBox = false;
  bool column = false, revDir = false, wrap = false; Align justify = A_NORMAL, alignItems = A_NORMAL, alignSelf = A_AUTO, alignContent = A_NORMAL;
  float grow = 0, shrink = 1; Len basis; Len rowGap = Len::P(0), colGap = Len::P(0);
  Len width, height, minW, minH, maxW, maxH; float aspect = 0;
  Len margin[4] = { Len::P(0), Len::P(0), Len::P(0), Len::P(0) }, padding[4] = { Len::P(0), Len::P(0), Len::P(0), Len::P(0) }, inset[4];
  int z = 0; bool zAuto = true;
  float bw[4] = { 3,3,3,3 }; Color bc[4]; bool bcCur[4] = { 1,1,1,1 }; BStyle bs[4] = { BS_NONE,BS_NONE,BS_NONE,BS_NONE };
  Len radius[4][2] = { {Len::P(0),Len::P(0)},{Len::P(0),Len::P(0)},{Len::P(0),Len::P(0)},{Len::P(0),Len::P(0)} };
  float olW = 3, olOff = 0; BStyle olS = BS_NONE; Color olC; bool olCur = true;
  Color bg; shared_ptr<BgImage> bgImg; Len bgPos[2] = { Len::Pc(0), Len::Pc(0) }; u8 bgSizeMode = 0; /*0 auto/len 1 cover 2 contain*/ Len bgSize[2]; bool bgRepX = true, bgRepY = true;
  bool underline = false, strike = false, ellipsis = false; u8 valign = 0;
  shared_ptr<vector<Shadow>> boxShadow; float opacity = 1;
  shared_ptr<TList> transform; float scX = 1, scY = 1; Len trX = Len::P(0), trY = Len::P(0); float rot = 0; bool hasTranslate = false; Len orgX = Len::Pc(50), orgY = Len::Pc(50);
  shared_ptr<FilterList> filter; bool backdrop = false, willTransform = false; shared_ptr<BgImage> mask; bool cache = false; u8 gpu = 0; /* 1: backdrop layer, 2: live canvas; both drawn by the platform compositor */
  u8 fit = 0; /*0 fill 1 contain 2 cover 3 none*/ Len objPos[2] = { Len::Pc(50), Len::Pc(50) };
  bool hasContent = false; string content; Len gridCol; bool grid = false;
  vector<AnimSpec> anims; vector<TransSpec> trans;
  float bwUsed(int i) const { return bs[i] == BS_NONE ? 0 : bw[i]; }
  bool hasTransform() const { return (transform && !transform->empty()) || scX != 1 || scY != 1 || hasTranslate || rot != 0; }
  bool fixedCB() const { return transform || hasTransform() || willTransform || filter || backdrop; }
  bool stacking() const { return (position != POS_STATIC && (!zAuto || position == POS_FIXED || position == POS_STICKY)) || opacity < 1 || fixedCB() || mask; }
};
typedef shared_ptr<Style> StyleRef;

struct Decl { Prop p; Atom custom = 0; string v; bool imp = false; bool hasVar = false; };
struct Keyframe { float at; vector<Decl> d; Timing tf; bool hasTf = false; };

// ---------- DOM ----------
enum NType : u8 { N_ELEM = 1, N_TEXT = 3, N_COMMENT = 8, N_DOC = 9, N_FRAG = 11 };
struct Element; struct Document;
struct Node { NType type; Element* parent = nullptr; Node *next = nullptr, *prev = nullptr; JSValue js = JS_UNDEFINED; string text;
  // text layout output (relative to containing flow's border box)
  struct Frag { float x, y, w; int s, n; bool ell; float adj; }; vector<Frag> frags; string shown; float baseAsc = 0;
  explicit Node(NType t) : type(t) {} virtual ~Node() {}
  bool isEl() const { return type == N_ELEM || type == N_DOC || type == N_FRAG; } Element* el() { return (Element*)this; } };
struct Canvas2D;
struct AnimState { AnimSpec spec; double start; StyleRef from; bool done = false; vector<std::pair<float, StyleRef>> kf; vector<Timing> tfs; vector<Prop> props; bool layout = false; };
struct TransState { Prop p; StyleRef a, b; double start; TransSpec spec; };
struct Element : Node { Atom tag = 0; Node *first = nullptr, *last = nullptr; vector<std::pair<Atom, string>> attrs; Atom id = 0; vector<Atom> cls; vector<Decl> inl;
  StyleRef base, cs;                      // base: cascade result, cs: with animations
  Element *before = nullptr, *after = nullptr; bool pseudo = false; Element* host = nullptr;
  bool styleDirty = true, childDirty = true, layDirty = true, needPrune = false, observed = false; bool disabled = false; string value; bool valueSet = false;
  // layout: position relative to the offset parent box (parent in the box tree), border-box size
  float x = 0, y = 0, w = 0, h = 0; float mt[4] = { 0,0,0,0 }, pd[4] = { 0,0,0,0 }, bd[4] = { 0,0,0,0 }; float baseline = -1; float scrollT = 0, scrollL = 0, scrollW = 0, scrollH = 0;
  Element* cb = nullptr; float cacheMin = -1, cacheMax = -1; vector<RectF> ifr; bool inlineBox = false; float cmT = 0, cmB = 0, stX = 0, stY = 0; Element* stC = nullptr; bool hasSt = false, layShrink = false;
  float layAvW = -9, layAvH = -9, layFw = -9, layFh = -9; 
  RectI vis; u32 visKey = 0, visGen = 0;   // visual rect and geometry hash of the last layout snapshot
  ImageRef img; string src; shared_ptr<Canvas2D> canvas; shared_ptr<Surface> layer; u32 layerVer = 0; int layerX = 0, layerY = 0; int cw = 0, ch = 0; int video = 0; bool live = false;
  vector<AnimState> an; vector<TransState> tr; bool styled = false;
  explicit Element(NType t = N_ELEM) : Node(t) {}
  const string* attr(Atom a) const { for (auto& p : attrs) if (p.first == a) return &p.second; return nullptr; }
  bool hasCls(Atom c) const { for (auto x : cls) if (x == c) return true; return false; } };

// JS glue for node lifetime (implemented in js_dom.cpp)
Node* newNode(NType t); Element* newElement(Atom tag);
void nodeInsert(Element* p, Node* n, Node* ref); void nodeRemove(Node* n);
Node* nodeClone(Node* n, bool deep);
void parseHTML(Element* into, const string& html); string serializeHTML(Element* e, bool outer);
void setAttr(Element* e, Atom a, const string& v); void delAttr(Element* e, Atom a);
void parseInline(Element* e, const string& css);
void setText(Element* e, const string& s);
void setSrc(Element* e, const string& v);

// ---------- document-wide ----------
struct Doc { Element *root = nullptr, *html = nullptr, *body = nullptr, *active = nullptr, *hover = nullptr, *focus = nullptr; int vw = 400, vh = 480; double now = 0; bool anyStyleDirty = true; bool layoutDirty = true;
  vector<Element*> layRoots; vector<RectI> dirty; vector<Element*> animated; };
extern Doc doc;
bool inDoc(Node* n);
void markStyle(Element* e, bool subtree); void markLayout(Element* e); void markPaint(Element* e); void addDirty(RectI r);
// css
void cssInit(); void cssAddSheet(const string& css, bool ua = false); void parseDecls(const string& s, vector<Decl>& out); 
bool matchSel(Element* e, const string& sel); Element* queryOne(Element* root, const string& sel); void queryAll(Element* root, const string& sel, vector<Element*>& out);
void recalcStyles(); void tickAnimations(); void onElementGone(Element* e);
bool parseColor(const string& s, Color& c, Color cur); Color mixColors(Color a, float pa, Color b, float pb);
Mat transformOf(const Style& s, float w, float h);
// text
struct FontFace; bool fontsInit(const string& dir);
struct FM { float asc, desc, gap; }; FM fontMetrics(const Style& s);
float textWidth(const Style& s, const char* t, int n); float glyphAdvance(const Style& s, u32 cp);
void drawText(struct Painter& p, const Style& s, float x, float y, const char* t, int n, Color c);
u32 utf8next(const char*& p, const char* e); void utf8put(string& o, u32 c); string applyTransform(const Style& s, const string& t);
// layout
void layoutDoc(); void contentBox(Element* e, RectF& r); void absPos(Element* e, float& x, float& y);  // page coords ignoring transforms
Mat pageMatrix(Element* e); RectF pageRect(Element* e); float stickyOffset(Element* e); Element* scrollParent(Element* e);
Element* boxParent(Element* e);
// paint
struct Painter; void paintDoc(Surface& target, RectI clip); RectI visualRect(Element* e); Element* hitTest(float x, float y);
void collectDirty(); extern bool compositing; extern u32 backdropVer; bool canvasIsLive(Element* e); void paintBackdrop(Surface& t);
void snapBefore(Element* root); void snapAfter(Element* root);
// canvas
struct Canvas2D { int w, h; Surface s; u32 ver = 1; Canvas2D(int W, int H) { resize(W, H); } void resize(int W, int H) { w = W; h = H; s.alloc(W > 0 ? W : 0, H > 0 ? H : 0); ver++; } };
JSValue canvasGetContext(JSContext* c, Element* e);
void canvasRegister(JSContext* c);
Node* jsNode(JSValueConst v); JSValue nodeJS(JSContext* c, Node* n);
// platform services
struct Platform { 
  std::function<string(const string&, bool&)> readFile; std::function<void(const char*)> log; };
extern Platform plat;
void logf(const char* f, ...);
double nowMs();
