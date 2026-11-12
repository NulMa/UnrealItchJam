"""Synthesized Korean percussion SFX + gutgeori BGM loop (no samples, license-clean).
Run: py -3.12 gen_kor_audio.py   -> C:/Dev/UnrealItchJam/RawAssets/Audio2/
"""
import os, wave
import numpy as np
from scipy import signal

SR = 44100
OUT = r"C:/Dev/UnrealItchJam/RawAssets/Audio2/"
os.makedirs(OUT, exist_ok=True)
PEAK = 10 ** (-1 / 20)
rng = np.random.default_rng(20261113)

def T(dur):
    return np.arange(int(dur * SR)) / SR

def bp(x, lo, hi, order=2):
    sos = signal.butter(order, [lo, hi], btype="band", fs=SR, output="sos")
    return signal.sosfilt(sos, x)

def lp(x, f, order=2):
    return signal.sosfilt(signal.butter(order, f, btype="low", fs=SR, output="sos"), x)

def hp(x, f, order=2):
    return signal.sosfilt(signal.butter(order, f, btype="high", fs=SR, output="sos"), x)

def noise(n):
    return rng.standard_normal(n)

def membrane(dur, f0, drop, drop_t, ratios, amps, decays, tilt=0.0):
    t = T(dur)
    f = f0 * (1 + drop * np.exp(-t / drop_t))
    ph = 2 * np.pi * np.cumsum(f) / SR
    y = np.zeros_like(t)
    for r, a, d in zip(ratios, amps, decays):
        y += a * np.sin(r * ph + rng.uniform(0, 6.28) * 0) * np.exp(-t / d)
    return y

def metal(dur, f0, ratios, amps, decays, beat):
    t = T(dur)
    y = np.zeros_like(t)
    for r, a, d, b in zip(ratios, amps, decays, beat):
        p1, p2 = rng.uniform(0, 6.28, 2)
        # two close partials -> amplitude beating (inharmonic, shimmering)
        y += a * np.exp(-t / d) * (np.sin(2 * np.pi * r * f0 * t + p1) + 0.8 * np.sin(2 * np.pi * (r * f0 + b) * t + p2))
    return y

def fade_out(y, ms):
    n = int(ms * SR / 1000)
    y = y.copy()
    y[-n:] *= 0.5 * (1 + np.cos(np.linspace(0, np.pi, n)))
    return y

def fade_in(y, ms):
    n = max(1, int(ms * SR / 1000))
    y = y.copy()
    y[:n] *= np.linspace(0, 1, n)
    return y

def norm(y, peak=PEAK):
    return y / np.max(np.abs(y)) * peak

# ------------------------------------------------------------ instruments (unit-level, un-normalised)
def kung(dur=0.4):
    """janggu left (large, low) head: thump with pitch drop."""
    t = T(dur)
    body = membrane(dur, 78, 0.9, 0.035, [1, 1.59, 2.14, 2.65], [1.0, .45, .22, .12], [.11, .07, .05, .035])
    thump = lp(noise(len(t)), 500) * np.exp(-t / 0.012) * 0.8
    skin = bp(noise(len(t)), 120, 700) * np.exp(-t / 0.05) * 0.25
    return fade_out(fade_in(body + thump + skin, 0.5), 60)

def deok(dur=0.15):
    """janggu right (small, high) head struck with the thin stick: dry crack."""
    t = T(dur)
    crack = bp(noise(len(t)), 1800, 7000) * np.exp(-t / 0.006)
    tone = membrane(dur, 330, 0.25, 0.01, [1, 1.59, 2.3], [1.0, .5, .3], [.03, .02, .012])
    rim = bp(noise(len(t)), 500, 1500) * np.exp(-t / 0.02) * 0.35
    return fade_out(fade_in(crack * 0.8 + tone * 0.9 + rim, 0.3), 25)

