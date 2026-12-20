"""Compare the C feature library with a NumPy reference on test signals.

Usage: python check_features.py path/to/features_test_binary
Build the binary first (from this test folder):
    gcc -O2 -I../Core/Inc features_test.c ../Core/Src/motor_features.c -lm -o features_test
"""
import subprocess
import sys

import numpy as np

N, FS = 1024, 1600.0
EDGES = [0.0, 50.0, 200.0, 400.0, 800.1]


def reference(x, fs):
    mean = x.mean()
    d = x - mean
    rms = np.sqrt(np.mean(d ** 2))
    peak = np.abs(d).max()
    p2p = x.max() - x.min()
    std = x.std()
    crest = peak / rms if rms > 0 else 0.0
    X = np.fft.fft(d)
    p = np.abs(X) ** 2 / N ** 2
    k = np.arange(1, N // 2 + 1)
    pk = p[k] * np.where(k < N // 2, 2.0, 1.0)
    f = k * fs / N
    bands = [pk[(f >= EDGES[b]) & (f < EDGES[b + 1])].sum() for b in range(4)]
    return np.array([mean, rms, peak, p2p, std, crest] + bands)


def run_c(binary, x, fs):
    inp = f"{fs}\n" + "\n".join(f"{v:.9g}" for v in x) + "\n"
    out = subprocess.run([binary], input=inp, capture_output=True, text=True, check=True)
    return np.array([float(v) for v in out.stdout.split()])


def main(binary):
    rng = np.random.default_rng(1)
    t = np.arange(N) / FS
    signals = {
        "sine 25 Hz + offset": 1.0 + 0.5 * np.sin(2 * np.pi * 25 * t),
        "two tones 100+300 Hz": np.sin(2 * np.pi * 100 * t) + 0.3 * np.sin(2 * np.pi * 300 * t),
        "noise": rng.normal(0.2, 0.4, N),
        "spike": np.r_[np.zeros(500), 5.0, np.zeros(N - 501)],
        "constant": np.full(N, 2.5),
    }
    names = ["mean", "rms", "peak", "p2p", "std", "crest", "band0", "band1", "band2", "band3"]
    worst = 0.0
    for label, x in signals.items():
        ref = reference(x, FS)
        got = run_c(binary, x.astype(np.float32), FS)
        err = np.abs(got - ref) / np.maximum(np.abs(ref), 1e-3)
        worst = max(worst, err.max())
        bad = [f"{n}: C={g:.6g} numpy={r:.6g}" for n, g, r, e in zip(names, got, ref, err) if e > 1e-3]
        print(f"{label:22s} max rel. error {err.max():.2e}" + ("  FAIL " + "; ".join(bad) if bad else "  ok"))
    print(f"worst relative error {worst:.2e} -> {'PASS' if worst <= 1e-3 else 'FAIL'}")
    return 0 if worst <= 1e-3 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
