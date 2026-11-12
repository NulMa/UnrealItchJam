"""Procedural placeholder art for stage-2 boss "Malttugi" (talchum masked jester).
Matches the Nekormancer AniDoodle look: white 2px hand-wobbled lines on transparent,
256x256 frames, plus *_Fill twins (flood-filled silhouette) in RawAssets/Fills.
Run: py -3.12 gen_malttugi_art.py
Extra output: Malttugi_*_MaskFill.png (mask-only silhouette so the mask can be tinted red).
"""
import math, random
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

ROOT = r"C:/Dev/UnrealItchJam/RawAssets"
ANI = ROOT + "/AniDoodle/"
FIL = ROOT + "/Fills/"
CX = 128

# ---------------------------------------------------------------- geometry
def spline(pts, closed=False, n=8):
    P = [np.array(p, float) for p in pts]
    if closed:
        P = [P[-1]] + P + [P[0], P[1]]
    else:
        P = [P[0]] + P + [P[-1]]
    out = []
    for i in range(1, len(P) - 2):
        p0, p1, p2, p3 = P[i - 1], P[i], P[i + 1], P[i + 2]
        for k in range(n):
            t = k / n
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t
                              + (-p0 + 3 * p1 - 3 * p2 + p3) * t ** 3))
    if not closed:
        out.append(P[-2])
    return [tuple(p) for p in out]

def S(pts, layer="body", w=2, closed=False, smooth=True, n=8):
    p = spline(pts, closed, n) if smooth and len(pts) > 2 else list(pts)
    if closed and p[0] != p[-1]:
        p = p + [p[0]]
    return dict(pts=p, w=w, layer=layer)

def ell(cx, cy, rx, ry, a0=0, a1=2 * math.pi, n=24, rot=0):
    out = []
    for i in range(n + 1):
        t = a0 + (a1 - a0) * i / n
        x, y = rx * math.cos(t), ry * math.sin(t)
        out.append((cx + x * math.cos(rot) - y * math.sin(rot), cy + x * math.sin(rot) + y * math.cos(rot)))
    return out

def xf(strokes, rot=0.0, sc=(1, 1), tr=(0, 0), piv=(CX, 128)):
    c, s = math.cos(rot), math.sin(rot)
    res = []
    for st in strokes:
        pts = []
        for x, y in st["pts"]:
            x, y = (x - piv[0]) * sc[0], (y - piv[1]) * sc[1]
            pts.append((piv[0] + x * c - y * s + tr[0], piv[1] + x * s + y * c + tr[1]))
        d = dict(st); d["pts"] = pts; res.append(d)
    return res

def mirror(strokes, cx=CX):
    res = []
    for st in strokes:
        d = dict(st); d["pts"] = [(2 * cx - x, y) for x, y in st["pts"]]; res.append(d)
    return res