def deong(dur=0.5):
    """both heads: low head boom + high head ring (the right head stick/palm slap)."""
    t = T(dur)
    low = kung(dur)
    hi = membrane(dur, 235, 0.15, 0.02, [1, 1.59, 2.14], [1.0, .45, .25], [.13, .08, .05])
    slap = bp(noise(len(t)), 900, 5000) * np.exp(-t / 0.008)
    y = low * 0.95 + (hi * 0.5 + slap * 0.45)
    return fade_out(fade_in(y, 0.4), 90)

def kkwaenggwari(dur=0.6):
    r = [1, 1.52, 2.18, 2.9, 3.72, 4.9, 6.1]
    a = [1.0, .7, .6, .42, .3, .2, .12]
    d = [.20, .14, .11, .08, .06, .045, .03]
    b = [2.3, 3.1, 4.4, 5.2, 6.5, 8.0, 9.0]
    y = metal(dur, 1180, r, a, d, b)
    t = T(dur)
    y += hp(noise(len(t)), 3000) * np.exp(-t / 0.004) * 1.6
    y += bp(noise(len(t)), 800, 3000) * np.exp(-t / 0.02) * 0.4
    return fade_out(fade_in(y, 0.2), 120)

def buk(dur=0.6):
    t = T(dur)
    body = membrane(dur, 58, 0.8, 0.06, [1, 1.59, 2.14, 2.3, 2.65], [1.0, .55, .35, .25, .15], [.22, .15, .1, .08, .06])
    slap = bp(noise(len(t)), 150, 1400) * np.exp(-t / 0.018) * 0.7
    thump = lp(noise(len(t)), 300) * np.exp(-t / 0.02) * 0.6
    return fade_out(fade_in(body + slap + thump, 0.6), 160)

def jing(dur=3.0):
    t = T(dur)
    r = [1, 1.47, 1.93, 2.54, 3.12, 4.18, 5.4, 6.9]
    a = [1.0, .8, .7, .5, .4, .3, .2, .12]
    d = [1.5, 1.2, 1.0, .75, .55, .4, .3, .2]
    b = [0.9, 1.4, 1.9, 2.6, 3.3, 4.2, 5.0, 6.3]
    y = metal(dur, 104, r, a, d, b)
    # slow shimmer swell as upper modes bloom after the strike
    swell = 1 - np.exp(-t / 0.09)
    y = y * (0.55 + 0.45 * swell)
    y += lp(noise(len(t)), 900) * np.exp(-t / 0.03) * 0.9
    y += bp(noise(len(t)), 1500, 5000) * np.exp(-t / 0.05) * 0.18
    return fade_out(fade_in(y, 1.5), 600)

