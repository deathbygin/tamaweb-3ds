// Browser environment for the game, on top of the native bindings in __native.
(function () {
"use strict";
const N = __native, G = globalThis;
G.window = G.self = G.top = G.parent = G;
const def = (o, k, v) => Object.defineProperty(o, k, { value: v, writable: true, configurable: true, enumerable: false });
const fmt = (v) => { if (typeof v === "string") return v; if (v instanceof Error) return `${v}\n${v.stack || ""}`; if (v && typeof v === "object") { if (v.nodeType) return `<${v.nodeName}>`; try { return JSON.stringify(v).slice(0, 400); } catch (e) { return "[object]"; } } return String(v); };
const log = (p) => (...a) => N.log(p + a.map(fmt).join(" "));
G.console = { log: log(""), info: log(""), debug: log(""), warn: log("[warn] "), error: log("[error] "), table() {}, group() {}, groupEnd() {}, time() {}, timeEnd() {}, trace() {} };

// ---------- events ----------
class Event {
    constructor(type, o = {}) { this.type = type; this.bubbles = !!o.bubbles; this.cancelable = !!o.cancelable; this.defaultPrevented = false; this.target = null; this.currentTarget = null; this.timeStamp = N.now(); this._s = 0; for (const k in o) if (!(k in this)) this[k] = o[k]; }
    preventDefault() { this.defaultPrevented = true; }
    stopPropagation() { if (!this._s) this._s = 1; }
    stopImmediatePropagation() { this._s = 2; }
    composedPath() { return this._path || []; }
}
class CustomEvent extends Event { constructor(t, o = {}) { super(t, o); this.detail = o.detail; } }
G.Event = Event; G.CustomEvent = CustomEvent; G.MouseEvent = class extends Event {}; G.KeyboardEvent = class extends Event {}; G.TouchEvent = class extends Event {};
const inlineCache = new Map();
const inlineFn = (code) => { let f = inlineCache.get(code); if (!f) { try { f = new Function("event", code); } catch (e) { console.error("inline handler", code, e); f = () => {}; } inlineCache.set(code, f); } return f; };
const guard = (f, self, ...a) => { try { return f.apply(self, a); } catch (e) { H.error(e); } };
const runOn = (t, ev) => {
    ev.currentTarget = t;
    let h = t["on" + ev.type];
    if (h === undefined && t.nodeType === 1) { const c = t.getAttribute("on" + ev.type); if (c) h = inlineFn(c); }
    if (typeof h === "function") { if (guard(h, t, ev) === false) ev.defaultPrevented = true; }
    const l = t.__l?.[ev.type];
    if (l) for (const x of l.slice()) { if (ev._s === 2) return; if (x.dead) continue; if (x.once) t.removeEventListener(ev.type, x.f); if (typeof x.f === "function") guard(x.f, t, ev); else if (x.f?.handleEvent) guard(x.f.handleEvent, x.f, ev); }
};
const dispatch = (t, ev) => {
    ev.target = t; const path = [];
    if (t.nodeType) { let n = t; while (n) { path.push(n); n = n.parentNode; } if (path[path.length - 1] === document) path.push(G); } else path.push(t);
    ev._path = path; const old = G.event; G.event = ev;
    for (let i = 0; i < path.length; i++) { if (i && !ev.bubbles) break; runOn(path[i], ev); if (ev._s) break; }
    G.event = old; return !ev.defaultPrevented;
};
class EventTarget {
    addEventListener(type, f, o) { if (!f) return; if (!this.__l) def(this, "__l", Object.create(null)); const l = this.__l[type] || (this.__l[type] = []); if (l.some((x) => x.f === f)) return; const e = { f, once: !!(o && o.once) }; l.push(e); o?.signal?.addEventListener?.("abort", () => this.removeEventListener(type, f)); }
    removeEventListener(type, f) { const l = this.__l?.[type]; if (!l) return; const i = l.findIndex((x) => x.f === f); if (i >= 0) { l[i].dead = true; l.splice(i, 1); } }
    dispatchEvent(ev) { return dispatch(this, ev); }
}
G.EventTarget = EventTarget;
for (const k of ["addEventListener", "removeEventListener", "dispatchEvent"]) def(G, k, EventTarget.prototype[k].bind(G));

// ---------- DOM classes ----------
let constructing = null;
class Node extends EventTarget {
    replaceChild(n, o) { this.insertBefore(n, o); o.remove(); return o; }
    hasChildNodes() { return !!this.firstChild; }
    getRootNode() { let n = this; while (n.parentNode) n = n.parentNode; return n; }
    get ownerDocument() { return document; }
    append(...a) { for (const x of a) this.appendChild(typeof x === "object" && x?.nodeType ? x : document.createTextNode(String(x))); }
    prepend(...a) { const f = this.firstChild; for (const x of a) this.insertBefore(typeof x === "object" && x?.nodeType ? x : document.createTextNode(String(x)), f); }
    before(...a) { for (const x of a) this.parentNode.insertBefore(typeof x === "object" ? x : document.createTextNode(String(x)), this); }
    after(...a) { const n = this.nextSibling; for (const x of a) this.parentNode.insertBefore(typeof x === "object" ? x : document.createTextNode(String(x)), n); }
    replaceWith(...a) { this.before(...a); this.remove(); }
    replaceChildren(...a) { this.textContent = ""; this.append(...a); }
    getElementsByClassName(c) { return this.querySelectorAll("." + c.trim().split(/\s+/).join(".")); }
    getElementsByTagName(t) { return this.querySelectorAll(t); }
    normalize() {}
}
Object.assign(Node, { ELEMENT_NODE: 1, TEXT_NODE: 3, COMMENT_NODE: 8, DOCUMENT_NODE: 9, DOCUMENT_FRAGMENT_NODE: 11 });
Object.assign(Node.prototype, { ELEMENT_NODE: 1, TEXT_NODE: 3 });
class DOMTokenList {
    constructor(e) { this._e = e; }
    contains(c) { return this._e.__cls(0, c); }
    add(...a) { for (const c of a) this._e.__cls(1, c); }
    remove(...a) { for (const c of a) this._e.__cls(2, c); }
    toggle(c, f) { return this._e.__cls(3, c, f); }
    replace(a, b) { if (!this.contains(a)) return false; this.remove(a); this.add(b); return true; }
    get _a() { return this._e.className.split(/\s+/).filter(Boolean); }
    get length() { return this._a.length; } get value() { return this._e.className; } set value(v) { this._e.className = v; }
    item(i) { return this._a[i] ?? null; } forEach(f) { this._a.forEach(f); } [Symbol.iterator]() { return this._a[Symbol.iterator](); } toString() { return this._e.className; }
}
class CSSStyleDeclaration {
    constructor(e) { def(this, "_e", e); }
    setProperty(k, v, p) { this._e.__ss(k, v === undefined ? "undefined" : `${v}${p ? " !" + p : ""}`); }
    getPropertyValue(k) { return this._e.__sg(k); }
    removeProperty(k) { const o = this._e.__sg(k); this._e.__ss(k, ""); return o; }
    get cssText() { return this._e.__st(); } set cssText(v) { this._e.__st(String(v)); }
}
for (const p of N.props) { const d = { get() { return this._e.__sg(p); }, set(v) { this._e.__ss(p, v === null ? "" : String(v)); }, configurable: true, enumerable: true }; const camel = p.replace(/-([a-z])/g, (_, c) => c.toUpperCase()); Object.defineProperty(CSSStyleDeclaration.prototype, p, d); if (camel !== p) Object.defineProperty(CSSStyleDeclaration.prototype, camel, d); }
Object.defineProperty(CSSStyleDeclaration.prototype, "cssFloat", { get() { return ""; }, set() {} });
const kebab = (k) => "data-" + k.replace(/[A-Z]/g, (c) => "-" + c.toLowerCase());
const dataHandler = { get: (t, k) => (typeof k === "string" ? t.e.getAttribute(kebab(k)) ?? undefined : undefined), set: (t, k, v) => { t.e.setAttribute(kebab(k), v); return true; }, has: (t, k) => t.e.hasAttribute(kebab(k)), deleteProperty: (t, k) => { t.e.removeAttribute(kebab(k)); return true; }, ownKeys: (t) => t.e.getAttributeNames().filter((n) => n.startsWith("data-")).map((n) => n.slice(5).replace(/-([a-z])/g, (_, c) => c.toUpperCase())), getOwnPropertyDescriptor: (t, k) => ({ value: t.e.getAttribute(kebab(k)), enumerable: true, configurable: true }) };
class Element extends Node {
    get classList() { let v = this.__c; if (!v) def(this, "__c", v = new DOMTokenList(this)); return v; } set classList(v) { this.className = String(v); }
    get style() { let v = this.__s; if (!v) def(this, "__s", v = new CSSStyleDeclaration(this)); return v; } set style(v) { this.__st(String(v)); }
    get dataset() { return new Proxy({ e: this }, dataHandler); }
    get attributes() { return this.getAttributeNames().map((name) => ({ name, value: this.getAttribute(name) })); }
    toggleAttribute(k, f) { const w = f ?? !this.hasAttribute(k); if (w) this.setAttribute(k, ""); else this.removeAttribute(k); return w; }
    insertAdjacentHTML(p, h) { const t = document.createElement("div"); t.innerHTML = h; const ns = t.childNodes; p = p.toLowerCase(); if (p === "beforeend") this.append(...ns); else if (p === "afterbegin") this.prepend(...ns); else if (p === "beforebegin") this.before(...ns); else this.after(...ns); }
    insertAdjacentElement(p, e) { p = p.toLowerCase(); if (p === "beforeend") this.append(e); else if (p === "afterbegin") this.prepend(e); else if (p === "beforebegin") this.before(e); else this.after(e); return e; }
    get childElementCount() { return this.children.length; }
    getClientRects() { return [this.getBoundingClientRect()]; }
    scrollTo(x, y) { if (typeof x === "object") { if (x.top !== undefined) this.scrollTop = x.top; if (x.left !== undefined) this.scrollLeft = x.left; } else { this.scrollLeft = x; this.scrollTop = y; } }
    scrollBy(x, y) { if (typeof x === "object") { y = x.top || 0; x = x.left || 0; } this.scrollTop += y; this.scrollLeft += x; }
    attachShadow() { return document.createElement("div"); }
    get offsetParent() { let p = this.parentElement; return p; }
}
class HTMLElement extends Element {
    constructor() { super(); return document.createElement("div"); }
    click() { if (this.disabled) return; const e = new MouseEvent("click", { bubbles: true, cancelable: true, clientX: 0, clientY: 0, button: 0 }); if (dispatch(this, e)) defaultClick(this); }
    focus() { document.activeElement = this; N.focus(this); }
    blur() { if (document.activeElement === this) { document.activeElement = document.body; N.focus(null); } }
    select() {} setSelectionRange() {}
    animate() { return { finished: Promise.resolve(), cancel() {}, onfinish: null, play() {}, pause() {} }; }
    getAnimations() { return []; }
    get checked() { return this.__ck ?? this.hasAttribute("checked"); } set checked(v) { def(this, "__ck", !!v); if (v) this.setAttribute("data-checked", ""); else this.removeAttribute("data-checked"); }
    get files() { return this.__f || []; } set files(v) { def(this, "__f", v); }
    get hidden() { return this.hasAttribute("hidden"); } set hidden(v) { this.toggleAttribute("hidden", !!v); }
}
for (const [p, a] of [["title"], ["type"], ["placeholder"], ["min"], ["max"], ["step"], ["name"], ["alt"], ["href"], ["target"], ["rel"], ["htmlFor", "for"], ["maxLength", "maxlength"], ["tabIndex", "tabindex"], ["lang"], ["dir"], ["spellcheck"], ["autocomplete"], ["inputMode", "inputmode"], ["rows"], ["cols"]])
    Object.defineProperty(HTMLElement.prototype, p, { get() { return this.getAttribute(a || p) ?? ""; }, set(v) { this.setAttribute(a || p, v); }, configurable: true, enumerable: true });
Object.defineProperty(HTMLElement.prototype, "download", { get() { return this.getAttribute("download") ?? ""; }, set(v) { this.setAttribute("download", v); }, configurable: true });
class HTMLImageElement extends HTMLElement { get complete() { return true; } decode() { return Promise.resolve(); } }
class HTMLCanvasElement extends HTMLElement {
    getContext(t) { return t === "2d" ? this.__getContext(t) : null; }
    toDataURL() { return this.__toDataURL(); }
    toBlob(f) { const b = N.b64d(this.__toDataURL().split(",")[1]); setTimeout(() => f(new Blob([b], { type: "image/png" }))); }
}
class HTMLVideoElement extends HTMLElement {
    get srcObject() { return this.__so || null; }
    set srcObject(s) { def(this, "__so", s); if (s) { N.camAttach?.(this.__video(), s._id); setTimeout(() => dispatch(this, new Event("loadedmetadata")), 30); } }
    play() { const s = this.__so; if (s) { N.camPause?.(s._id, false); setTimeout(() => dispatch(this, new Event("playing")), 30); } return Promise.resolve(); }
    pause() { if (this.__so) N.camPause?.(this.__so._id, true); }
}
class HTMLInputElement extends HTMLElement {}
class Text extends Node { get data() { return this.textContent; } set data(v) { this.textContent = v; } }
class DocumentFragment extends Node {}
class Document extends Node {
    createElement(t) { return N.create(String(t)); }
    createElementNS(_, t) { return N.create(String(t)); }
    createTextNode(t) { return N.create(3, String(t)); }
    createDocumentFragment() { return N.create(11, ""); }
    getElementById(i) { return this.querySelector(`[id="${i}"]`); }
    getElementsByName(n) { return this.querySelectorAll(`[name="${n}"]`); }
    hasFocus() { return true; }
    execCommand() { return false; }
    get body() { return body; } get documentElement() { return html; } get head() { return this.querySelector("head"); }
    get cookie() { return cookies.join("; "); } set cookie(v) { const kv = v.split(";")[0], k = kv.split("=")[0]; cookies = cookies.filter((c) => c.split("=")[0] !== k); cookies.push(kv); }
    get readyState() { return "complete"; } get visibilityState() { return "visible"; } get hidden() { return false; }
}
let cookies = [], html = null, body = null;
Object.assign(G, { Node, Element, HTMLElement, HTMLImageElement, HTMLCanvasElement, HTMLVideoElement, HTMLInputElement, Text, DocumentFragment, Document });
const H = (G.__hooks = {});
N.install(Node.prototype, Element.prototype, Text.prototype, DocumentFragment.prototype, Document.prototype, HTMLElement.prototype, H);
N.proto("img", HTMLImageElement.prototype); N.proto("canvas", HTMLCanvasElement.prototype); N.proto("video", HTMLVideoElement.prototype); N.proto("input", HTMLInputElement.prototype); N.proto("textarea", HTMLInputElement.prototype);
G.document = N.doc(N.read("index.html")); html = document.querySelector("html"); body = document.querySelector("body"); document.activeElement = body; document.defaultView = G;
G.Image = function (w, h) { const i = document.createElement("img"); if (w) i.width = w; if (h) i.height = h; return i; }; G.Image.prototype = HTMLImageElement.prototype;
G.customElements = { define() {}, get() {}, whenDefined: () => Promise.resolve() };
G.getComputedStyle = (e) => new Proxy({}, { get: (_, k) => (k === "getPropertyValue" ? (n) => e.__cs(n) : typeof k === "string" ? e.__cs(k.replace(/[A-Z]/g, (c) => "-" + c.toLowerCase())) : undefined) });
G.innerWidth = 400; G.innerHeight = 480; G.devicePixelRatio = 1; G.outerWidth = 400; G.outerHeight = 480; G.scrollX = G.scrollY = 0; G.screen = { width: 400, height: 480 };
G.matchMedia = () => ({ matches: false, addEventListener() {}, removeEventListener() {}, addListener() {} });
G.scrollTo = () => {}; G.open = (u) => N.openURL?.(String(u)); G.alert = (m) => console.log("alert", m); G.confirm = () => true; G.prompt = () => null;
G.location = { href: "", host: "", hostname: "", port: "", protocol: "app:", origin: "", pathname: "/", search: "", hash: "", reload() { N.reload(); }, assign() {}, replace() {}, toString: () => "" };
G.history = { length: 1, pushState() {}, replaceState() {}, back() {}, state: null };
G.performance = { now: () => N.now(), mark() {}, measure() {} };

// ---------- timers ----------
let tid = 1, now = 0; const timers = new Map(); let raf = [];
G.setTimeout = (f, ms, ...a) => { const id = tid++; ms = +ms; if (!(ms > 0)) ms = 0; if (ms > 2147483647) ms = 1; timers.set(id, { f, at: now + ms, a, id }); return id; };
G.setInterval = (f, ms, ...a) => { const id = tid++; ms = Math.max(4, +ms || 0); timers.set(id, { f, at: now + ms, a, every: ms, id }); return id; };
G.clearTimeout = G.clearInterval = (id) => { timers.delete(id); };
G.requestAnimationFrame = (f) => { raf.push({ f, id: tid }); return tid++; }; G.cancelAnimationFrame = (id) => { raf = raf.filter((r) => r.id !== id); };
G.queueMicrotask = (f) => { Promise.resolve().then(f); }; G.requestIdleCallback = (f) => setTimeout(f, 1);
let audioTick = () => {}, padTick = () => {};
H.frame = (t) => {
    now = t; audioTick();
    for (let pass = 0; pass < 4; pass++) { let due = null; for (const x of timers.values()) if (x.at <= t) (due ||= []).push(x); if (!due) break; due.sort((a, b) => a.at - b.at || a.id - b.id); for (const x of due) { if (!timers.has(x.id)) continue; if (x.every) x.at = Math.max(x.at + x.every, t); else timers.delete(x.id); if (typeof x.f === "function") guard(x.f, G, ...x.a); else if (x.f) guard(() => N.eval(String(x.f))); if (x.every && x.at <= t) x.at = t + x.every; } }
    if (N.netPoll) { const l = N.netPoll(); if (l) for (const r of l) { const p = net.get(r[0]); net.delete(r[0]); p?.(r[1], r[2]); } }
    padTick(); const q = raf; raf = []; for (const r of q) guard(r.f, G, t);
};
H.fire = (type, e) => { dispatch(e, new Event(type, { bubbles: type === "input" || type === "change" })); };
H.error = (e) => { console.error("uncaught", e); try { G.onerror?.(e?.message ? `Uncaught ${e.name || "Error"}: ${e.message}` : String(e), "", 0, 0, e); } catch (x) { console.error(x); } };
H.rejection = (r) => { G.onunhandledrejection?.({ reason: r, preventDefault() {} }); };
const observers = [];
G.MutationObserver = class { constructor(f) { this.f = f; } observe(e) { this.e = e; e.__observe(); observers.push(this); } disconnect() { const i = observers.indexOf(this); if (i >= 0) observers.splice(i, 1); } takeRecords() { return []; } };
H.mutation = (p, n) => { for (const o of observers) if (o.e === p) guard(o.f, o, [{ type: "childList", target: p, addedNodes: [n], removedNodes: [] }], o); };
G.ResizeObserver = G.IntersectionObserver = class { observe() {} unobserve() {} disconnect() {} };

// ---------- input ----------
const blocked = (t) => { for (let n = t; n && n.nodeType === 1; n = n.parentNode) if (n.disabled && /^(BUTTON|INPUT|SELECT|TEXTAREA)$/.test(n.nodeName)) return true; return false; };
H.pointer = (type, target, x, y) => {
    const p = { clientX: x, clientY: y, pageX: x, pageY: y, screenX: x, screenY: y, identifier: 0, target };
    if (type.startsWith("touch")) { const l = type === "touchend" ? [] : [p]; dispatch(target, new TouchEvent(type, { bubbles: true, cancelable: true, touches: l, targetTouches: l, changedTouches: [p], clientX: x, clientY: y })); return; }
    if (blocked(target)) { if (type !== "click") dispatch(document, new MouseEvent(type, { bubbles: true, ...p })); return; }
    const e = new MouseEvent(type, { bubbles: true, cancelable: true, button: 0, buttons: type === "mousedown" ? 1 : 0, clientX: x, clientY: y, pageX: x, pageY: y, offsetX: x, offsetY: y });
    if (type === "click") { const t = N.now(); if (lastClick.t === target && t - lastClick.at < 400) { dispatch(target, e); dispatch(target, new MouseEvent("dblclick", { bubbles: true, clientX: x, clientY: y })); lastClick.t = null; } else { lastClick.t = target; lastClick.at = t; if (dispatch(target, e)) defaultClick(target); } } else dispatch(target, e);
};
const lastClick = { t: null, at: 0 };
H.key = (type, key) => { dispatch(document.activeElement?.isConnected ? document.activeElement : body, new KeyboardEvent(type, { bubbles: true, cancelable: true, key, code: key })); };
const changed = (e) => { dispatch(e, new Event("input", { bubbles: true })); dispatch(e, new Event("change", { bubbles: true })); };
G.__ui = { openText(e) { const v = N.keyboard?.(e.value, e.placeholder || "", +e.maxLength || 0, e.nodeName === "TEXTAREA"); if (typeof v === "string" && v !== e.value) { e.value = v; changed(e); } }, openFile() {}, openColor() {}, changed };
const defaultClick = (t) => {
    for (let n = t; n && n.nodeType === 1; n = n.parentNode) {
        const k = n.nodeName;
        if (k === "A" && n.hasAttribute("href")) { const u = n.href; if (n.hasAttribute("download")) return saveDownload(n.download, u); if (/^https?:/.test(u)) N.openURL?.(u); return; }
        if (k === "TEXTAREA") return __ui.openText(n);
        if (k === "INPUT") { const ty = n.type || "text"; if (ty === "file") return __ui.openFile(n); if (ty === "color") return __ui.openColor(n); if (ty === "checkbox" || ty === "radio") { n.checked = !n.checked; return changed(n); } if (ty === "range" || ty === "button" || ty === "submit") return; return __ui.openText(n); }
        if (k === "LABEL") { const i = n.htmlFor ? document.getElementById(n.htmlFor) : n.querySelector("input,textarea,select"); if (i && i !== t && !i.contains(t)) i.click(); return; }
    }
};
H.unload = () => { try { G.onbeforeunload?.(); } catch (e) {} };

// ---------- navigator ----------
const pads = { mask: 0, on: false }; let clip = "";
G.navigator = {
    userAgent: "Mozilla/5.0 (Nintendo 3DS; Tamaweb native port)", platform: "Nintendo 3DS", language: "en", languages: ["en"], maxTouchPoints: 1,
    get onLine() { return !!N.netOn(); }, vibrate() { return false; },
    storage: { persist: async () => true, persisted: async () => true, estimate: async () => ({ quota: 1e9, usage: 0 }) },
    clipboard: { writeText: async (t) => { clip = String(t); N.clipWrite?.(clip); }, readText: async () => N.clipRead?.() ?? clip, read: async () => { const im = N.clipImage?.(); if (!im) throw new Error("No image on the clipboard"); return [{ types: ["image/png"], getType: async () => new Blob([im], { type: "image/png" }) }]; } },
    getGamepads() { if (!pads.on) return [null, null, null, null]; return [{ id: "3DS", index: 0, connected: true, axes: [0, 0], buttons: Array.from({ length: 17 }, (_, i) => ({ pressed: !!(pads.mask >> i & 1), value: pads.mask >> i & 1 })) }, null, null, null]; },
};
if (N.camOpen) navigator.mediaDevices = { getUserMedia: ({ video }) => new Promise((ok, no) => { const id = N.camOpen(video?.facingMode === "user" ? 1 : 0); if (!id) return no(new Error("NotFoundError")); ok({ _id: id, getTracks: () => [{ stop() { N.camClose(id); } }] }); }) };
padTick = () => { const m = N.pad ? N.pad() : 0; pads.mask = m; if (m && !pads.on) { pads.on = true; } if (m && !(typeof App !== "undefined" && App.temp?.gamepadDrawEvent)) dispatch(G, new Event("gamepadconnected")); };
G.Notification = class { constructor(t, o) { N.notify?.(String(t), String(o?.body ?? "")); } static requestPermission() { return Promise.resolve("granted"); } static get permission() { return "granted"; } };
G.BroadcastChannel = class extends EventTarget { postMessage() {} close() {} };

// ---------- binary, blobs, network ----------
const bytes = (p) => { if (p instanceof ArrayBuffer) return new Uint8Array(p); if (ArrayBuffer.isView(p)) return new Uint8Array(p.buffer, p.byteOffset, p.byteLength); if (p instanceof Blob) return p._b; return new Uint8Array(N.utf8(String(p))); };
class Blob { constructor(parts = [], o = {}) { const l = parts.map(bytes); let n = 0; for (const x of l) n += x.length; this._b = new Uint8Array(n); n = 0; for (const x of l) { this._b.set(x, n); n += x.length; } this.type = o.type || ""; this.size = n; } get _ab() { const b = this._b; return b.byteLength === b.buffer.byteLength ? b.buffer : b.slice().buffer; } async arrayBuffer() { return this._ab; } async text() { return N.utf8d(this._ab); } slice(a, b) { return new Blob([this._b.slice(a, b)], { type: this.type }); } }
class File extends Blob { constructor(p, n, o) { super(p, o); this.name = n; this.lastModified = Date.now(); } }
G.Blob = Blob; G.File = File; G.DataTransfer = class { files = []; };
G.FileReader = class extends EventTarget { _do(f) { setTimeout(() => { this.result = f(); this.readyState = 2; dispatch(this, new Event("load")); dispatch(this, new Event("loadend")); }); } readAsText(b) { this._do(() => N.utf8d(b._ab)); } readAsDataURL(b) { this._do(() => `data:${b.type || "application/octet-stream"};base64,${N.b64e(b._ab)}`); } readAsArrayBuffer(b) { this._do(() => b._ab); } };
const blobs = new Map(); let bid = 0;
class URLSearchParams {
    constructor(i) { this._l = []; if (typeof i === "string") { for (const p of i.replace(/^\?/, "").split("&")) if (p) { const j = p.indexOf("="); const d = (s) => decodeURIComponent(s.replace(/\+/g, " ")); this._l.push(j < 0 ? [d(p), ""] : [d(p.slice(0, j)), d(p.slice(j + 1))]); } } else if (i) for (const [k, v] of i[Symbol.iterator] ? i : Object.entries(i)) this._l.push([String(k), String(v)]); }
    get(k) { return this._l.find((x) => x[0] === k)?.[1] ?? null; } has(k) { return this._l.some((x) => x[0] === k); } set(k, v) { const x = this._l.find((y) => y[0] === k); if (x) x[1] = String(v); else this.append(k, v); } append(k, v) { this._l.push([String(k), String(v)]); } delete(k) { this._l = this._l.filter((x) => x[0] !== k); } getAll(k) { return this._l.filter((x) => x[0] === k).map((x) => x[1]); } entries() { return this._l[Symbol.iterator](); } [Symbol.iterator]() { return this.entries(); } forEach(f) { this._l.forEach(([k, v]) => f(v, k)); }
    toString() { const e = (s) => encodeURIComponent(s).replace(/%20/g, "+").replace(/[!'()~]/g, (c) => "%" + c.charCodeAt(0).toString(16).toUpperCase()); return this._l.map(([k, v]) => `${e(k)}=${e(v)}`).join("&"); }
}
G.URLSearchParams = URLSearchParams;
G.URL = class URL { constructor(u) { this.href = String(u); const m = /^(\w+:)\/\/([^/?#]*)([^?#]*)(\?[^#]*)?(#.*)?$/.exec(this.href); if (!m) throw new TypeError("Invalid URL"); this.protocol = m[1]; this.host = this.hostname = m[2]; this.pathname = m[3] || "/"; this.search = m[4] || ""; this.hash = m[5] || ""; this.searchParams = new URLSearchParams(this.search); } toString() { return this.href; } static createObjectURL(b) { const u = `blob:tw/${++bid}`; blobs.set(u, b); return u; } static revokeObjectURL(u) { blobs.delete(u); } };
const dataBlob = (u) => { const c = u.indexOf(","), h = u.slice(5, c); return new Blob([h.includes("base64") ? N.b64d(u.slice(c + 1)) : decodeURIComponent(u.slice(c + 1))], { type: h.split(";")[0] }); };
const local = (u) => { if (u.startsWith("data:")) return dataBlob(u); if (blobs.has(u)) return blobs.get(u); const b = N.readBuf(u.replace(/^\.\//, "")); return b ? new Blob([b]) : null; };
class Response { constructor(b, status, path) { this._b = b; this.status = status; this.ok = status >= 200 && status < 300; this._p = path; } async blob() { return this._b; } async text() { return N.utf8d(this._b._ab); } async json() { return JSON.parse(N.utf8d(this._b._ab)); } async arrayBuffer() { return this._p ? { __path: this._p } : this._b._ab; } }
const net = new Map(); let nid = 0;
G.fetch = (u, o = {}) => new Promise((ok, no) => {
    u = String(u);
    if (/^https?:/.test(u)) { if (!N.netOn() || !N.http) return no(new TypeError("Failed to fetch")); const id = ++nid; net.set(id, (status, body) => (status > 0 ? ok(new Response(new Blob([body]), status)) : no(new TypeError("Failed to fetch")))); N.http(id, o.method || "GET", u, o.body ? String(o.body) : ""); return; }
    if (/\.(ogg|mp3|wav)$/.test(u)) return ok(new Response(null, 200, u));
    const b = local(u); if (b) ok(new Response(b, 200)); else no(new TypeError("Failed to fetch"));
});
G.XMLHttpRequest = class extends EventTarget { open(m, u) { this._u = u; } setRequestHeader() {} send() { setTimeout(() => { const b = local(this._u); this.status = b ? 200 : 0; this.readyState = 4; this.response = b && this.responseType !== "blob" ? N.utf8d(b._ab) : b; dispatch(this, new Event(b ? "load" : "error")); }); } };
G.DOMMatrix = class { scale() { return this; } translate() { return this; } rotate() { return this; } };
const saveDownload = (name, u) => { const b = local(u); if (b) { const p = N.exportFile?.(String(name || "download").replace(/[\\/:*?"<>|]/g, "_"), b._ab); __ui.exported?.(p, name); } };
G.btoa = (s) => { s = String(s); const u = new Uint8Array(s.length); for (let i = 0; i < s.length; i++) { const c = s.charCodeAt(i); if (c > 255) throw new Error("InvalidCharacterError"); u[i] = c; } return N.b64e(u.buffer); };
G.atob = (s) => { const u = new Uint8Array(N.b64d(String(s))); let o = ""; for (let i = 0; i < u.length; i += 4096) o += String.fromCharCode.apply(null, u.subarray(i, i + 4096)); return o; };
G.TextEncoder = class { encode(s) { return new Uint8Array(N.utf8(String(s))); } }; G.TextDecoder = class { decode(b) { return N.utf8d(new Blob([b])._ab); } };
G.structuredClone = (v) => decode(N.encode(v));

// ---------- storage ----------
const untag = (v) => { if (v && typeof v === "object") { switch (v.__t) { case "u": return undefined; case "inf": return Infinity; case "-inf": return -Infinity; case "nan": return NaN; case "d": return new Date(v.v); } for (const k in v) { const x = v[k]; if (x && typeof x === "object") v[k] = untag(x); } } return v; };
const decode = (s) => { if (s === undefined) return undefined; const v = JSON.parse(s); return s.includes('"__t"') ? untag(v) : v; };
const db = new Map(); let dbErr = false;
{ const s = N.storeLoad?.(); if (s) try { const o = JSON.parse(s); for (const k in o) db.set(k, o[k]); } catch (e) { dbErr = true; console.error("save store unreadable", e); } }
const flushDb = () => { if (dbErr) throw new Error("save store unreadable"); const o = {}; for (const [k, v] of db) o[k] = v; if (N.storeWrite) N.storeWrite(JSON.stringify(o)); };
G.idbKeyval = { get: async (k) => { if (dbErr) throw new Error("save store unreadable"); return decode(db.get(k)); }, set: async (k, v) => { db.set(k, N.encode(v)); flushDb(); }, setMany: async (l) => { const e = l.map(([k, v]) => [k, N.encode(v)]); let ch = false; for (const [k, v] of e) if (db.get(k) !== v) { db.set(k, v); ch = true; } if (ch) flushDb(); }, del: async (k) => { db.delete(k); flushDb(); }, delMany: async (l) => { l.forEach((k) => db.delete(k)); flushDb(); }, clear: async () => { db.clear(); dbErr = false; flushDb(); }, keys: async () => [...db.keys()], values: async () => [...db.values()].map(decode), entries: async () => [...db].map(([k, v]) => [k, decode(v)]) };
const mem = () => { const m = new Map(); return { getItem: (k) => m.get(String(k)) ?? null, setItem(k, v) { m.set(String(k), String(v)); }, removeItem(k) { m.delete(String(k)); }, clear() { m.clear(); }, key: (i) => [...m.keys()][i] ?? null, get length() { return m.size; } }; };
G.localStorage = mem(); G.sessionStorage = mem();

// ---------- audio ----------
const playing = new Map();
audioTick = () => { const l = N.audioDone?.(); if (l) for (const id of l) { const f = playing.get(id); playing.delete(id); f?.(); } };
const start = (p, vol, rate, loop, pitch, at, done) => { const id = N.audioPlay ? N.audioPlay(p, vol, rate, loop, pitch, at || 0) : 0; if (id) playing.set(id, done); else setTimeout(done, 100); return id; };
G.AudioContext = G.webkitAudioContext = class { state = "running"; destination = {}; currentTime = 0; async decodeAudioData(b) { return { __path: b.__path, duration: 1 }; } createBufferSource() { return { buffer: null, onended: null, connect() {}, disconnect() {}, start() { this._id = start(this.buffer?.__path, 1, 1, false, false, 0, () => this.onended?.()); }, stop() { N.audioStop?.(this._id); } }; } createGain() { return { gain: { value: 1 }, connect() {}, disconnect() {} }; } resume() { return Promise.resolve(); } };
G.Audio = class extends EventTarget {
    constructor(s) { super(); this._v = 1; this._r = 1; this._m = false; this._id = 0; this.loop = false; this.preservesPitch = true; this.src = s || ""; this.paused = true; this._t = 0; }
    _u() { if (this._id) N.audioSet?.(this._id, this._m ? 0 : this._v, this._r, this.loop); }
    get volume() { return this._v; } set volume(v) { this._v = v; this._u(); } get playbackRate() { return this._r; } set playbackRate(v) { this._r = v; this._u(); } get muted() { return this._m; } set muted(v) { this._m = v; this._u(); }
    get currentTime() { return this._id ? N.audioPos?.(this._id) || 0 : this._t; } set currentTime(v) { this._t = v; if (this._id) { this.pause(); this._t = v; this.play(); } }
    get duration() { return N.audioLen?.(this.src) || 0; }
    play() { if (this._id) return Promise.resolve(); if (!this.src) return Promise.reject(new Error("NotSupportedError")); this.paused = false; const id = (this._id = start(this.src, this._m ? 0 : this._v, this._r, this.loop, this.preservesPitch, this._t, () => { if (this._id === id) { this._id = 0; this.paused = true; this._t = 0; dispatch(this, new Event("ended")); } })); return Promise.resolve(); }
    pause() { if (this._id) { this._t = this.currentTime; const id = this._id; this._id = 0; N.audioStop?.(id); playing.delete(id); } this.paused = true; }
    load() {}
};
const none = () => {}; G.rudderanalytics = { track: none, identify: none, page: none, load: none, ready: none }; G.gtag = none; G.dataLayer = []; G.Sentry = { init: none, captureException: none };
H.ready = () => { dispatch(document, new Event("DOMContentLoaded")); dispatch(G, new Event("load")); };
G.__dispatch = dispatch;
})();