# ---------------------------------------------------------------- rendering
class Canvas:
    def __init__(self, seed, gt=None):
        self.gt = gt
        self.rng = random.Random(seed)
        self.line = Image.new("L", (256, 256), 0)
        self.mask = Image.new("L", (256, 256), 0)   # mask-only lines (for mask tint fill)
        self.d = ImageDraw.Draw(self.line)
        self.dm = ImageDraw.Draw(self.mask)

    def wob(self, pts, amp, drop):
        rng = self.rng
        ph1, ph2 = rng.uniform(0, 6.28), rng.uniform(0, 6.28)
        ph3, ph4 = rng.uniform(0, 6.28), rng.uniform(0, 6.28)
        res = []; L = 0
        # resample to ~4px
        rs = [pts[0]]
        for a, b in zip(pts, pts[1:]):
            dist = math.hypot(b[0] - a[0], b[1] - a[1])
            k = max(1, int(dist / 4))
            for i in range(1, k + 1):
                rs.append((a[0] + (b[0] - a[0]) * i / k, a[1] + (b[1] - a[1]) * i / k))
        for i, (x, y) in enumerate(rs):
            L = i * 4
            ox = amp * (math.sin(L / 9.0 + ph1) * 0.7 + math.sin(L / 3.7 + ph2) * 0.3) + rng.uniform(-.5, .5) * (0.6 + amp * .3)
            oy = amp * (math.sin(L / 8.0 + ph3) * 0.7 + math.sin(L / 4.1 + ph4) * 0.3) + rng.uniform(-.5, .5) * (0.6 + amp * .3)
            res.append((x + ox, y + oy))
        return res, drop

    def draw(self, strokes, amp=0.9, drop=0.0):
        for st in strokes:
            sp = st["pts"]
            if self.gt:
                k = self.gt
                sp = [(CX + (x - CX) * k, 8 + y * k) for x, y in sp]
            pts, _ = self.wob(sp, amp, drop)
            w = st["w"]
            for tgt in ([self.d, self.dm] if st["layer"] == "mask" else [self.d]):
                for a, b in zip(pts, pts[1:]):
                    if drop and self.rng.random() < drop:
                        continue
                    ia = (round(a[0]), round(a[1])); ib = (round(b[0]), round(b[1]))
                    tgt.line([ia, ib], fill=255, width=w)

    def scribble(self, cx, cy, r, n=6, amp=1.0, ry=None):
        rng = self.rng
        for _ in range(n):
            pts = []
            x, y = cx + rng.uniform(-r, r), cy + rng.uniform(-(ry or r), (ry or r))
            for _ in range(rng.randint(4, 8)):
                x += rng.uniform(-r * .6, r * .6); y += rng.uniform(-(ry or r) * .4, (ry or r) * .4)
                pts.append((x, y))
            self.draw([S(pts, n=5)], amp=amp)

    def lines(self):
        return np.array(self.line) > 0

    def maskl(self):
        return np.array(self.mask) > 0

def fill_of(lines):
    barrier = ndimage.binary_dilation(lines, iterations=1)
    pad = np.pad(~barrier, 1, constant_values=True)
    lab, _ = ndimage.label(pad)
    outside = lab == lab[0, 0]
    outside = outside[1:-1, 1:-1]
    return (~outside) | lines

# ---------------------------------------------------------------- Malttugi parts
def mask_outline(cracked=False, cx=CX, cy=92, rx=52, ry=55):
    pts = []
    N = 140
    for i in range(N):
        t = 2 * math.pi * i / N
        r = 1.0
        x = rx * math.cos(t) * (1 - 0.14 * max(0, math.sin(t)))
        y = ry * math.sin(t)
        if cracked and -0.55 < t - 2 * math.pi < 0.3 + 0 and t > math.pi:
            u = (t - 2 * math.pi + 0.55) / 0.85
            zig = 0.34 * (0.5 + 0.5 * math.sin(u * 3 * math.pi)) + 0.12
            if u < 0.08 or u > 0.92:
                zig = 0.04
            x *= (1 - zig); y *= (1 - zig)
        pts.append((cx + x, cy + y))
    return S(pts, "mask", 2, closed=True, smooth=False)