def write_wav(path, x):
    x = x if x.ndim == 2 else x[:, None]
    data = (np.clip(x, -1, 1) * 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(data.shape[1]); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes(data.tobytes())

# ------------------------------------------------------------ SFX files
sfx = {}
sfx["kor_janggu_deong"] = deong()
sfx["kor_janggu_kung"] = kung()
sfx["kor_janggu_ta"] = deok()
sfx["kor_kkwaenggwari"] = kkwaenggwari()
sfx["kor_buk"] = buk()
sfx["kor_jing"] = jing()
cache = {}
for k, v in sfx.items():
    y = norm(v)
    cache[k] = y
    write_wav(OUT + k + ".wav", y)

# ------------------------------------------------------------ BGM: gutgeori 12/8, 80 BPM
CYC = 3.0                  # 4 dotted quarters
EIGHTH = CYC / 12.0        # 0.25 s
NCYC = 8
N = int(round(NCYC * CYC * SR))      # exact loop length in samples
tail_pad = int(4.0 * SR)

# pattern per cycle: (eighth index, instrument, velocity)
JANG = [(0, "deong", 1.0), (2, "ta", .55), (3, "kung", .8), (5, "ta", .6), (6, "kung", .85), (8, "ta", .6),
        (9, "kung", .75), (10, "ta", .45), (11, "ta", .6)]
BUK = [(0, 1.0), (6, .75), (9, .45)]
KKW = [(0, 1.0), (3, .5), (6, .7), (9, .5), (11, .3)]

def place(buf, x, start_s, gain, pan):
    """add mono event x into stereo circular buffer buf at start_s with equal-power pan."""
    s = int(round(start_s * SR))
    th = (pan + 1) * np.pi / 4
    gl, gr = np.cos(th) * gain, np.sin(th) * gain
    idx = (s + np.arange(len(x))) % len(buf)
    np.add.at(buf[:, 0], idx, x * gl)
    np.add.at(buf[:, 1], idx, x * gr)

dry = np.zeros((N, 2))
raw = {"deong": cache["kor_janggu_deong"], "kung": cache["kor_janggu_kung"], "ta": cache["kor_janggu_ta"]}
for c in range(NCYC):
    t0 = c * CYC
    for (i, name, v) in JANG:
        jit = rng.normal(0, 0.006) if i != 0 else rng.normal(0, 0.003)
        vel = v * rng.uniform(0.88, 1.08)
        place(dry, raw[name], (t0 + i * EIGHTH + jit) % (N / SR), 0.55 * vel, -0.25)
    for (i, v) in BUK:
        place(dry, cache["kor_buk"], (t0 + i * EIGHTH + rng.normal(0, 0.007)) % (N / SR), 0.5 * v * rng.uniform(.9, 1.07), 0.05)
    for (i, v) in KKW:
        place(dry, cache["kor_kkwaenggwari"], (t0 + i * EIGHTH + rng.normal(0, 0.006)) % (N / SR), 0.22 * v * rng.uniform(.85, 1.08), 0.3)
    if c % 4 == 0:
        place(dry, cache["kor_jing"], t0, 0.5, 0.0)

# --- quiet reedy melody (taepyeongso-ish) + drone, rendered circularly
def reed(freq_a, freq_b, dur, vel=1.0):
    t = T(dur)
    f = np.interp(t, [0, min(0.09, dur / 2), dur], [freq_a, freq_b, freq_b])
    vib = 1 + 0.012 * np.sin(2 * np.pi * 5.3 * t) * np.clip(t / 0.4, 0, 1)
    ph = 2 * np.pi * np.cumsum(f * vib) / SR
    y = np.zeros_like(t)
    for h in range(1, 14):
        y += np.sin(h * ph) / h ** 0.85 * (1.0 if h % 2 else 0.7)    # oboe-like, nasal
    y = bp(y, 400, 3500)
    y += 0.15 * bp(noise(len(t)), 1500, 4000) * np.clip(t / 0.05, 0, 1)   # breathy
    att = np.clip(t / 0.06, 0, 1)
    rel = np.clip((dur - t) / 0.25, 0, 1)
    return y * att * rel * vel

D4, F4, G4, A4, C5, D5 = 293.66, 349.23, 392.0, 440.0, 523.25, 587.33
# (cycle, start in eighths, length in eighths, from_hz, to_hz) - sparse phrase over 8 cycles, gyemyeonjo-ish
phrase = [
    (0, 3, 6, A4, A4), (0, 9, 3, G4, F4),
    (1, 0, 9, D4, D4), (1, 9, 3, F4, G4),
    (2, 0, 6, A4, A4), (2, 6, 3, C5, C5), (2, 9, 3, A4, G4),
    (3, 0, 12, F4, D4),
    (4, 3, 6, D5, D5), (4, 9, 3, C5, A4),
    (5, 0, 6, A4, G4), (5, 6, 6, F4, F4),
    (6, 0, 3, G4, A4), (6, 3, 6, C5, C5), (6, 9, 3, A4, A4),
    (7, 0, 10, G4, F4),
]
mel = np.zeros((N, 2))
for (c, s8, l8, fa, fb) in phrase:
    st = c * CYC + s8 * EIGHTH + rng.normal(0, 0.01)
    x = reed(fa, fb, l8 * EIGHTH - 0.03, rng.uniform(.9, 1.05))
    x = x / np.max(np.abs(x))
    place(mel, x, st % (N / SR), 0.085, 0.45)
# drone: D2 + A2 with slow beating (exact integer cycles over loop so it is seamless)
t = np.arange(N) / SR
L = N / SR
def loopfreq(f):   # snap to integer number of cycles in the loop
    return round(f * L) / L
dr = (np.sin(2 * np.pi * loopfreq(73.42) * t) + 0.5 * np.sin(2 * np.pi * loopfreq(73.9) * t)
      + 0.35 * np.sin(2 * np.pi * loopfreq(110.0) * t) + 0.12 * np.sin(2 * np.pi * loopfreq(146.8) * t)) * 0.03
dr *= 1 + 0.15 * np.sin(2 * np.pi * (1 / L) * 4 * t)
mel[:, 0] += dr * 0.9; mel[:, 1] += dr * 0.9

# --- small circular room: exponential-noise IR, convolved on a 3x tiled signal
def reverb(x, rt=0.7, wet=0.16):
    n = int(rt * SR)
    out = np.zeros_like(x)
    for ch in range(2):
        ir = rng.standard_normal(n) * np.exp(-np.arange(n) / (rt * SR / 5))
        ir = lp(ir, 5500); ir[0] = 0
        ir /= np.sqrt(np.sum(ir ** 2))
        big = np.concatenate([x[:, ch]] * 3)
        wetsig = signal.fftconvolve(big, ir)[: len(big)]
        out[:, ch] = wetsig[len(x): 2 * len(x)]
    return x + out * wet * 1.0

mix = reverb(dry + mel * 1.0)
# slow high-pass for DC/rumble guard, applied circularly via tiled filtering
def circ(f, x):
    out = np.zeros_like(x)
    for ch in range(2):
        big = np.concatenate([x[:, ch]] * 3)
        out[:, ch] = f(big)[len(x): 2 * len(x)]
    return out
mix = circ(lambda z: hp(z, 30), mix)
mix = mix / np.max(np.abs(mix)) * PEAK
write_wav(OUT + "bgm_madang.wav", mix)

# ------------------------------------------------------------ verification
def info(name, y):
    pk = 20 * np.log10(np.max(np.abs(y)))
    print(f"{name}: len={len(y)/SR:.3f}s peak={pk:.2f}dBFS first={y[0]:+.5f} last={y[-1]:+.5f}")

for k, v in cache.items():
    info(k, v)
    w = int(0.05 * SR)
    env = [20 * np.log10(np.sqrt(np.mean(v[i:i + w] ** 2)) + 1e-9) for i in range(0, len(v) - w, int(len(v) / 8) // 1)]
    sp = np.abs(np.fft.rfft(v * np.hanning(len(v))))
    fr = np.fft.rfftfreq(len(v), 1 / SR)
    pk = fr[np.argsort(sp)[-3:]]
    cen = (fr * sp).sum() / sp.sum()
    print("   env(dB, 8 slices):", " ".join(f"{e:.0f}" for e in env), "| centroid %.0f Hz" % cen)
info("bgm L", mix[:, 0]); info("bgm R", mix[:, 1])
print("bgm loop = %d samples (%.4f s, %d cycles)" % (N, N / SR, NCYC))
d = np.abs(np.diff(mix[:, 0])); wrap = abs(mix[0, 0] - mix[-1, 0])
print("bgm wrap step L=%.5f vs median step %.5f, max step %.5f" % (wrap, np.median(d), d.max()))
wrap = abs(mix[0, 1] - mix[-1, 1]); d = np.abs(np.diff(mix[:, 1]))
print("bgm wrap step R=%.5f vs median step %.5f, max step %.5f" % (wrap, np.median(d), d.max()))
