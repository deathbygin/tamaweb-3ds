// Precompiles the runtime's scripts to QuickJS bytecode so the console does not have to parse them.
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
extern "C" {
#include "../vendor/quickjs/quickjs.h"
}
int main(int c, char** v) { std::string d = v[1]; std::ifstream l(d + "/order.txt"); std::string f; while (std::getline(l, f)) { if (!f.empty() && f.back() == '\r') f.pop_back(); if (f.empty()) continue; std::ifstream i(d + "/" + f, std::ios::binary); std::stringstream s; s << i.rdbuf(); std::string t = s.str(); JSRuntime* r = JS_NewRuntime(); JS_SetMaxStackSize(r, 0); JSContext* x = JS_NewContext(r); JSValue o = JS_Eval(x, t.data(), t.size(), f.c_str(), JS_EVAL_TYPE_GLOBAL | JS_EVAL_FLAG_COMPILE_ONLY); if (JS_IsException(o)) { fprintf(stderr, "compile failed: %s\n", f.c_str()); return 1; } size_t n; uint8_t* b = JS_WriteObject(x, &n, o, JS_WRITE_OBJ_BYTECODE | JS_WRITE_OBJ_STRIP_SOURCE); if (!b) return 1; std::ofstream(std::string(v[2]) + "/" + f + ".qbc", std::ios::binary).write((char*)b, n); js_free(x, b); JS_FreeValue(x, o); JS_FreeContext(x); JS_FreeRuntime(r); } return 0; }
