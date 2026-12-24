"""QR code as PNG (pure python, versions 5 and 6: up to 134 characters). usage: make_qr.py text out.png [L|M|Q|H]"""
import sys, zlib, struct
BL = {5: {"L": (26, [108]), "M": (24, [43] * 2), "Q": (18, [15, 15, 16, 16]), "H": (22, [11, 11, 12, 12])}, 6: {"L": (18, [68] * 2), "M": (16, [27] * 4), "Q": (24, [19] * 4), "H": (28, [15] * 4)}}
EXP = [1] * 512
for i in range(1, 512): v = EXP[i-1] << 1; EXP[i] = v ^ 0x11d if v > 255 else v
LOG = {EXP[i]: i for i in range(255)}
mul = lambda a, b: EXP[LOG[a] + LOG[b]] if a and b else 0
def ecc(d, n):
    g = [1]
    for i in range(n): g = [a ^ mul(b, EXP[i]) for a, b in zip(g + [0], [0] + g)]
    r = list(d) + [0] * n
    for i in range(len(d)):
        k = r[i]
        for j in range(1, n + 1): r[i+j] ^= mul(g[j], k)
    return r[len(d):]
MASKS = [lambda y, x: (y+x) % 2, lambda y, x: y % 2, lambda y, x: x % 3, lambda y, x: (y+x) % 3, lambda y, x: (y//2+x//3) % 2, lambda y, x: y*x % 2 + y*x % 3, lambda y, x: (y*x % 2 + y*x % 3) % 2, lambda y, x: ((y+x) % 2 + y*x % 3) % 2]
def matrix(text, lv, ver, mask):
    t = text.encode(); n, bl = BL[ver][lv]; cap = sum(bl); b = "0100" + format(len(t), "08b") + "".join(format(c, "08b") for c in t)
    assert len(b) <= cap * 8, "text too long"
    b += "0" * min(4, cap * 8 - len(b)); b += "0" * (-len(b) % 8); d = [int(b[i:i+8], 2) for i in range(0, len(b), 8)]; d += [(0xec, 0x11)[i % 2] for i in range(cap - len(d))]
    B = []; p = 0
    for k in bl: B.append(d[p:p+k]); p += k
    E = [ecc(x, n) for x in B]; out = [x[i] for i in range(max(bl)) for x in B if i < len(x)] + [x[i] for i in range(n) for x in E]
    bits = "".join(format(c, "08b") for c in out) + "0" * 7; S = 17 + 4 * ver; m = [[None] * S for _ in range(S)]
    def finder(y, x):
        for i in range(-1, 8):
            for j in range(-1, 8):
                if 0 <= y+i < S and 0 <= x+j < S: r = max(abs(i-3), abs(j-3)); m[y+i][x+j] = int(r in (0, 1, 3))
    finder(0, 0); finder(0, S-7); finder(S-7, 0); a = S - 7
    for i in range(-2, 3):
        for j in range(-2, 3): m[a+i][a+j] = int(max(abs(i), abs(j)) != 1)
    for i in range(8, S-8): m[6][i] = m[i][6] = 1 - i % 2
    f = {"L": 1, "M": 0, "Q": 3, "H": 2}[lv] << 3 | mask; r = f << 10
    for i in range(14, 9, -1):
        if r >> i & 1: r ^= 0x537 << (i - 10)
    f = (f << 10 | r) ^ 0x5412; g = lambda i: f >> i & 1
    for i in range(6): m[i][8] = g(i); m[8][5-i] = g(9+i)
    m[7][8] = g(6); m[8][8] = g(7); m[8][7] = g(8)
    for i in range(8): m[8][S-1-i] = g(i)
    for i in range(7): m[S-7+i][8] = g(8+i)
    m[S-8][8] = 1; k = 0; x = S - 1; up = True
    while x > 0:
        if x == 6: x -= 1
        for y in (range(S-1, -1, -1) if up else range(S)):
            for c in (x, x-1):
                if m[y][c] is None: m[y][c] = int(bits[k]) ^ int(MASKS[mask](y, c) == 0); k += 1
        x -= 2; up = not up
    return m
def penalty(m):
    S = len(m); s = 0
    for L in m + [list(c) for c in zip(*m)]:
        t = "".join(map(str, L)); i = 0
        while i < S:
            j = i
            while j < S and L[j] == L[i]: j += 1
            if j - i > 4: s += j - i - 2
            i = j
        s += 40 * sum(t[i:i+11] in ("10111010000", "00001011101") for i in range(S - 10))
    s += 3 * sum(m[y][x] == m[y][x+1] == m[y+1][x] == m[y+1][x+1] for y in range(S-1) for x in range(S-1))
    return s + 10 * int(abs(sum(map(sum, m)) * 20 / S / S - 10))
def png(m, path, k=8, q=4):
    S = len(m) + 2 * q; px = lambda y, x: not (q <= y < S-q and q <= x < S-q and m[y-q][x-q]); rows = b""
    for y in range(S): t = "".join("01"[px(y, x)] * k for x in range(S)); rows += (b"\0" + int(t, 2).to_bytes(len(t) // 8, "big")) * k
    c = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + c(b"IHDR", struct.pack(">IIBBBBB", S*k, S*k, 1, 0, 0, 0, 0)) + c(b"IDAT", zlib.compress(rows, 9)) + c(b"IEND", b""))
if __name__ == "__main__":
    png(min((matrix(sys.argv[1], sys.argv[3] if len(sys.argv) > 3 else "M", 6, i) for i in range(8)), key=penalty), sys.argv[2])
