"""Banner and icons from packaging/logo.png (pure python)."""
import zlib, struct, math
def rd(p):
    d = open(p, "rb").read(); i = 8; z = b""
    while i < len(d):
        n, t = struct.unpack(">I4s", d[i:i+8]); b = d[i+8:i+8+n]; i += 12 + n
        if t == b"IHDR": w, h, bd, ct, _, _, il = struct.unpack(">IIBBBBB", b); assert (bd, ct, il) == (8, 6, 0), "needs 8-bit RGBA"
        if t == b"IDAT": z += b
    r = zlib.decompress(z); st = w * 4; prev = bytearray(st); rows = []
    for y in range(h):
        f = r[y * (st + 1)]; l = bytearray(r[y * (st + 1) + 1:(y + 1) * (st + 1)])
        for x in range(st):
            a = l[x-4] if x > 3 else 0; b = prev[x]; c = prev[x-4] if x > 3 else 0
            if f == 1: v = a
            elif f == 2: v = b
            elif f == 3: v = (a + b) // 2
            elif f == 4: q = a + b - c; pa, pb, pc = abs(q-a), abs(q-b), abs(q-c); v = a if pa <= pb and pa <= pc else b if pb <= pc else c
            else: v = 0
            l[x] = l[x] + v & 255
        prev = l; rows.append([tuple(c * l[4*x+3] / 255 for c in l[4*x:4*x+3]) + (l[4*x+3],) for x in range(w)])
    return rows   # premultiplied
def wr(p, px):
    raw = b"".join(b"\0" + bytes(int(min(255, max(0, v)) + .5) for q in r for v in ((q[0]*255/q[3], q[1]*255/q[3], q[2]*255/q[3], q[3]) if q[3] > .5 else (0, 0, 0, 0))) for r in px)
    c = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    open(p, "wb").write(b"\x89PNG\r\n\x1a\n" + c(b"IHDR", struct.pack(">IIBBBBB", len(px[0]), len(px), 8, 6, 0, 0, 0)) + c(b"IDAT", zlib.compress(raw, 9)) + c(b"IEND", b""))
def axis(src, x0, x1, n):   # area weights for each output pixel
    k = (x1 - x0) / n; o = []
    for i in range(n):
        a, b = x0 + i * k, x0 + (i + 1) * k; o.append([(j, (min(b, j+1) - max(a, j)) / k) for j in range(max(0, math.floor(a)), min(src, math.ceil(b)))])
    return o
def place(src, x0, y0, x1, y1, W, H, dx, dy, w, h, bg=None):
    ax, ay = axis(len(src[0]), x0, x1, w), axis(len(src), y0, y1, h); out = [[bg or (0, 0, 0, 0)] * W for _ in range(H)]
    for j in range(h):
        for i in range(w):
            q = [sum(src[y][x][c] * u * v for y, v in ay[j] for x, u in ax[i]) for c in range(4)]; b = out[dy+j][dx+i]; out[dy+j][dx+i] = tuple(q[c] + b[c] * (1 - q[3] / 255) for c in range(4))
    return out
L = rd("packaging/logo.png")
wr("packaging/banner.png", place(L, 0, 0, 800, 190, 256, 128, 4, 34, 248, 59))
# The T alone: its right edge is hidden behind the A, so the clean left half is mirrored.
C = 77; T = [r[:C] + r[:C][::-1] for r in L]; BG = (255, 210, 155, 255)
wr("packaging/icon.png", place(T, 0, 8, 154, 182, 48, 48, 5, 3, 38, 42, BG))
wr("packaging/icon24.png", place(T, 0, 8, 154, 182, 24, 24, 2, 1, 20, 22, BG))
