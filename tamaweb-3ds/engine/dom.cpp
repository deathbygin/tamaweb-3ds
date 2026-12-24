#include "core.h"
#include <cstdarg>
#include <cstdio>
static vector<string>& tab() { static vector<string> t{ "" }; return t; }
static std::unordered_map<string, Atom>& amap() { static std::unordered_map<string, Atom> m; return m; }
Atom atom(const char* s, size_t n) { if (!n) return 0; string k(s, n); auto it = amap().find(k); if (it != amap().end()) return it->second;
  tab().push_back(k); Atom a = tab().size() - 1; amap()[k] = a; return a; }
const string& atomStr(Atom a) { return tab()[a]; }
Doc doc; Platform plat;
void logf(const char* f, ...) { char b[1024]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); if (plat.log) plat.log(b); }

u32 utf8next(const char*& p, const char* e) { u8 c = *p++; if (c < 0x80) return c; int n = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0; if (!n) return 0xfffd; u32 r = c & (0x3f >> n);
  while (n-- && p < e && (*p & 0xc0) == 0x80) r = (r << 6) | (*p++ & 0x3f); return r; }
void utf8put(string& o, u32 c) { if (c < 0x80) o += (char)c; else if (c < 0x800) { o += (char)(0xc0 | c >> 6); o += (char)(0x80 | (c & 63)); }
  else if (c < 0x10000) { o += (char)(0xe0 | c >> 12); o += (char)(0x80 | ((c >> 6) & 63)); o += (char)(0x80 | (c & 63)); }
  else { o += (char)(0xf0 | c >> 18); o += (char)(0x80 | ((c >> 12) & 63)); o += (char)(0x80 | ((c >> 6) & 63)); o += (char)(0x80 | (c & 63)); } }

bool inDoc(Node* n) { while (n) { if (n == doc.root) return true; if (n->type == N_ELEM && ((Element*)n)->pseudo) n = ((Element*)n)->host; else n = n->parent; } return false; }

// ---------- HTML ----------
static string decodeEnt(const char* s, size_t n) { if (!memchr(s, '&', n)) return string(s, n); string o; o.reserve(n);
  for (size_t i = 0; i < n; i++) { if (s[i] != '&') { o += s[i]; continue; } size_t j = i + 1; while (j < n && j < i + 10 && s[j] != ';' && s[j] != ' ' && s[j] != '&') j++;
    if (j >= n || s[j] != ';') { if (n - i >= 5 && !strncmp(s + i, "&nbsp", 5)) { utf8put(o, 0xa0); i += 4; continue; } o += '&'; continue; }
    string e(s + i + 1, j - i - 1); u32 c = 0;
    if (e[0] == '#') c = (e.size() > 1 && (e[1] == 'x' || e[1] == 'X')) ? strtoul(e.c_str() + 2, 0, 16) : strtoul(e.c_str() + 1, 0, 10);
    else if (e == "amp") c = '&'; else if (e == "lt") c = '<'; else if (e == "gt") c = '>'; else if (e == "quot") c = '"'; else if (e == "apos") c = '\''; else if (e == "nbsp") c = 0xa0;
    else if (e == "times") c = 0xd7; else if (e == "copy") c = 0xa9; else if (e == "hellip") c = 0x2026; else if (e == "middot") c = 0xb7; else if (e == "bull") c = 0x2022; else if (e == "rarr") c = 0x2192; else if (e == "larr") c = 0x2190;
    if (!c) { o += '&'; continue; } utf8put(o, c); i = j; } return o; }