def mask_strokes(cracked=False, blink=False, mouth=0.0, cx=CX, cy=92):
    M = "mask"; st = []
    st.append(mask_outline(cracked, cx, cy))
    # forehead wrinkles
    for k, (dx, w) in enumerate([(-20, 20), (6, 22), (30, 12)]):
        yy = cy - 36 + k * 0
        st.append(S([(cx + dx - w / 2, yy + 2 + (k % 2) * 2), (cx + dx, yy - 1), (cx + dx + w / 2, yy + 2 + (k % 2) * 2)], M, 2))
    # eyebrows (thick)
    st.append(S([(cx - 42, cy - 12 - 6), (cx - 28, cy - 28), (cx - 8, cy - 22)], M, 4))
    st.append(S([(cx + 8, cy - 22), (cx + 28, cy - 28), (cx + 42, cy - 18)], M, 4))
    # eyes: slanted almonds with pupils
    for sgn in (-1, 1):
        ex = cx + sgn * 26; ey = cy - 4
        if blink:
            st.append(S([(ex - 14, ey + 1), (ex, ey + 7), (ex + 14, ey + 1)], M, 2))
        else:
            up = [(ex - 15, ey + 4 * sgn * -1 + 3), (ex - 4, ey - 7), (ex + 14, ey - 2 * sgn * -1 - 2)]
            lo = [(ex + 14, ey - 2 * sgn * -1 - 2), (ex + 2, ey + 8), (ex - 15, ey + 4 * sgn * -1 + 3)]
            st.append(S(up + lo[1:], M, 2, closed=False))
            st.append(S(ell(ex + sgn * 1, ey + 1, 4, 4, n=10), M, 2))
    # nose: huge bulb + nostrils + bridge
    st.append(S([(cx - 6, cy - 14), (cx - 7, cy + 4), (cx - 16, cy + 14), (cx - 14, cy + 28), (cx, cy + 32),
                 (cx + 14, cy + 28), (cx + 16, cy + 14), (cx + 7, cy + 4), (cx + 6, cy - 14)], M, 2))
    st.append(S(ell(cx - 6, cy + 24, 3.5, 3, n=8), M, 2))
    st.append(S(ell(cx + 6, cy + 24, 3.5, 3, n=8), M, 2))
    st.append(S([(cx - 9, cy + 14), (cx - 2, cy + 10)], M, 2))
    # cheeks
    for sgn in (-1, 1):
        st.append(S(ell(cx + sgn * 38, cy + 18, 9, 9, n=14), M, 2))
        st.append(S(ell(cx + sgn * 38, cy + 18, 3.5, 3.5, n=8), M, 2))
    # wide toothy grin
    o = mouth
    up = [(cx - 42, cy + 30), (cx - 20, cy + 40 + o * .3), (cx, cy + 43), (cx + 20, cy + 40 + o * .3), (cx + 42, cy + 30)]
    lo = [(cx - 38, cy + 36), (cx - 20, cy + 52 + o), (cx, cy + 57 + o), (cx + 20, cy + 52 + o), (cx + 38, cy + 36)]
    st.append(S(up, M, 2)); st.append(S(lo, M, 2))
    st.append(S([up[0], lo[0]], M, 2, smooth=False)); st.append(S([up[-1], lo[-1]], M, 2, smooth=False))
    for k in range(-4, 5):
        x = cx + k * 8.5
        yu = cy + 43 - abs(k) * 1.4 + (0 if abs(k) < 3 else 1)
        yl = cy + 57 + o - abs(k) * 2.4
        st.append(S([(x, yu + 1), (x, yl - 1)], M, 2, smooth=False))
    st.append(S([(cx - 38, cy + 41), (cx + 38, cy + 41)], M, 1, smooth=False)) if False else None
    st = [s for s in st if s]
    if cracked:
        # big jagged crack across face + chipped notch
        cr = [(cx - 6, cy - 54), (cx + 4, cy - 38), (cx - 6, cy - 26), (cx + 8, cy - 12), (cx + 2, cy + 0),
              (cx + 14, cy + 12)]
        st.append(S(cr, M, 2, smooth=False))
        st.append(S([(cx + 4, cy - 38), (cx + 20, cy - 34)], M, 2, smooth=False))
        st.append(S([(cx - 6, cy - 26), (cx - 20, cy - 22), (cx - 24, cy - 12)], M, 2, smooth=False))
        st.append(S([(cx + 2, cy + 0), (cx - 4, cy + 14)], M, 2, smooth=False))
        # second crack through jaw
        st.append(S([(cx - 30, cy + 44), (cx - 20, cy + 56), (cx - 26, cy + 64)], M, 2, smooth=False))
    return st

