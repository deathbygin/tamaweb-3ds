"""Compares element geometry dumps (port vs. browser)."""
import sys, re, collections
def load(p):
    o = collections.OrderedDict(); k = None
    for l in open(p, encoding="utf8", errors="replace"):
        l = l.rstrip("\n")
        if l.startswith("@@"): k = l[2:]; o[k] = []
        elif k and re.match(r"^ *(br\.|div\.tab-content\|)", l): pass   # browsers report line-box rects for these; not drawn
        elif k and re.match(r"^ *[a-z0-9-]+\.[^|]*\|.*\|-?[\d.,-]+$", l): o[k].append(l.replace(".scrollable-indicator", "").lstrip())
        elif k and "|" not in l: pass
    return o
a, b = load(sys.argv[1]), load(sys.argv[2]); lim = float(sys.argv[3]) if len(sys.argv) > 3 else 2; show = int(sys.argv[4]) if len(sys.argv) > 4 else 6
tot = bad = 0
for k in b:
    if k not in a: print("missing", k); continue
    A, B = a[k], b[k]; ka = [l.rsplit("|", 1)[0].split("|")[0] for l in A]; kb = [l.rsplit("|", 1)[0].split("|")[0] for l in B]
    n = 0; out = []
    if ka != kb:
        for i, (x, y) in enumerate(zip(ka + [""] * 5, kb + [""] * 5)):
            if x != y: out.append(f"   structure differs at {i}: port={x!r} ref={y!r} ({len(ka)} vs {len(kb)})"); break
    for x, y in zip(A, B):
        if x.split("|")[0] != y.split("|")[0]: break
        ga, gb = [list(map(float, l.rsplit("|", 1)[1].split(","))) for l in (x, y)]; tot += 1
        if max(abs(p - q) for p, q in zip(ga, gb)) > lim: n += 1; bad += 1; out.append(f"   {x.strip()}   ref {y.rsplit('|',1)[1]}")
    print(f"{k}: {len(A)} els, {n} off"); print("\n".join(out[:show])) if out else None
print(f"total {tot}, off {bad}")
