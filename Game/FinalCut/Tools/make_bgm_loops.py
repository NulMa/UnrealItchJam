# Makes seamless loop versions of the CC BY BGM tracks: drops the fade-out tail and crossfades the end into the start.
import wave, numpy as np
for n, cut in (('bgm_fight', 4.0), ('bgm_backstage', 5.0)):
    w = wave.open(f'C:/Dev/UnrealItchJam/RawAssets/Audio2/{n}.wav'); ch = w.getnchannels(); sr = w.getframerate()
    x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, ch).astype(np.float32); w.close()
    L = len(x) - int(cut * sr); F = int(2.0 * sr)
    t = np.linspace(0, np.pi / 2, F)[:, None]
    y = x[:L - F].copy()
    y[:F] = x[:F] * np.sin(t) + x[L - F:L] * np.cos(t)   # equal-power: tail fades out over the start fading in
    y = np.clip(y, -32768, 32767).astype(np.int16)
    o = wave.open(f'C:/Dev/UnrealItchJam/RawAssets/Audio2/{n}.wav', 'wb'); o.setnchannels(ch); o.setsampwidth(2); o.setframerate(sr); o.writeframes(y.tobytes()); o.close()
    print(n, 'loop', round(len(y) / sr, 2), 's  seam step', np.abs(y[-1].astype(int) - y[0].astype(int)).max())