static bool isVoid(const string& t) { static const char* v[] = { "br","img","input","hr","meta","link","source","col","area","base","embed","track","wbr" }; for (auto x : v) if (t == x) return true; return false; }
static bool ws(char c) { return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f'; }
void parseHTML(Element* into, const string& h) { vector<Element*> st{ into }; size_t i = 0, n = h.size(); const char* s = h.data();
  auto addText = [&](size_t a, size_t b) { if (b <= a) return; Node* t = newNode(N_TEXT); t->text = decodeEnt(s + a, b - a); nodeInsert(st.back(), t, nullptr); };
  size_t ts = 0;
  while (i < n) { if (s[i] != '<' || i + 1 >= n) { i++; continue; }
    char c = s[i + 1];
    if (c == '!') { addText(ts, i); if (!h.compare(i, 4, "<!--")) { size_t e = h.find("-->", i + 4); i = e == string::npos ? n : e + 3; } else { size_t e = h.find('>', i); i = e == string::npos ? n : e + 1; } ts = i; continue; }
    if (c == '/') { addText(ts, i); size_t e = h.find('>', i); if (e == string::npos) e = n; string t = h.substr(i + 2, e - i - 2); while (t.size() && ws(t.back())) t.pop_back(); for (auto& ch : t) ch = tolower(ch);
      if (t == "br") nodeInsert(st.back(), newElement(atom("br")), nullptr);
      else { Atom a = atom(t); for (size_t k = st.size(); k-- > 1;) if (st[k]->tag == a) { st.resize(k); break; } }
      i = std::min(n, e + 1); ts = i; continue; }
    if (!isalpha((u8)c)) { i++; continue; }
    addText(ts, i); size_t p = i + 1; while (p < n && !ws(s[p]) && s[p] != '>' && !(s[p] == '/' && p + 1 < n && s[p + 1] == '>')) p++;
    string tag = h.substr(i + 1, p - i - 1); for (auto& ch : tag) ch = tolower(ch); Element* e = newElement(atom(tag)); bool self = false;
    vector<std::pair<Atom, string>> at;
    while (p < n && s[p] != '>') { if (ws(s[p])) { p++; continue; } if (s[p] == '/') { self = p + 1 < n && s[p + 1] == '>'; p++; continue; }
      size_t a = p; while (p < n && !ws(s[p]) && s[p] != '=' && s[p] != '>' && s[p] != '/') p++; if (p == a) { p++; continue; }
      string nm = h.substr(a, p - a), v; for (auto& ch : nm) ch = tolower(ch); while (p < n && ws(s[p])) p++;
      if (p < n && s[p] == '=') { p++; while (p < n && ws(s[p])) p++; if (p < n && (s[p] == '"' || s[p] == '\'')) { char q = s[p++]; size_t b = p; while (p < n && s[p] != q) p++; v = decodeEnt(s + b, p - b); if (p < n) p++; } else { size_t b = p; while (p < n && !ws(s[p]) && s[p] != '>') p++; v = decodeEnt(s + b, p - b); } }
      at.push_back({ atom(nm), v }); }
    for (auto& x : at) if (!e->attr(x.first)) setAttr(e, x.first, x.second);
    // implied end tags
    if (tag == "li" || tag == "p" || tag == "option") if (st.size() > 1 && st.back()->tag == e->tag) st.pop_back();
    nodeInsert(st.back(), e, nullptr); i = std::min(n, p + 1);
    if (tag == "script" || tag == "style") { size_t e2 = h.find("</" + tag, i); if (e2 == string::npos) e2 = n; Node* t = newNode(N_TEXT); t->text = h.substr(i, e2 - i); nodeInsert(e, t, nullptr); size_t g = h.find('>', e2); i = g == string::npos ? n : g + 1; }
    else if (!isVoid(tag)) st.push_back(e); (void)self; ts = i; }
  addText(ts, n); }
static void esc(string& o, const string& s, bool at) { for (char c : s) { if (c == '&') o += "&amp;"; else if (c == '<' && !at) o += "&lt;"; else if (c == '>' && !at) o += "&gt;"; else if (c == '"' && at) o += "&quot;"; else o += c; } }
string inlText(Element* e);
static void ser(Node* n, string& o) { if (n->type == N_TEXT) { esc(o, n->text, false); return; } if (!n->isEl()) return; Element* e = n->el(); if (e->type == N_ELEM) { o += "<" + atomStr(e->tag); for (auto& a : e->attrs) { o += " " + atomStr(a.first) + "=\""; { static Atom st = atom("style"); esc(o, a.first == st ? inlText(e) : a.second, true); }; o += "\""; } o += ">"; if (isVoid(atomStr(e->tag))) return; }
  for (Node* c = e->first; c; c = c->next) ser(c, o); if (e->type == N_ELEM) o += "</" + atomStr(e->tag) + ">"; }
string serializeHTML(Element* e, bool outer) { string o; if (outer) ser(e, o); else for (Node* c = e->first; c; c = c->next) ser(c, o); return o; }