def hat_strokes(cx=CX, cy=92):
    H = "body"; st = []
    # black headband (wraps the forehead) + tall gat-like cap with brim
    st.append(S([(cx - 50, cy - 36), (cx - 26, cy - 46), (cx, cy - 50), (cx + 26, cy - 46), (cx + 50, cy - 36)], H, 2))
    st.append(S([(cx - 52, cy - 44), (cx - 26, cy - 54), (cx, cy - 58), (cx + 26, cy - 54), (cx + 52, cy - 44)], H, 2))
    st.append(S([(cx - 52, cy - 44), (cx - 50, cy - 36)], H, 2, smooth=False))
    st.append(S([(cx + 52, cy - 44), (cx + 50, cy - 36)], H, 2, smooth=False))
    # cap dome
    st.append(S([(cx - 36, cy - 52), (cx - 38, cy - 70), (cx - 30, cy - 80), (cx - 14, cy - 84), (cx + 14, cy - 84),
                 (cx + 30, cy - 80), (cx + 38, cy - 70), (cx + 36, cy - 52)], H, 2))
    # tassel / pom
    st.append(S([(cx, cy - 84), (cx - 2, cy - 90), (cx + 4, cy - 94)], H, 2))
    st.append(S(ell(cx + 5, cy - 96, 5, 4, n=10), H, 2))
    # headband ties dangling on right
    st.append(S([(cx + 50, cy - 38), (cx + 62, cy - 24), (cx + 58, cy - 10), (cx + 66, cy + 2)], H, 2))
    st.append(S([(cx + 50, cy - 36), (cx + 56, cy - 22), (cx + 50, cy - 8)], H, 2))
    return st

def body_strokes(sway=0.0, droop=0.0, squash=1.0):
    B = "body"; st = []
    # collar / jeogori with V neck, goreum ribbon
    st.append(S([(100, 148), (112, 158), (128, 172), (144, 158), (156, 148)], B, 2))
    st.append(S([(96, 150), (110, 164), (128, 178), (146, 164), (160, 150)], B, 2))
    st.append(S([(128, 172), (118, 184), (124, 196)], B, 2))
    st.append(S([(128, 172), (140, 182), (136, 198)], B, 2))
    # shoulders
    st.append(S([(96, 150), (76, 156), (58, 168)], B, 2))
    st.append(S([(160, 150), (180, 156), (198, 168)], B, 2))
    # long hansam sleeves (left, mirrored right with different sway)
    def sleeve(sg, sw):
        x0 = CX - sg * 70
        up = [(CX - sg * 58, 168), (CX - sg * 84, 156 + sw), (CX - sg * 112, 150 + sw * 1.5), (CX - sg * 120, 162 + sw)]
        # drooping bell shaped sleeve with long white cuff
        outline = [(CX - sg * 56, 168), (CX - sg * 62, 186 + droop), (CX - sg * 82, 194 + droop + sw), (CX - sg * 104, 190 + droop + sw * 1.5),
                   (CX - sg * 122, 178 + droop + sw * 1.5), (CX - sg * 124, 160 + sw * 1.5)]
        top = [(CX - sg * 56, 156), (CX - sg * 84, 144 + sw), (CX - sg * 112, 146 + sw * 1.5), (CX - sg * 124, 160 + sw * 1.5)]
        res = [S(top, B, 2), S(outline[:-1], B, 2)]
        # cuff stripe + folds
        res.append(S([(CX - sg * 112, 148 + sw * 1.5), (CX - sg * 106, 168 + sw), (CX - sg * 104, 190 + droop + sw * 1.5)], B, 2))
        res.append(S([(CX - sg * 84, 154 + sw), (CX - sg * 82, 174), (CX - sg * 80, 194 + droop + sw)], B, 1 if False else 2))
        res.append(S([(CX - sg * 68, 160), (CX - sg * 70, 176)], B, 2))
        res.append(S([(CX - sg * 56, 156), (CX - sg * 56, 168)], B, 2, smooth=False))
        return res
    # keep body inside y<=~200 like a bust; shift upward by clipping not needed
    st += sleeve(1, sway) + sleeve(-1, -sway * .6)
    return st

