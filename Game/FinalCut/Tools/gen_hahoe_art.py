"""Stage-2 boss "Hahoe" (Yangban mask of the Hahoe byeolsingut talnori) — same procedural doodle method as
gen_malttugi_art.py (user approved making the Hahoe boss this way, 11/13). Reuses its renderer, body,
fan hands, shard and death layout; only the mask and headwear are replaced.
Yangban mask traits: wide forehead with long arched wrinkles, raised thin brows, crescent "smiling" eye slits,
deep smile folds, long nose, wide grin and a SEPARATE hinged chin tied on with cords (it flaps when he laughs);
worn with a black horsehair gat (wide brim, tall crown) for a readable Joseon silhouette.
Run: py -3.12 gen_hahoe_art.py  ->  RawAssets/AniDoodle/Hahoe_*.png + RawAssets/Fills/Hahoe_*_Fill.png
"""
import math, sys, importlib.util
from PIL import Image
spec = importlib.util.spec_from_file_location("malt", r"C:/Dev/UnrealItchJam/Game/FinalCut/Tools/gen_malttugi_art.py")
M = importlib.util.module_from_spec(spec); spec.loader.exec_module(M)
S, ell, CX = M.S, M.ell, M.CX

def mask_outline(cracked=False, cx=CX, cy=92, rx=54, ry=50):
    pts = []
    N = 140
    for i in range(N):
        t = 2 * math.pi * i / N
        x = rx * math.cos(t) * (1 - 0.10 * max(0, math.sin(t)))   # slightly narrower toward the (upper) chin line
        y = ry * math.sin(t) * (0.92 if math.sin(t) > 0 else 1.0)
        if cracked and math.pi * 1.55 < t < math.pi * 1.85:
            u = (t - math.pi * 1.55) / (math.pi * 0.30)
            zig = 0.28 * (0.5 + 0.5 * math.sin(u * 3 * math.pi)) + 0.10
            if u < 0.1 or u > 0.9: zig = 0.03
            x *= (1 - zig); y *= (1 - zig)
        pts.append((cx + x, cy - 6 + y))
    return S(pts, "mask", 2, closed=True, smooth=False)

def chin_strokes(cx=CX, cy=92, open_=0.0, cracked=False):
    """Separate chin piece hanging below the mouth, tied by cords (open_ = how far it drops)."""
    Mk = "mask"; st = []
    y0 = cy + 44 + open_
    pts = [(cx - 34, y0), (cx - 26, y0 + 14), (cx - 10, y0 + 22), (cx + 10, y0 + 22), (cx + 26, y0 + 14), (cx + 34, y0)]
    st.append(S(pts, Mk, 2))
    st.append(S([(cx - 34, y0), (cx - 16, y0 + 3), (cx + 16, y0 + 3), (cx + 34, y0)], Mk, 2))
    st.append(S([(cx - 12, y0 + 12), (cx, y0 + 15), (cx + 12, y0 + 12)], Mk, 2))       # chin dimple
    for sg in (-1, 1):                                                                   # tie cords
        st.append(S([(cx + sg * 36, cy + 34), (cx + sg * 37, (cy + 34 + y0) / 2), (cx + sg * 33, y0 + 1)], Mk, 1 if open_ < 1 else 2))
    if cracked:
        st.append(S([(cx + 8, y0 + 2), (cx + 4, y0 + 10), (cx + 10, y0 + 18)], Mk, 2, smooth=False))
    return st

