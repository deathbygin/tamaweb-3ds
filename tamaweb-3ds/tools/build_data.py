"""Collects the game's own scripts, markup, styles and fonts into the runtime's data directory."""
import re, shutil, sys
from pathlib import Path
up, port, out = map(Path, sys.argv[1:4])
for d in ("js", "css", "fonts"): (out / d).mkdir(parents=True, exist_ok=True)
def speedups(name, src):
    """Same behaviour, cheaper on the console: number to text conversion per sprite per frame is slow."""
    if name == "src/Drawer.js":
        for v in (b"x", b"y"):
            old = b'object.%s?.toString().indexOf("%%") >= 0' % v
            if old not in src: print("note: Drawer.js changed upstream, speedup not applied")
            src = src.replace(old, b'typeof object.%s === "string" && object.%s.indexOf("%%") >= 0' % (v, v))
        src, k = re.subn(rb"objects = objects\s*\.filter\(Boolean\)\s*\.sort\(this\.compareRenderOrder\);", b"objects = objects.filter(Boolean); objects = this.sorted ? this.sorted(objects) : objects.sort(this.compareRenderOrder);", src)
        if not k: print("note: Drawer.js changed upstream, sort speedup not applied")
    return src
html = (up / "index.html").read_text(encoding="utf8")
scripts = re.findall(r'<script(?: defer)? src="((?:src|resources)/[^"]+)"', html)
skip = {"src/libs/idb-keyval.js"}                      # replaced by the SD card store
order = ["runtime.js"]; shutil.copy(port / "js/runtime.js", out / "js/runtime.js")
deferred = [s for s in re.findall(r'<script defer src="([^"]+)"', html)]
for s in scripts:
    if s in skip: continue
    n = s.replace("/", "_"); (out / "js" / n).write_bytes(speedups(s, (up / s).read_bytes()))
    if s == "src/Main.js":
        shutil.copy(port / "js/overrides.js", out / "js/overrides.js"); order.append("overrides.js")
    order.append(n)
(out / "js/order.txt").write_text("\n".join(order) + "\n", newline="\n")
html = re.sub(r"<script\b.*?</script>", "", html, flags=re.S); html = re.sub(r"<noscript\b.*?</noscript>", "", html, flags=re.S)
html = re.sub(r"<link[^>]*>|<!--.*?-->", "", html, flags=re.S)
(out / "index.html").write_text(html, encoding="utf8", newline="\n")
for n in ("themes.css", "styles.css"): shutil.copy(up / n, out / "css" / n)
shutil.copy(port / "js/3ds.css", out / "css/3ds.css")
fa = (up / "src/libs/font-awesome/css/fontawesome.min.css").read_text(encoding="utf8")
icons = re.findall(r"((?:\.fa-[a-z0-9-]+,?)+)\{--fa:\"\\?([^\"]+)\"\}", fa)
lines = ["@icons"]
for sel, code in icons:
    code = code if len(code) > 1 else "%x" % ord(code)
    for name in re.findall(r"\.fa-([a-z0-9-]+)", sel): lines.append(f"{name} {code}")
(out / "css/icons.css").write_text("\n".join(lines) + "\n", newline="\n")
rest = re.sub(r"(?:\.fa-[a-z0-9-]+,?)+\{--fa:\"[^\"]+\"\}", "", fa); rest = re.sub(r"/\*.*?\*/", "", rest, flags=re.S)
(out / "css/fa.css").write_text(rest, encoding="utf8", newline="\n")
F = out / "fonts"
shutil.copy(up / "resources/font/PixelColeco.otf", F / "pixel.otf"); shutil.copy(next((up / "resources/font").glob("*.ttf")), F / "pixelold.ttf")
shutil.copy(port / "vendor/fonts/fa-solid-900.otf", F / "fa.otf"); shutil.copy(port / "vendor/dv/dejavu-sans-ttf-2.37/ttf/DejaVuSans.ttf", F / "sans.ttf")
print(len(order), "scripts,", len(lines) - 1, "icons")