def compose_body(frame, cracked=False):
    c = Canvas(1000 + frame + (50 if cracked else 0), gt=0.86)
    bob = [0, 2, 0, -2][frame]; tilt = [0, 0.03, 0.0, -0.035][frame]
    blink = frame == 2
    mouth = [0, 2, 0, 3][frame]
    sway = [0, 3, 0, -3][frame]
    head = xf(hat_strokes() + mask_strokes(cracked, blink, mouth), rot=tilt, tr=(0, bob), piv=(CX, 160))
    body = body_strokes(sway=sway, droop=[0, 1, 0, 2][frame])
    c.draw(body); c.draw(head)
    return c

# --- hands with folding fans
def hand_strokes(frame, flip):
    """local 80x80 box; pivot of fan at (30,52). flip handled by caller mirror."""
    B = "body"; st = []
    px, py = 32, 52
    # sleeve trailing down-left from hand
    st.append(S([(px - 8, py + 4), (px - 22, py + 12), (px - 30, py + 26)], B, 2))
    st.append(S([(px + 6, py + 8), (px - 8, py + 22), (px - 14, py + 30)], B, 2))
    st.append(S([(px - 30, py + 26), (px - 24, py + 30), (px - 16, py + 30)], B, 2))
    st.append(S([(px - 18, py + 18), (px - 26, py + 27)], B, 2))    # fold
    st.append(S([(px - 9, py + 14), (px - 16, py + 20)], B, 2))
    # fist
    st.append(S(ell(px, py, 8, 7, n=14, rot=-0.5), B, 2))
    st.append(S([(px - 3, py - 6), (px - 2, py - 2)], B, 2))
    st.append(S([(px + 2, py - 7), (px + 3, py - 3)], B, 2))
    r = 38
    axis = math.radians(-58)
    if frame == 0:   # closed fan: long thin
        a = axis
        ux, uy = math.cos(a), math.sin(a)
        nx, ny = -uy, ux
        L = r
        p0 = (px + ux * 4, py + uy * 4)
        tip = (px + ux * L, py + uy * L)
        st.append(S([(p0[0] + nx * 3, p0[1] + ny * 3), (tip[0] + nx * 3.5, tip[1] + ny * 3.5), (tip[0] + ux * 4, tip[1] + uy * 4),
                     (tip[0] - nx * 3.5, tip[1] - ny * 3.5), (p0[0] - nx * 3, p0[1] - ny * 3)], B, 2, smooth=False))
        for t in (0.4, 0.55, 0.7, 0.85):
            q = (px + ux * L * t, py + uy * L * t)
            st.append(S([(q[0] + nx * 3, q[1] + ny * 3), (q[0] - nx * 3, q[1] - ny * 3)], B, 2, smooth=False))
    else:
        spread = {1: 34, 2: 150, 3: 126}[frame]
        ang0 = axis - math.radians(spread / 2) + (math.radians(-18) if frame == 3 else 0)
        ang1 = ang0 + math.radians(spread)
        rr = r if frame != 1 else r - 2
        # outer scalloped edge
        edge = []
        nr = {1: 4, 2: 8, 3: 8}[frame]
        for i in range(nr + 1):
            t = i / nr
            a = ang0 + (ang1 - ang0) * t
            edge.append((px + math.cos(a) * rr, py + math.sin(a) * rr))
        if frame == 1:
            st.append(S(edge, B, 2))
        else:
            for i in range(nr):
                a0 = ang0 + (ang1 - ang0) * i / nr; a1 = ang0 + (ang1 - ang0) * (i + 1) / nr
                st.append(S(ell(px, py, rr, rr, a0, a1, n=5), B, 2, smooth=False))
        # ribs
        for e in edge:
            st.append(S([(px + (e[0] - px) * .12, py + (e[1] - py) * .12), e], B, 2, smooth=False))
        # inner arc (paper band) and decoration
        inner = [(px + math.cos(ang0 + (ang1 - ang0) * i / 6) * rr * .55, py + math.sin(ang0 + (ang1 - ang0) * i / 6) * rr * .55) for i in range(7)]
        st.append(S(inner, B, 2))
        if frame >= 2:
            am = (ang0 + ang1) / 2
            st.append(S(ell(px + math.cos(am) * rr * .78, py + math.sin(am) * rr * .78, 5, 5, n=10), B, 2))
        if frame == 3:   # sweeping smear arcs
            for k, (rf, a_off) in enumerate([(1.12, 0.0), (1.25, -0.15), (1.0, 0.25)]):
                a0 = ang0 - math.radians(40 + k * 6); a1 = ang0 - math.radians(6 + k * 4)
                pts = [(px + math.cos(a) * rr * rf, py + math.sin(a) * rr * rf) for a in np.linspace(a0, a1, 6)]
                st.append(S(pts, B, 2))
    return st