def mask_strokes(cracked=False, blink=False, mouth=0.0, cx=CX, cy=92):
    Mk = "mask"; st = [mask_outline(cracked, cx, cy)]
    # long arched forehead wrinkles (the Yangban's signature)
    for k in range(3):
        yy = cy - 44 + k * 7
        w = 34 - k * 5
        st.append(S([(cx - w, yy + 5), (cx - w * 0.4, yy - 1), (cx + w * 0.4, yy - 1), (cx + w, yy + 5)], Mk, 2))
    # raised thin brows
    st.append(S([(cx - 44, cy - 16), (cx - 30, cy - 27), (cx - 12, cy - 22)], Mk, 2))
    st.append(S([(cx + 12, cy - 22), (cx + 30, cy - 27), (cx + 44, cy - 16)], Mk, 2))
    # crescent smiling eye slits (curve up = smiling), crow's feet
    for sg in (-1, 1):
        ex, ey = cx + sg * 25, cy - 6
        if blink:
            st.append(S([(ex - 14, ey), (ex, ey - 3), (ex + 14, ey)], Mk, 2))
        else:
            st.append(S([(ex - 15, ey + 2), (ex - 6, ey - 7), (ex + 6, ey - 7), (ex + 15, ey + 2)], Mk, 2))
            st.append(S([(ex - 13, ey + 2), (ex, ey - 2), (ex + 13, ey + 2)], Mk, 2))
        st.append(S([(cx + sg * 42, cy - 4), (cx + sg * 49, cy - 8)], Mk, 1 if False else 2, smooth=False))
        st.append(S([(cx + sg * 42, cy + 0), (cx + sg * 50, cy + 0)], Mk, 2, smooth=False))
    # long nose with flared tip
    st.append(S([(cx - 4, cy - 14), (cx - 6, cy + 6), (cx - 12, cy + 16), (cx - 6, cy + 20), (cx, cy + 18),
                 (cx + 6, cy + 20), (cx + 12, cy + 16), (cx + 6, cy + 6), (cx + 4, cy - 14)], Mk, 2))
    # deep smile folds from the nose to the mouth corners
    for sg in (-1, 1):
        st.append(S([(cx + sg * 16, cy + 10), (cx + sg * 30, cy + 22), (cx + sg * 38, cy + 32)], Mk, 2))
        st.append(S(ell(cx + sg * 36, cy + 12, 7, 6, n=12), Mk, 2))                     # round cheekbones
    # wide grinning upper lip (the lower jaw is the separate chin)
    o = mouth
    st.append(S([(cx - 38, cy + 30), (cx - 20, cy + 38), (cx, cy + 40), (cx + 20, cy + 38), (cx + 38, cy + 30)], Mk, 2))
    st.append(S([(cx - 32, cy + 34), (cx - 14, cy + 42 + o * .3), (cx + 14, cy + 42 + o * .3), (cx + 32, cy + 34)], Mk, 2))
    st += chin_strokes(cx, cy, open_=mouth * 1.2, cracked=cracked)
    if cracked:
        cr = [(cx - 10, cy - 58), (cx - 2, cy - 44), (cx - 12, cy - 30), (cx + 2, cy - 16), (cx - 4, cy - 2), (cx + 8, cy + 10)]
        st.append(S(cr, Mk, 2, smooth=False))
        st.append(S([(cx - 2, cy - 44), (cx + 16, cy - 40)], Mk, 2, smooth=False))
        st.append(S([(cx - 12, cy - 30), (cx - 26, cy - 26)], Mk, 2, smooth=False))
    return st

def hat_strokes(cx=CX, cy=92):
    """Black gat: very wide flat brim + tall flat-topped crown, chin strap down the sides."""
    H = "body"; st = []
    by = cy - 50
    st.append(S(ell(cx, by, 92, 9, n=40), H, 2))                                         # brim
    st.append(S([(cx - 30, by - 2), (cx - 28, by - 34), (cx - 24, by - 40), (cx + 24, by - 40), (cx + 28, by - 34), (cx + 30, by - 2)], H, 2))
    st.append(S(ell(cx, by - 40, 24, 4, n=20), H, 2))                                    # crown top
    st.append(S([(cx - 30, by - 8), (cx + 30, by - 8)], H, 2))                           # hat band
    for sg in (-1, 1):                                                                   # strap
        st.append(S([(cx + sg * 56, by + 4), (cx + sg * 58, cy + 10), (cx + sg * 52, cy + 40)], H, 1 if False else 2))
    return st

M.mask_strokes = mask_strokes
M.hat_strokes = hat_strokes

if __name__ == "__main__":
    parts = []
    parts.append(M.sheet([M.compose_body(i) for i in range(4)], "Hahoe_Body"))
    parts.append(M.sheet([M.compose_body(i, True) for i in range(4)], "Hahoe_BodyCrack"))
    parts.append(M.sheet([M.compose_hand(i, "A") for i in range(4)], "Hahoe_HandA"))
    parts.append(M.sheet([M.compose_hand(i, "B") for i in range(4)], "Hahoe_HandB"))
    parts.append(M.sheet([M.compose_shard(i) for i in range(4)], "Hahoe_Mask"))
    parts.append(M.sheet([M.compose_dead(i) for i in range(5)], "Hahoe_Dead", alphas=[255, 255, 201, 138, 105]))
    M.preview(parts)
    import shutil
    shutil.move(M.ANI + "_malttugi_preview.png", M.ANI + "_hahoe_preview.png")
    print("done")
