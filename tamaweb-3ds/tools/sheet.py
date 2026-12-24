"""Contact sheet of host screenshots (pure python PNG)."""
import sys, zlib, struct
def rd(p):
    d = open(p, "rb").read(); i = 8; z = b""; 
    while i < len(d):
        n, t = struct.unpack(">I4s", d[i:i+8]); b = d[i+8:i+8+n]; i += 12 + n
        if t == b"IHDR": w, h, bd, ct = struct.unpack(">IIBB", b[:10])
        if t == b"IDAT": z += b
    c = {2: 3, 6: 4}[ct]; r = zlib.decompress(z); st = w * c; prev = bytearray(st); rows = []
    for y in range(h):
        f = r[y * (st + 1)]; l = bytearray(r[y * (st + 1) + 1:(y + 1) * (st + 1)])
        for x in range(st):
            a = l[x - c] if x >= c else 0; b = prev[x]; q = prev[x - c] if x >= c else 0
            if f == 1: l[x] = (l[x] + a) & 255
            elif f == 2: l[x] = (l[x] + b) & 255
            elif f == 3: l[x] = (l[x] + (a + b) // 2) & 255
            elif f == 4:
                e = a + b - q; pa, pb, pc = abs(e - a), abs(e - b), abs(e - q); l[x] = (l[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else q)) & 255
        rows.append(l); prev = l
    return w, h, [bytes(b for i in range(0, st, c) for b in l[i:i+3]) for l in rows]
out = sys.argv[1]; x0, y0, x1, y1 = map(int, sys.argv[2].split(",")); cols = int(sys.argv[3]); fs = sys.argv[4:]
W, H = x1 - x0, y1 - y0; rows = -(-len(fs) // cols); img = [bytearray(b"\x20" * ((W + 4) * cols * 3)) for _ in range((H + 4) * rows)]
for i, f in enumerate(fs):
    w, h, r = rd(f); cx, cy = i % cols * (W + 4), i // cols * (H + 4)
    for y in range(H):
        if y0 + y < h: s = r[y0 + y][x0 * 3:x1 * 3]; img[cy + y][cx * 3:cx * 3 + len(s)] = s
ch = lambda t, b: struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
open(out, "wb").write(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", (W + 4) * cols, len(img), 8, 2, 0, 0, 0)) + ch(b"IDAT", zlib.compress(b"".join(b"\0" + bytes(l) for l in img))) + ch(b"IEND", b""))