def compose_hand(frame, which):
    c = Canvas(2000 + frame + (10 if which == "B" else 0))
    st = xf(hand_strokes(frame, which == "B"), sc=(1.35, 1.35), piv=(32, 52), tr=(0, -4))
    if which == "A":
        st = [dict(s, pts=[(x + 4, y + 82) for x, y in s["pts"]]) for s in st]
    else:
        st = mirror(st, 40)  # mirror within local box
        st = [dict(s, pts=[(x + 172, y + 36) for x, y in s["pts"]]) for s in st]
    c.draw(st, amp=0.5)
    return c

# --- mask shard projectile
def shard_strokes(rot, cx=66, cy=221):
    M = "mask"
    # jagged piece of the mask (eye + brow + chip of grin), ~64px
    outline = [(-30, -16), (-12, -30), (6, -22), (24, -28), (30, -6), (20, 6), (28, 20), (8, 14), (0, 28), (-14, 12), (-22, 20), (-34, 2)]
    st = [S(outline, M, 2, closed=True, smooth=False)]
    st.append(S([(-24, -8), (-14, -14), (-4, -8)], M, 4))                  # brow
    st.append(S(ell(-8, 0, 7, 4, n=10, rot=-0.3), M, 2))                    # eye
    st.append(S(ell(-8, 0, 2, 2, n=6), M, 2))
    st.append(S([(8, -10), (14, 2), (10, 6)], M, 2, smooth=False))        # nose edge
    st.append(S([(12, 4), (22, 8)], M, 2, smooth=False))                    # teeth
    st.append(S([(16, 2), (16, 12)], M, 2, smooth=False))
    st.append(S([(22, 6), (22, 14)], M, 2, smooth=False))
    r = []
    c, s = math.cos(rot), math.sin(rot)
    for t in st:
        r.append(dict(t, pts=[(cx + x * c - y * s, cy + x * s + y * c) for x, y in t["pts"]]))
    return r

def compose_shard(frame):
    c = Canvas(3000 + frame)
    c.draw(shard_strokes(frame * math.pi / 2 + 0.2), amp=0.5)
    return c

# --- death sequence
def compose_dead(frame):
    c = Canvas(4000 + frame, gt=0.86)
    if frame == 0:
        head = xf(hat_strokes() + mask_strokes(True, False, 4), rot=-0.06, tr=(-2, 4), piv=(CX, 160))
        c.draw(body_strokes(sway=-3, droop=3)); c.draw(head)
    elif frame == 1:
        # mask pops off and tumbles; hat tilts; body slumps
        mk = xf(mask_strokes(True, True, 6), rot=0.5, tr=(30, 12), sc=(0.92, 0.92), piv=(CX, 92))
        hat = xf(hat_strokes(), rot=-0.45, tr=(-30, 34), piv=(CX, 150))
        body = xf(body_strokes(sway=-4, droop=8), sc=(1, 0.9), tr=(0, 14), piv=(CX, 150))
        c.draw(body); c.draw(hat); c.draw(mk)
    elif frame == 2:
        mk = xf(mask_strokes(True, True, 0), rot=1.2, tr=(26, 66), sc=(0.8, 0.8), piv=(CX, 92))
        hat = xf(hat_strokes(), rot=-0.9, tr=(-52, 62), sc=(0.8, .8), piv=(CX, 150))
        body = xf(body_strokes(sway=-6, droop=14), sc=(1, 0.72), tr=(0, 38), piv=(CX, 150))
        c.draw(body, amp=1.6, drop=0.06); c.draw(hat, amp=1.6, drop=0.06); c.draw(mk, amp=1.4, drop=0.06)
        c.scribble(128, 150, 40, 3, amp=1.5, ry=14)
    elif frame == 3:
        mk = xf(mask_strokes(True, True, 0), rot=1.6, tr=(30, 72), sc=(0.7, 0.7), piv=(CX, 92))
        body = xf(body_strokes(sway=-6, droop=16), sc=(0.9, 0.55), tr=(0, 60), piv=(CX, 150))
        c.draw(body, amp=2.4, drop=0.25); c.draw(mk, amp=2.0, drop=0.2)
        c.scribble(120, 145, 46, 7, amp=2.2, ry=14)
    else:
        mk = xf(mask_strokes(True, True, 0), rot=1.6, tr=(30, 78), sc=(0.5, 0.5), piv=(CX, 92))
        c.draw(mk, amp=2.5, drop=0.35)
        c.scribble(124, 140, 40, 9, amp=3.0, ry=10)
        c.scribble(140, 130, 26, 5, amp=3.0, ry=8)
    return c

# ---------------------------------------------------------------- output
def sheet(canvases, name, alphas=None):
    n = len(canvases)
    W = 256 * n
    line = Image.new("RGBA", (W, 256), (0, 0, 0, 0))
    fill = Image.new("RGBA", (W, 256), (0, 0, 0, 0))
    mfill = Image.new("RGBA", (W, 256), (0, 0, 0, 0))
    for i, c in enumerate(canvases):
        a = 255 if not alphas else alphas[i]
        L = c.lines()
        F = fill_of(L)
        ML = c.maskl()
        MF = fill_of(ML) if ML.any() else ML
        for img, arr in ((line, L), (fill, F), (mfill, MF)):
            rgba = np.zeros((256, 256, 4), np.uint8)
            rgba[arr] = (255, 255, 255, a if img is not fill else a)
            img.paste(Image.fromarray(rgba, "RGBA"), (i * 256, 0))
    line.save(ANI + name + ".png")
    fill.save(FIL + name + "_Fill.png")
    if any(c.maskl().any() for c in canvases):
        mfill.save(FIL + name + "_MaskFill.png")
    return line, fill, mfill

def preview(parts):
    rows = []
    for line, fill, mfill in parts:
        W = line.size[0]
        bg = Image.new("RGBA", (W, 256), (28, 28, 38, 255))
        f = fill.copy()
        fa = np.array(f); fa[..., :3] = (70, 70, 85); f = Image.fromarray(fa)
        bg.alpha_composite(f)
        mf = np.array(mfill); m = mf[..., 3] > 0
        mf[m] = (205, 45, 40, 255); bg.alpha_composite(Image.fromarray(mf))
        bg.alpha_composite(line)
        rows.append(bg)
    W = max(r.size[0] for r in rows)
    out = Image.new("RGBA", (W, 256 * len(rows)), (28, 28, 38, 255))
    for i, r in enumerate(rows):
        out.paste(r, (0, 256 * i))
    # small-size test strip: body frame 0 at 1/3 scale
    small = rows[0].crop((0, 0, 256, 256)).resize((85, 85), Image.NEAREST)
    out.paste(small, (W - 100, 256 * len(rows) - 100 if False else 8))
    out.convert("RGB").save(ANI + "_malttugi_preview.png")

if __name__ == "__main__":
    parts = []
    parts.append(sheet([compose_body(i) for i in range(4)], "Malttugi_Body"))
    parts.append(sheet([compose_body(i, True) for i in range(4)], "Malttugi_BodyCrack"))
    parts.append(sheet([compose_hand(i, "A") for i in range(4)], "Malttugi_HandA"))
    parts.append(sheet([compose_hand(i, "B") for i in range(4)], "Malttugi_HandB"))
    parts.append(sheet([compose_shard(i) for i in range(4)], "Malttugi_Mask"))
    parts.append(sheet([compose_dead(i) for i in range(5)], "Malttugi_Dead", alphas=[255, 255, 201, 138, 105]))
    preview(parts)
    print("done")
