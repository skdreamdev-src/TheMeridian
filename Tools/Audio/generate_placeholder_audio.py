"""Generates THE MERIDIAN's placeholder sounds: original, procedural, deterministic (decision 0004).

Every sound is synthesised here from oscillators and seeded noise; nothing is sampled, downloaded or
derived from third-party material, so the files are project-owned (Docs/AUDIO_REGISTER.csv, License
"Project-original"). They are placeholders for the slice's audio pipeline (world audio states, portal
crossfade, UI/ability cues) until recorded or licensed sound replaces them after listening tests.

Recipes follow ProjectBrief/DESIGN/Audio/Audio_Scene_and_Adaptive_Music_Design.md:
  * The Meridian: ventilation, deep structural resonance, distant gate pulses; the Meridian motif.
  * Echoes: canopy wind, leaf movement, bird calls, insects, water drips, a far stream.
  * Memory Vision cue: "reversed tonal breath" with a localised transient.

Loops are rendered into circular buffers (events wrap around the end, filtering and reverb are circular
FFT operations, continuous oscillators sit on the loop's frequency grid), so they repeat without a seam.
The script checks seams, clipping and DC offset, and writes manifest.json (read by the Unreal importer,
-run=MeridianBuildContent) with loudness and seam measurements.

Usage:
  python -I Tools/Audio/generate_placeholder_audio.py            # write SourceArt/Audio/Generated/ + register rows
  python -I Tools/Audio/generate_placeholder_audio.py --check    # regenerate in memory, compare to files + register
Exit code 0 = every sound passed its checks (and, with --check, matches the files on disk).
The GEN-AUD-* rows of Docs/AUDIO_REGISTER.csv are owned by this script; other rows are left untouched.
Then import into Unreal: UnrealEditor-Cmd.exe Meridian.uproject -run=MeridianBuildContent -unattended -nullrhi
"""

from __future__ import annotations

import csv
import datetime
import hashlib
import io
import json
import sys
import wave
from pathlib import Path

import numpy as np

SR = 48000
REPO_ROOT = Path(__file__).resolve().parents[2]
OUT_DIR = REPO_ROOT / "SourceArt" / "Audio" / "Generated"
GENERATOR = "Tools/Audio/generate_placeholder_audio.py"


# ----------------------------------------------------------------------------------------------- helpers

def midi_hz(note: float) -> float:
    return 440.0 * 2.0 ** ((note - 69.0) / 12.0)


def pan_gains(pan: float) -> tuple[float, float]:
    """Equal-power pan, -1 = left, +1 = right."""
    theta = (pan + 1.0) * np.pi / 4.0
    return float(np.cos(theta)), float(np.sin(theta))


def spectral_filter(x: np.ndarray, lo: float | None = None, hi: float | None = None, tilt: float = 0.0,
                    order: int = 2) -> np.ndarray:
    """Circular (FFT-domain) filter: Butterworth-shaped magnitude high/low pass plus a spectral tilt
    (dB/oct ~ 6*tilt). Circular, so a loop stays seamless."""
    n = x.shape[0]
    spectrum = np.fft.rfft(x, axis=0)
    freqs = np.fft.rfftfreq(n, 1.0 / SR)
    safe = np.maximum(freqs, 1e-3)
    gain = np.ones_like(freqs)
    if tilt:
        gain *= (np.maximum(freqs, 20.0) / 1000.0) ** tilt
    if hi:
        gain /= np.sqrt(1.0 + (safe / hi) ** (2 * order))
    if lo:
        gain /= np.sqrt(1.0 + (lo / safe) ** (2 * order))
    gain[0] = 0.0  # no DC
    if x.ndim == 2:
        gain = gain[:, None]
    return np.fft.irfft(spectrum * gain, n=n, axis=0)


def noise(rng: np.random.Generator, n: int, channels: int = 1) -> np.ndarray:
    data = rng.standard_normal((n, channels)) if channels > 1 else rng.standard_normal(n)
    return data


def env_ar(n: int, attack: float, release: float) -> np.ndarray:
    """Raised-cosine attack, sustain, raised-cosine release; length n samples."""
    env = np.ones(n)
    a = min(int(attack * SR), n)
    r = min(int(release * SR), n - a)
    if a > 0:
        env[:a] = 0.5 - 0.5 * np.cos(np.linspace(0.0, np.pi, a, endpoint=False))
    if r > 0:
        env[n - r:] = 0.5 + 0.5 * np.cos(np.linspace(0.0, np.pi, r))
    return env


def add_circular(buf: np.ndarray, start: int, sig: np.ndarray, pan: float = 0.0, gain: float = 1.0) -> None:
    """Adds a mono event into a stereo loop buffer, wrapping past the end."""
    n = buf.shape[0]
    idx = (start + np.arange(sig.shape[0])) % n
    left, right = pan_gains(pan)
    np.add.at(buf[:, 0], idx, sig * left * gain)
    np.add.at(buf[:, 1], idx, sig * right * gain)


def add_linear(buf: np.ndarray, start: int, sig: np.ndarray, gain: float = 1.0) -> None:
    end = min(buf.shape[0], start + sig.shape[0])
    buf[start:end] += sig[: end - start] * gain


def reverb_ir(rng: np.random.Generator, seconds: float, decay: float, brightness: float = 6000.0) -> np.ndarray:
    """Stereo decorrelated exponentially decaying noise impulse response (a simple diffuse room).
    Long enough to decay ~60 dB, and faded to zero at the end, so tails never stop abruptly."""
    n = int(max(seconds, 7.0 * decay) * SR)
    t = np.arange(n) / SR
    ir = noise(rng, n, 2) * np.exp(-t / decay)[:, None]
    ir = spectral_filter(ir, lo=120.0, hi=brightness, order=1)
    ir *= env_ar(n, 0.0, 0.25 * n / SR)[:, None]
    predelay = int(0.012 * SR)
    ir[:predelay] = 0.0
    ir /= np.sqrt(np.sum(ir ** 2, axis=0, keepdims=True))
    return ir


def reverb_circular(x: np.ndarray, ir: np.ndarray, wet: float) -> np.ndarray:
    """Circular convolution with a stereo IR (loop-safe), mixed with the dry signal."""
    n = x.shape[0]
    pad = np.zeros((n, 2))
    m = min(n, ir.shape[0])
    pad[:m] = ir[:m]
    wet_sig = np.fft.irfft(np.fft.rfft(x, axis=0) * np.fft.rfft(pad, axis=0), n=n, axis=0)
    return x * (1.0 - wet) + wet_sig * wet * 2.0


def reverb_linear(x: np.ndarray, ir: np.ndarray, wet: float) -> np.ndarray:
    """Linear convolution for one-shots; the output grows by the IR length (the tail)."""
    mono_in = x.ndim == 1
    if mono_in:
        x = np.stack([x, x], axis=1)
    n = x.shape[0] + ir.shape[0]
    size = 1 << int(np.ceil(np.log2(n)))
    wet_sig = np.fft.irfft(np.fft.rfft(x, size, axis=0) * np.fft.rfft(ir, size, axis=0), size, axis=0)[:n]
    dry = np.zeros((n, 2))
    dry[: x.shape[0]] = x
    out = dry * (1.0 - wet) + wet_sig * wet * 2.0
    return out.mean(axis=1) if mono_in else out


def smooth_random(rng: np.random.Generator, n: int, loop_seconds: float, harmonics: int) -> np.ndarray:
    """A slow periodic random curve in [0, 1]: sum of sines on the loop's frequency grid."""
    t = np.arange(n) / SR
    curve = np.zeros(n)
    for k in range(1, harmonics + 1):
        curve += rng.uniform(0.3, 1.0) / k * np.sin(2 * np.pi * k * t / loop_seconds + rng.uniform(0, 2 * np.pi))
    curve -= curve.min()
    return curve / max(curve.max(), 1e-9)


def bell(freq: float, seconds: float, rng: np.random.Generator, partials=((1.0, 1.0, 1.0), (2.0, 0.45, 0.5),
         (3.01, 0.25, 0.28), (4.17, 0.12, 0.15))) -> np.ndarray:
    """Soft bell/glass tone: (ratio, amplitude, decay fraction) partials with a gentle 6 ms attack."""
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros(n)
    for ratio, amp, decay in partials:
        out += amp * np.sin(2 * np.pi * freq * ratio * t + rng.uniform(0, 2 * np.pi)) * np.exp(-t / (seconds * 0.35 * decay))
    attack = int(0.006 * SR)
    out[:attack] *= np.linspace(0.0, 1.0, attack)
    out *= env_ar(n, 0.0, min(0.05, seconds / 4))
    return out


def chirp(f0: float, f1: float, seconds: float, harmonic2: float = 0.15, vibrato_hz: float = 0.0,
          vibrato_depth: float = 0.0) -> np.ndarray:
    """Frequency sweep with a sin^2 envelope (a bird syllable)."""
    n = max(int(seconds * SR), 8)
    t = np.arange(n) / SR
    freq = f0 + (f1 - f0) * (t / seconds)
    if vibrato_hz:
        freq = freq + vibrato_depth * np.sin(2 * np.pi * vibrato_hz * t)
    phase = 2 * np.pi * np.cumsum(freq) / SR
    env = np.sin(np.pi * np.arange(n) / n) ** 2
    return (np.sin(phase) + harmonic2 * np.sin(2 * phase)) * env


def band_noise_sweep(rng: np.random.Generator, n: int, centre_hz: np.ndarray, bands: int = 14,
                     width_oct: float = 0.6) -> np.ndarray:
    """Noise whose spectral centre follows centre_hz (per sample): crossfaded fixed bands."""
    edges = np.geomspace(120.0, 9000.0, bands + 1)
    centres = np.sqrt(edges[:-1] * edges[1:])
    log_centre = np.log2(np.maximum(centre_hz, 1.0))
    out = np.zeros(n)
    for i, c in enumerate(centres):
        band = spectral_filter(noise(rng, n), lo=edges[i], hi=edges[i + 1], order=3)
        band /= max(np.std(band), 1e-9)
        weight = np.exp(-0.5 * ((log_centre - np.log2(c)) / width_oct) ** 2)
        out += band * weight
    return out / np.sqrt(bands / 3.0)


def db(x: float) -> float:
    return 20.0 * np.log10(max(x, 1e-12))


def normalise(x: np.ndarray, rms_dbfs: float | None = None, peak_dbfs: float | None = None,
              ceiling_dbfs: float = -1.0) -> np.ndarray:
    """Scales to an RMS or a peak target, then gently limits anything above the ceiling."""
    x = x - x.mean(axis=0)
    if rms_dbfs is not None:
        x = x * (10 ** (rms_dbfs / 20.0) / max(np.sqrt(np.mean(x ** 2)), 1e-12))
    if peak_dbfs is not None:
        x = x * (10 ** (peak_dbfs / 20.0) / max(np.max(np.abs(x)), 1e-12))
    ceiling = 10 ** (ceiling_dbfs / 20.0)
    over = np.abs(x) > ceiling * 0.8
    if np.any(over):  # soft knee above 80 % of the ceiling
        knee = ceiling * 0.8
        span = ceiling - knee
        mag = np.abs(x)
        mag = np.where(over, knee + span * np.tanh((mag - knee) / span), mag)
        x = np.sign(x) * mag
    return x


def fade_edges(x: np.ndarray, fade_in: float = 0.002, fade_out: float = 0.02) -> np.ndarray:
    n = x.shape[0]
    env = env_ar(n, fade_in, fade_out)
    return x * (env[:, None] if x.ndim == 2 else env)


# ------------------------------------------------------------------------------------------------- loops

def hub_bed(seed: int = 1001, seconds: float = 32.0) -> np.ndarray:
    """The Meridian concourse: ventilation, deep structural resonance, distant gate pulses, metal ticks."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros((n, 2))

    # Deep resonance: partials on the loop's frequency grid (k / 32 Hz) so the drone itself loops cleanly.
    grid = 1.0 / seconds
    drone_partials = [(41.0, 0.55), (55.0, 1.0), (82.5, 0.3), (110.0, 0.35), (110.25, 0.28), (165.0, 0.12), (220.0625, 0.06)]
    lfo = 0.8 + 0.2 * np.sin(2 * np.pi * t / 16.0)
    for freq, amp in drone_partials:
        assert abs(freq / grid - round(freq / grid)) < 1e-9, freq
        for ch in range(2):
            out[:, ch] += amp * np.sin(2 * np.pi * freq * t + rng.uniform(0, 2 * np.pi)) * lfo
    out *= 0.22

    # Ventilation: dark noise with a slow breathing movement.
    vent = spectral_filter(noise(rng, n, 2), lo=70.0, hi=900.0, tilt=-0.45)
    vent /= np.std(vent)
    breathe = 0.75 + 0.25 * smooth_random(rng, n, seconds, 4)
    out += vent * breathe[:, None] * 0.35

    # Distant gate pulses: a low swell every 8 s (D2 with a breath of filtered noise).
    for start_s in (3.0, 11.0, 19.0, 27.0):
        m = int(5.0 * SR)
        tt = np.arange(m) / SR
        env = np.minimum(tt / 1.4, 1.0) ** 2 * np.exp(-np.maximum(tt - 1.4, 0) / 1.2)
        tone = (np.sin(2 * np.pi * midi_hz(38) * tt) + 0.35 * np.sin(2 * np.pi * midi_hz(50) * tt)) * env
        air = spectral_filter(noise(rng, m), lo=200.0, hi=700.0) * env
        sig = tone * 0.5 + air / np.std(air) * 0.08
        add_circular(out, int((start_s + rng.uniform(-0.3, 0.3)) * SR), sig, pan=rng.uniform(-0.4, 0.4))

    # Metal ticks/resonances from the structure: inharmonic partials, far away.
    for _ in range(7):
        m = int(2.6 * SR)
        base = rng.uniform(520.0, 1100.0)
        sig = bell(base, 2.6, rng, partials=((1.0, 1.0, 1.0), (2.76, 0.5, 0.45), (5.4, 0.25, 0.2), (8.9, 0.1, 0.1)))
        add_circular(out, int(rng.uniform(0, seconds) * SR), sig[:m], pan=rng.uniform(-0.9, 0.9), gain=0.05)

    out = reverb_circular(out, reverb_ir(rng, 3.0, 0.9, brightness=4000.0), wet=0.3)
    return normalise(out, rms_dbfs=-24.0)


def meridian_theme(seed: int = 2002, seconds: float = 32.0) -> np.ndarray:
    """The Meridian motif: a restrained D minor pad (i - VI - III - VII) with a sparse bell melody."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    out = np.zeros((n, 2))
    chords = [  # voice-led, 8 s each
        [50, 57, 62, 65],  # Dm
        [46, 58, 62, 65],  # Bb
        [41, 57, 60, 65],  # F
        [48, 55, 60, 64],  # C
    ]
    chord_len = seconds / len(chords)
    release = 3.0
    for index, chord in enumerate(chords):
        m = int((chord_len + release) * SR)
        t = np.arange(m) / SR
        env = env_ar(m, 2.2, release)
        for voice, note in enumerate(chord):
            pan = (-0.45, -0.15, 0.15, 0.45)[voice]
            for detune in (-4.0, 4.0):  # cents
                freq = midi_hz(note + detune / 100.0)
                sig = np.zeros(m)
                for h in range(1, 9):
                    sig += np.sin(2 * np.pi * freq * h * t + rng.uniform(0, 2 * np.pi)) / h ** 1.6
                gain = 0.5 if voice == 0 else 0.32
                add_circular(out, int(index * chord_len * SR), sig * env, pan=pan + detune / 40.0, gain=gain * 0.5)
        # Sub bass an octave under the root, entering softly.
        sub = np.sin(2 * np.pi * midi_hz(chord[0] - 12) * t) * env_ar(m, 3.0, release)
        add_circular(out, int(index * chord_len * SR), sub, gain=0.18)

    motif = [(2.0, 69), (3.5, 74), (5.0, 72), (6.2, 69),
             (10.0, 70), (11.5, 74), (13.0, 77),
             (18.0, 72), (19.5, 69), (21.0, 65),
             (26.0, 67), (27.5, 72), (29.0, 76)]
    for start_s, note in motif:
        sig = bell(midi_hz(note), 3.2, rng)
        add_circular(out, int(start_s * SR), sig, pan=rng.uniform(-0.3, 0.3), gain=0.16)

    out = reverb_circular(out, reverb_ir(rng, 3.5, 0.95, brightness=7000.0), wet=0.38)
    return normalise(out, rms_dbfs=-22.0)


def canopy_bed(seed: int = 3003, seconds: float = 40.0) -> np.ndarray:
    """Echoes canopy approach: wind and leaves, bird calls, insects, drips, a far stream."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    out = np.zeros((n, 2))

    gust = 0.3 + 0.7 * smooth_random(rng, n, seconds, 6)
    wind = spectral_filter(noise(rng, n, 2), lo=110.0, hi=1400.0, tilt=-0.7)
    wind /= np.std(wind)
    out += wind * gust[:, None] * 0.45

    flutter = spectral_filter(noise(rng, n), hi=9.0, order=1)
    flutter = np.clip(flutter / np.std(flutter) * 0.5 + 0.5, 0.0, None)
    leaves = spectral_filter(noise(rng, n, 2), lo=2500.0, hi=8500.0)
    leaves /= np.std(leaves)
    out += leaves * (gust ** 2 * flutter)[:, None] * 0.07

    # Far stream: a soft noise floor plus many tiny bubbles (babbling texture).
    stream = spectral_filter(noise(rng, n, 2), lo=300.0, hi=2800.0, tilt=-0.3)
    out += stream / np.std(stream) * 0.05
    for _ in range(int(seconds * 35)):
        m = int(rng.uniform(0.015, 0.04) * SR)
        tt = np.arange(m) / SR
        f = rng.uniform(600.0, 1700.0)
        blip = np.sin(2 * np.pi * (f * tt + 900.0 * tt ** 2)) * np.exp(-tt / (m / SR / 3.0)) * env_ar(m, 0.0, m / SR * 0.4)
        add_circular(out, int(rng.uniform(0, seconds) * SR), blip, pan=rng.uniform(0.2, 0.7), gain=0.012)

    # Insects: two pulse-train chirpers, left and right.
    for carrier, rate, period, pan in ((4600.0, 32.0, 1.25, -0.6), (5300.0, 41.0, 1.6, 0.55)):
        count = int(seconds / period)
        for i in range(count):
            m = int(0.32 * SR)
            tt = np.arange(m) / SR
            pulses = (0.5 + 0.5 * np.sin(2 * np.pi * rate * tt)) ** 3
            sig = np.sin(2 * np.pi * carrier * tt) * pulses * np.sin(np.pi * tt / tt[-1]) ** 2
            add_circular(out, int((i * period + rng.uniform(-0.05, 0.05)) * SR), sig, pan=pan, gain=0.018)

    # Birds: three call types, varied per call.
    def call_whistle() -> np.ndarray:
        parts = []
        for k in range(rng.integers(2, 4)):
            f0 = rng.uniform(3500.0, 3900.0) - k * 250.0
            parts += [chirp(f0, f0 - rng.uniform(700.0, 1100.0), rng.uniform(0.12, 0.2)), np.zeros(int(rng.uniform(0.05, 0.1) * SR))]
        return np.concatenate(parts)

    def call_trill() -> np.ndarray:
        f = rng.uniform(4600.0, 5400.0)
        return chirp(f, f - 300.0, rng.uniform(0.45, 0.8), harmonic2=0.05, vibrato_hz=rng.uniform(22.0, 28.0), vibrato_depth=380.0)

    def call_wheeoo() -> np.ndarray:
        return np.concatenate([chirp(2200.0, 3000.0, 0.22), np.zeros(int(0.06 * SR)), chirp(2850.0, 1950.0, 0.3)])

    for _ in range(13):
        kind = rng.integers(0, 3)
        sig = (call_whistle, call_trill, call_wheeoo)[kind]()
        distance = rng.uniform(0.0, 1.0)
        if distance > 0.5:  # far birds are duller
            sig = spectral_filter(np.concatenate([sig, np.zeros(1024)]), hi=3200.0, order=1)
        add_circular(out, int(rng.uniform(0, seconds) * SR), sig, pan=rng.uniform(-0.85, 0.85), gain=0.18 * (1.0 - 0.6 * distance))

    # Water drips: rising plinks.
    for _ in range(11):
        m = int(0.12 * SR)
        tt = np.arange(m) / SR
        f = rng.uniform(1300.0, 2100.0)
        sig = np.sin(2 * np.pi * (f * tt + 4000.0 * tt ** 2)) * np.exp(-tt / 0.025)
        add_circular(out, int(rng.uniform(0, seconds) * SR), sig, pan=rng.uniform(-0.7, 0.7), gain=0.05)

    out = reverb_circular(out, reverb_ir(rng, 2.0, 0.45, brightness=8000.0), wet=0.22)
    return normalise(out, rms_dbfs=-24.0)


# --------------------------------------------------------------------------------------------- one-shots

def ui_interact(seed: int = 4001) -> np.ndarray:
    rng = np.random.default_rng(seed)
    n = int(0.14 * SR)
    t = np.arange(n) / SR
    sig = (np.sin(2 * np.pi * 1320.0 * t) + 0.5 * np.sin(2 * np.pi * 1980.0 * t)) * np.exp(-t / 0.035)
    click = spectral_filter(noise(rng, n), lo=1500.0, hi=6000.0) * np.exp(-t / 0.004)
    sig = sig + click / np.std(click) * 0.15
    return normalise(fade_edges(sig, 0.001, 0.03), peak_dbfs=-10.0)


def ui_positive(seed: int = 4002) -> np.ndarray:
    rng = np.random.default_rng(seed)
    out = np.zeros(int(1.4 * SR))
    add_linear(out, 0, bell(midi_hz(81), 1.2, rng), 0.8)            # A5
    add_linear(out, int(0.13 * SR), bell(midi_hz(88), 1.25, rng), 0.7)  # E6
    out = reverb_linear(out, reverb_ir(rng, 1.2, 0.35), wet=0.25)
    return normalise(fade_edges(out, 0.001, 0.2), peak_dbfs=-9.0)


def ui_refuse(seed: int = 4003) -> np.ndarray:
    rng = np.random.default_rng(seed)
    out = np.zeros(int(0.5 * SR))
    for start, f in ((0.0, 220.0), (0.13, 185.0)):
        m = int(0.22 * SR)
        t = np.arange(m) / SR
        tone = np.sin(2 * np.pi * f * t * (1.0 - 0.08 * t)) * np.exp(-t / 0.06)
        add_linear(out, int(start * SR), tone + 0.25 * np.sin(4 * np.pi * f * t) * np.exp(-t / 0.03))
    out = spectral_filter(out, hi=1800.0, order=1)
    return normalise(fade_edges(out, 0.002, 0.05), peak_dbfs=-10.0)


def ui_save(seed: int = 4004) -> np.ndarray:
    n = int(0.35 * SR)
    t = np.arange(n) / SR
    freq = 660.0 + 330.0 * np.minimum(t / 0.08, 1.0)
    sig = np.sin(2 * np.pi * np.cumsum(freq) / SR) * np.exp(-t / 0.09)
    return normalise(fade_edges(sig, 0.003, 0.06), peak_dbfs=-12.0)


def memory_vision_activate(seed: int = 5001) -> np.ndarray:
    """'Reversed tonal breath': a decaying tonal noise burst played backwards, ending on a soft transient."""
    rng = np.random.default_rng(seed)
    n = int(1.5 * SR)
    t = np.arange(n) / SR
    breath = spectral_filter(noise(rng, n), lo=500.0, hi=3500.0, tilt=-0.3)
    breath = breath / np.std(breath) * np.exp(-t / 0.35) * 0.4
    tones = sum(np.sin(2 * np.pi * midi_hz(note) * t + rng.uniform(0, 6.28)) * amp
                for note, amp in ((74, 0.5), (81, 0.35), (86, 0.2), (69, 0.3))) * np.exp(-t / 0.45)
    swell = (breath + tones)[::-1]
    transient = bell(midi_hz(86), 0.9, rng) * 0.6
    out = np.zeros(n + transient.shape[0])
    out[:n] = swell
    out[n - int(0.01 * SR): n - int(0.01 * SR) + transient.shape[0]] += transient
    out = reverb_linear(out, reverb_ir(rng, 1.8, 0.5), wet=0.3)
    return normalise(fade_edges(out, 0.05, 0.3), peak_dbfs=-6.0)


def ability_fail(seed: int = 5002) -> np.ndarray:
    rng = np.random.default_rng(seed)
    n = int(0.55 * SR)
    t = np.arange(n) / SR
    freq = np.where(t < 0.14, 330.0, 247.0)
    tone = np.sin(2 * np.pi * np.cumsum(freq) / SR) * (np.exp(-t / 0.09) + np.where(t >= 0.14, np.exp(-(t - 0.14) / 0.12), 0.0))
    air = spectral_filter(noise(rng, n), lo=400.0, hi=1800.0) * np.exp(-t / 0.1)
    out = spectral_filter(tone + air / np.std(air) * 0.12, hi=2500.0, order=1)
    return normalise(fade_edges(out, 0.003, 0.08), peak_dbfs=-10.0)


def gate_travel(seed: int = 6001) -> np.ndarray:
    """Gate activation: a rising tone under a sweeping air rush (stereo), 3 s plus tail."""
    rng = np.random.default_rng(seed)
    seconds = 3.0
    n = int(seconds * SR)
    t = np.arange(n) / SR
    centre = 250.0 * (14.0 ** np.sin(np.pi * np.minimum(t / seconds, 1.0)))  # 250 Hz -> 3.5 kHz -> 250 Hz
    env = np.sin(np.pi * t / seconds) ** 1.5
    out = np.zeros((n, 2))
    for ch, offset in ((0, 0.0), (1, 0.04)):
        rush = band_noise_sweep(rng, n, centre * (1.0 + offset))
        out[:, ch] += rush * env * 0.35
    glide = midi_hz(50) * 2.0 ** (np.minimum(t / 2.2, 1.0))
    tone = (np.sin(2 * np.pi * np.cumsum(glide) / SR) + 0.3 * np.sin(4 * np.pi * np.cumsum(glide) / SR)) * env
    out += tone[:, None] * 0.25
    out = reverb_linear(out, reverb_ir(rng, 2.0, 0.6), wet=0.3)
    return normalise(fade_edges(out, 0.02, 0.4), peak_dbfs=-6.0)


# ------------------------------------------------------------------------------------- Last Signal (W02)

def rain_bed(seed: int = 7001, seconds: float = 40.0) -> np.ndarray:
    """Last Signal street: rain on hard surfaces, transformer hum, distant traffic, a far transit chime."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros((n, 2))

    # Rain body: bright, dense noise with a slow intensity drift.
    drift = 0.8 + 0.2 * smooth_random(rng, n, seconds, 3)
    rain = spectral_filter(noise(rng, n, 2), lo=400.0, hi=9000.0, tilt=-0.25)
    out += rain / np.std(rain) * drift[:, None] * 0.35
    # Droplets: many tiny clicks on metal and puddles.
    for _ in range(int(seconds * 60)):
        m = int(rng.uniform(0.004, 0.012) * SR)
        tt = np.arange(m) / SR
        f = rng.uniform(1800.0, 6000.0)
        drop = np.sin(2 * np.pi * f * tt) * np.exp(-tt / (m / SR / 4.0)) * env_ar(m, 0.0005, m / SR * 0.5)
        add_circular(out, int(rng.uniform(0, seconds) * SR), drop, pan=rng.uniform(-1, 1), gain=rng.uniform(0.01, 0.04))

    # Transformer hum: 60 Hz family (on the loop grid) with a little buzz.
    for freq, amp in ((60.0, 1.0), (120.0, 0.6), (180.0, 0.35), (240.0, 0.2), (300.0, 0.1)):
        for ch in range(2):
            out[:, ch] += amp * 0.05 * np.sin(2 * np.pi * freq * t + rng.uniform(0, 6.28))
    buzz = spectral_filter(noise(rng, n), lo=900.0, hi=2400.0) * (0.5 + 0.5 * np.sin(2 * np.pi * 120.0 * t)) ** 4
    out += (buzz / np.std(buzz) * 0.012)[:, None]

    # Distant traffic: low swells passing left to right.
    for _ in range(9):
        m = int(rng.uniform(4.0, 8.0) * SR)
        tt = np.arange(m) / SR
        swell = spectral_filter(noise(rng, m), lo=60.0, hi=500.0) * np.sin(np.pi * tt / tt[-1]) ** 2
        swell = swell / np.std(swell) * 0.10
        start = int(rng.uniform(0, seconds) * SR)
        pan_from, pan_to = rng.uniform(-1, 0), rng.uniform(0, 1)
        idx = (start + np.arange(m)) % n
        pans = np.linspace(pan_from, pan_to, m)
        theta = (pans + 1.0) * np.pi / 4.0
        np.add.at(out[:, 0], idx, swell * np.cos(theta))
        np.add.at(out[:, 1], idx, swell * np.sin(theta))

    # A far transit chime twice per loop (two soft tones, heavily reverberant later).
    for start_s in (9.0, 29.0):
        chime = np.concatenate([bell(midi_hz(76), 1.2, rng), np.zeros(int(0.05 * SR))])
        chime2 = bell(midi_hz(72), 1.6, rng)
        add_circular(out, int(start_s * SR), chime, pan=0.4, gain=0.05)
        add_circular(out, int((start_s + 0.45) * SR), chime2, pan=0.4, gain=0.05)

    out = reverb_circular(out, reverb_ir(rng, 2.5, 0.6, brightness=7000.0), wet=0.25)
    return normalise(out, rms_dbfs=-23.0)


def tension_pulse(seed: int = 7002, seconds: float = 19.2) -> np.ndarray:
    """Detection layer: a low pulse at 100 bpm (32 beats per loop), off-beat ticks, a quiet dissonant pad."""
    rng = np.random.default_rng(seed)
    n = int(round(seconds * SR))
    out = np.zeros((n, 2))
    beat = 0.6
    for index in range(32):
        start = int(round(index * beat * SR))
        m = int(0.5 * SR)
        tt = np.arange(m) / SR
        accent = 1.0 if index % 4 == 0 else 0.7
        freq = midi_hz(26) * (1.0 + 0.6 * np.exp(-tt / 0.03))  # pitch drop for the attack
        pulse = np.sin(2 * np.pi * np.cumsum(freq) / SR) * np.exp(-tt / 0.18) * accent
        pulse += 0.3 * np.sin(4 * np.pi * np.cumsum(freq) / SR) * np.exp(-tt / 0.08) * accent
        add_circular(out, start, pulse * env_ar(m, 0.002, 0.05), gain=0.6)
        tick_m = int(0.06 * SR)
        tick = spectral_filter(noise(rng, tick_m), lo=5000.0, hi=11000.0) * np.exp(-np.arange(tick_m) / SR / 0.012)
        add_circular(out, start + int(beat * 0.5 * SR), tick / np.std(tick), pan=0.3 if index % 2 else -0.3, gain=0.03)
    t = np.arange(n) / SR
    grid = 1.0 / seconds
    for freq, amp in ((round(midi_hz(50) / grid) * grid, 0.08), (round(midi_hz(51) / grid) * grid, 0.06)):  # minor second, on the grid
        for ch in range(2):
            out[:, ch] += amp * np.sin(2 * np.pi * freq * t + rng.uniform(0, 6.28)) * (0.7 + 0.3 * np.sin(2 * np.pi * t / (seconds / 2)))
    out = reverb_circular(out, reverb_ir(rng, 1.5, 0.3), wet=0.15)
    return normalise(out, rms_dbfs=-21.0)


def hijack_cue(seed: int = 7003) -> np.ndarray:
    """Signal Hijack: a burst of data chirps and a rising digital sweep (distinct from menu sounds)."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(1.2 * SR))
    position = 0
    for _ in range(9):
        m = int(rng.uniform(0.025, 0.05) * SR)
        tt = np.arange(m) / SR
        f = rng.choice([1200.0, 1600.0, 2400.0, 3200.0])
        chirp_sig = np.sign(np.sin(2 * np.pi * f * tt)) * 0.5 * env_ar(m, 0.002, 0.008)
        add_linear(out, position, chirp_sig)
        position += m + int(rng.uniform(0.005, 0.02) * SR)
    m = int(0.5 * SR)
    tt = np.arange(m) / SR
    sweep = np.sin(2 * np.pi * np.cumsum(400.0 * 2.0 ** (tt / 0.12)) / SR) * env_ar(m, 0.01, 0.25) * 0.6
    add_linear(out, position, sweep)
    out = spectral_filter(out, hi=7000.0, order=1)
    out = reverb_linear(out, reverb_ir(rng, 0.8, 0.15), wet=0.2)
    return normalise(fade_edges(out, 0.002, 0.1), peak_dbfs=-8.0)


def detected_sting(seed: int = 7004) -> np.ndarray:
    """Detection: a two-tone alarm sting (tritone), firm but not a jump scare."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(1.0 * SR))
    for start, note in ((0.0, 81), (0.16, 87), (0.32, 81)):
        m = int(0.15 * SR)
        tt = np.arange(m) / SR
        f = midi_hz(note)
        tone = sum(np.sin(2 * np.pi * f * k * tt) / k for k in (1, 3, 5)) * env_ar(m, 0.005, 0.04)
        add_linear(out, int(start * SR), tone * 0.5)
    out = spectral_filter(out, hi=4500.0, order=1)
    out = reverb_linear(out, reverb_ir(rng, 1.0, 0.2), wet=0.2)
    return normalise(fade_edges(out, 0.002, 0.15), peak_dbfs=-8.0)


# ---------------------------------------------------------------------------- The House That Remembers (W03)

def house_tone(seed: int = 8001, seconds: float = 36.0) -> np.ndarray:
    """House: low room tone, wood expansion creaks, a slow clock, distant plumbing, old electrical buzz."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros((n, 2))
    tone = spectral_filter(noise(rng, n, 2), lo=40.0, hi=320.0, tilt=-0.6)
    out += tone / np.std(tone) * (0.85 + 0.15 * smooth_random(rng, n, seconds, 3))[:, None] * 0.25
    for freq, amp in ((50.0, 0.04), (100.0, 0.025), (150.0, 0.012)):  # mains buzz, on the loop grid (k/36 Hz)
        for ch in range(2):
            out[:, ch] += amp * np.sin(2 * np.pi * freq * t + rng.uniform(0, 6.28))
    # Clock: a soft tick every second, a little louder on each fourth (36 ticks per loop).
    for index in range(36):
        m = int(0.03 * SR)
        tt = np.arange(m) / SR
        tick = spectral_filter(np.sin(2 * np.pi * 2600.0 * tt) * np.exp(-tt / 0.004), lo=1200.0, hi=6000.0)
        add_circular(out, int(index * SR), tick, pan=-0.55, gain=0.05 if index % 4 else 0.08)
    # Wood creaks: slow pitch-wavering resonances, sparse.
    for _ in range(6):
        m = int(rng.uniform(0.4, 0.9) * SR)
        tt = np.arange(m) / SR
        f = rng.uniform(140.0, 320.0) * (1.0 + 0.08 * np.sin(2 * np.pi * rng.uniform(5.0, 11.0) * tt))
        creak = np.sign(np.sin(2 * np.pi * np.cumsum(f) / SR)) * env_ar(m, 0.05, 0.2)
        creak = spectral_filter(np.concatenate([creak, np.zeros(512)]), lo=200.0, hi=2500.0)
        add_circular(out, int(rng.uniform(0, seconds) * SR), creak, pan=rng.uniform(-0.8, 0.8), gain=0.03)
    # Distant plumbing: a muffled knock pair and a trickle.
    for start_s in (7.0, 23.0):
        for offset in (0.0, 0.35):
            m = int(0.25 * SR)
            tt = np.arange(m) / SR
            knock = np.sin(2 * np.pi * 90.0 * tt) * np.exp(-tt / 0.05)
            add_circular(out, int((start_s + offset) * SR), knock, pan=0.6, gain=0.08)
    out = reverb_circular(out, reverb_ir(rng, 2.0, 0.55, brightness=3500.0), wet=0.35)
    return normalise(out, rms_dbfs=-27.0)


def house_dread(seed: int = 8002, seconds: float = 16.0) -> np.ndarray:
    """Pressure layer: a slow heartbeat (60 bpm, 16 beats per loop) under a soft low swell; no harsh drone."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros((n, 2))
    for index in range(16):
        for offset, gain in ((0.0, 1.0), (0.28, 0.6)):  # lub-dub
            m = int(0.3 * SR)
            tt = np.arange(m) / SR
            beat = np.sin(2 * np.pi * 52.0 * tt * (1.0 - 0.3 * tt)) * np.exp(-tt / 0.07) * env_ar(m, 0.004, 0.05)
            add_circular(out, int((index + offset) * SR), beat, gain=0.55 * gain)
    swell = spectral_filter(noise(rng, n, 2), lo=60.0, hi=400.0, tilt=-0.5)
    out += swell / np.std(swell) * (0.5 + 0.5 * np.sin(2 * np.pi * t / 8.0) ** 2)[:, None] * 0.12
    out = reverb_circular(out, reverb_ir(rng, 2.0, 0.5, brightness=2500.0), wet=0.25)
    return normalise(out, rms_dbfs=-24.0)


def spatial_echo_cue(seed: int = 8003) -> np.ndarray:
    """Spatial Echo: a low spatial tone that blooms outward, with thin high outlines (02 ghosted edges)."""
    rng = np.random.default_rng(seed)
    n = int(1.4 * SR)
    t = np.arange(n) / SR
    body = (np.sin(2 * np.pi * midi_hz(38) * t) + 0.4 * np.sin(2 * np.pi * midi_hz(45) * t)) * env_ar(n, 0.08, 0.9)
    shimmer = sum(np.sin(2 * np.pi * midi_hz(note) * t + rng.uniform(0, 6.28)) for note in (86, 93, 98)) * np.exp(-t / 0.5) * 0.08
    out = reverb_linear(body * 0.6 + shimmer, reverb_ir(rng, 2.5, 0.7, brightness=5000.0), wet=0.45)
    return normalise(fade_edges(out, 0.01, 0.4), peak_dbfs=-8.0)


def room_shift_cue(seed: int = 8004) -> np.ndarray:
    """Room-state change: a subtle settling of wood and a low exhale (every change uses this same cue)."""
    rng = np.random.default_rng(seed)
    n = int(1.6 * SR)
    t = np.arange(n) / SR
    exhale = spectral_filter(noise(rng, n), lo=80.0, hi=700.0) * np.sin(np.pi * t / t[-1]) ** 2
    out = exhale / np.std(exhale) * 0.3
    for start in (0.2, 0.55, 0.9):
        m = int(0.2 * SR)
        tt = np.arange(m) / SR
        add_linear(out, int(start * SR), np.sin(2 * np.pi * rng.uniform(110.0, 180.0) * tt) * np.exp(-tt / 0.04) * 0.5)
    out = reverb_linear(out, reverb_ir(rng, 1.5, 0.5, brightness=3000.0), wet=0.35)
    return normalise(fade_edges(out, 0.02, 0.3), peak_dbfs=-12.0)


def presence_steps(seed: int = 8005) -> np.ndarray:
    """The presence: four slow, heavy footsteps on old boards, from a room away."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(2.6 * SR))
    for index in range(4):
        m = int(0.25 * SR)
        tt = np.arange(m) / SR
        thud = np.sin(2 * np.pi * rng.uniform(70.0, 85.0) * tt) * np.exp(-tt / 0.06)
        board = spectral_filter(noise(rng, m), lo=300.0, hi=1500.0) * np.exp(-tt / 0.03)
        add_linear(out, int(max(0.0, index * 0.6 + rng.uniform(-0.03, 0.03)) * SR), thud * 0.7 + board / np.std(board) * 0.08)
    out = spectral_filter(out, hi=1800.0, order=1)  # heard through a wall
    out = reverb_linear(out, reverb_ir(rng, 1.5, 0.45, brightness=2000.0), wet=0.35)
    return normalise(fade_edges(out, 0.005, 0.3), peak_dbfs=-10.0)


# ------------------------------------------------------------------------------------------ Wild Earth (W04)

def forest_bed(seed: int = 9001, seconds: float = 40.0) -> np.ndarray:
    """Temperate forest edge: wind in broadleaf trees, a different set of songbirds, a distant stream, a woodpecker."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    out = np.zeros((n, 2))
    gust = 0.35 + 0.65 * smooth_random(rng, n, seconds, 5)
    leaves = spectral_filter(noise(rng, n, 2), lo=300.0, hi=5000.0, tilt=-0.4)
    out += leaves / np.std(leaves) * gust[:, None] * 0.28
    stream = spectral_filter(noise(rng, n, 2), lo=500.0, hi=4000.0, tilt=-0.2)
    out += stream / np.std(stream) * 0.05
    # Songbirds: warbling phrases (rapid alternating pitches) and a two-note "tee-oo".
    for _ in range(14):
        if rng.uniform() < 0.6:
            parts = []
            base = rng.uniform(3000.0, 4200.0)
            for k in range(rng.integers(5, 10)):
                f = base * (1.0 + 0.15 * np.sin(k * 1.7))
                parts += [chirp(f, f * rng.uniform(0.9, 1.1), rng.uniform(0.04, 0.07), harmonic2=0.08), np.zeros(int(0.015 * SR))]
            sig = np.concatenate(parts)
        else:
            sig = np.concatenate([chirp(3600.0, 3500.0, 0.18), np.zeros(int(0.08 * SR)), chirp(2700.0, 2600.0, 0.25)])
        add_circular(out, int(rng.uniform(0, seconds) * SR), sig, pan=rng.uniform(-0.9, 0.9), gain=rng.uniform(0.06, 0.14))
    # A woodpecker drumming twice per loop, far off.
    for start_s in (12.0, 31.0):
        for k in range(14):
            m = int(0.02 * SR)
            tt = np.arange(m) / SR
            knock = np.sin(2 * np.pi * 900.0 * tt) * np.exp(-tt / 0.004)
            add_circular(out, int((start_s + k * 0.055) * SR), knock, pan=-0.6, gain=0.04 * (1.0 - k / 20.0))
    out = reverb_circular(out, reverb_ir(rng, 2.0, 0.4, brightness=8000.0), wet=0.18)
    return normalise(out, rms_dbfs=-24.0)


def field_ecology_cue(seed: int = 9002) -> np.ndarray:
    """Field Ecology: a soft camera shutter and a pencil note."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(0.9 * SR))
    for start, f in ((0.0, 3800.0), (0.06, 2600.0)):  # shutter: two quick mechanical clicks
        m = int(0.03 * SR)
        tt = np.arange(m) / SR
        click = spectral_filter(noise(rng, m), lo=1500.0, hi=7000.0) * np.exp(-tt / 0.006)
        add_linear(out, int(start * SR), click / np.std(click) * 0.4 + np.sin(2 * np.pi * f * tt) * np.exp(-tt / 0.004) * 0.3)
    m = int(0.45 * SR)
    tt = np.arange(m) / SR
    scratch = spectral_filter(noise(rng, m), lo=2500.0, hi=9000.0) * (0.5 + 0.5 * np.sin(2 * np.pi * 9.0 * tt)) ** 2 * env_ar(m, 0.02, 0.1)
    add_linear(out, int(0.3 * SR), scratch / np.std(scratch) * 0.12)
    return normalise(fade_edges(out, 0.001, 0.1), peak_dbfs=-12.0)


def lynx_call(seed: int = 9003) -> np.ndarray:
    """A lynx's low, wavering moan, heard from a distance (an original synthetic impression, not a recording)."""
    rng = np.random.default_rng(seed)
    n = int(1.8 * SR)
    t = np.arange(n) / SR
    f = 260.0 + 90.0 * np.sin(np.pi * t / t[-1]) + 12.0 * np.sin(2 * np.pi * 6.0 * t)
    phase = 2 * np.pi * np.cumsum(f) / SR
    voice = sum(np.sin(k * phase) / (k ** 1.3) for k in range(1, 7)) * np.sin(np.pi * t / t[-1]) ** 1.5
    breath = spectral_filter(noise(rng, n), lo=400.0, hi=2500.0) * np.sin(np.pi * t / t[-1]) ** 2
    out = spectral_filter(voice + breath / np.std(breath) * 0.08, hi=2200.0, order=1)  # distance
    out = reverb_linear(out, reverb_ir(rng, 2.0, 0.5, brightness=4000.0), wet=0.35)
    return normalise(fade_edges(out, 0.05, 0.3), peak_dbfs=-10.0)


# ------------------------------------------------------------------------------------- Project Deep Blue (W05)

def dock_bed(seed: int = 10001, seconds: float = 32.0) -> np.ndarray:
    """Research dock: water lapping at pilings, sea wind, a generator hum, a mooring rope creaking."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros((n, 2))
    wind = spectral_filter(noise(rng, n, 2), lo=150.0, hi=2500.0, tilt=-0.6)
    out += wind / np.std(wind) * (0.6 + 0.4 * smooth_random(rng, n, seconds, 4))[:, None] * 0.25
    for _ in range(int(seconds * 1.2)):  # laps: short filtered swells
        m = int(rng.uniform(0.4, 0.9) * SR)
        tt = np.arange(m) / SR
        lap = spectral_filter(noise(rng, m), lo=200.0, hi=1800.0) * np.sin(np.pi * tt / tt[-1]) ** 3
        add_circular(out, int(rng.uniform(0, seconds) * SR), lap / np.std(lap), pan=rng.uniform(-0.7, 0.7), gain=0.08)
    for freq, amp in ((62.5, 0.05), (125.0, 0.03), (187.5, 0.015)):  # generator, on the loop grid (k/32 Hz)
        for ch in range(2):
            out[:, ch] += amp * np.sin(2 * np.pi * freq * t + rng.uniform(0, 6.28))
    for start_s in (5.0, 18.0, 27.0):  # rope creaks
        m = int(0.6 * SR)
        tt = np.arange(m) / SR
        f = 420.0 * (1.0 + 0.1 * np.sin(2 * np.pi * 7.0 * tt))
        creak = np.sign(np.sin(2 * np.pi * np.cumsum(f) / SR)) * env_ar(m, 0.08, 0.25)
        add_circular(out, int(start_s * SR), spectral_filter(creak, lo=300.0, hi=2000.0), pan=0.5, gain=0.03)
    out = reverb_circular(out, reverb_ir(rng, 1.5, 0.35, brightness=6000.0), wet=0.15)
    return normalise(out, rms_dbfs=-24.0)


def underwater_bed(seed: int = 10002, seconds: float = 30.0) -> np.ndarray:
    """Submerged: deep low-passed rumble, quiet regulator breathing with bubbles every 5 s, a distant song."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    out = np.zeros((n, 2))
    rumble = spectral_filter(noise(rng, n, 2), lo=25.0, hi=260.0, tilt=-0.8)
    out += rumble / np.std(rumble) * 0.35
    for index in range(6):  # breathing: inhale hiss, exhale bubble cluster (kept quiet: not intrusive)
        start = index * 5.0
        m = int(1.2 * SR)
        tt = np.arange(m) / SR
        hiss = spectral_filter(noise(rng, m), lo=600.0, hi=3000.0) * np.sin(np.pi * tt / tt[-1]) ** 2
        add_circular(out, int(start * SR), hiss / np.std(hiss), gain=0.025)
        for _ in range(18):
            bm = int(rng.uniform(0.01, 0.03) * SR)
            btt = np.arange(bm) / SR
            f = rng.uniform(300.0, 900.0)
            bubble = np.sin(2 * np.pi * (f * btt + 3000.0 * btt ** 2)) * np.exp(-btt / (bm / SR / 3.0)) * env_ar(bm, 0.0, bm / SR * 0.4)
            add_circular(out, int((start + 1.6 + rng.uniform(0, 1.2)) * SR), bubble, pan=rng.uniform(-0.3, 0.3), gain=0.04)
    for start_s in (8.0, 22.0):  # distant song (an original synthetic glide, not an animal recording)
        m = int(3.5 * SR)
        tt = np.arange(m) / SR
        f = 180.0 + 120.0 * np.sin(np.pi * tt / tt[-1]) ** 2
        song = np.sin(2 * np.pi * np.cumsum(f) / SR) * np.sin(np.pi * tt / tt[-1]) ** 2
        add_circular(out, int(start_s * SR), spectral_filter(song, hi=800.0), pan=-0.4, gain=0.06)
    out = reverb_circular(out, reverb_ir(rng, 3.0, 1.0, brightness=1500.0), wet=0.4)
    return normalise(out, rms_dbfs=-26.0)


def echo_pulse_cue(seed: int = 10003) -> np.ndarray:
    """Echo Pulse: a soft sonar ping and two fainter returns (moderate pitch, low-passed: never piercing)."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(2.2 * SR))
    for start, gain in ((0.0, 1.0), (0.45, 0.35), (0.8, 0.18)):
        m = int(0.9 * SR)
        tt = np.arange(m) / SR
        ping = np.sin(2 * np.pi * 900.0 * tt) * np.exp(-tt / 0.18) * env_ar(m, 0.004, 0.2)
        add_linear(out, int(start * SR), ping * gain)
    out = spectral_filter(out, hi=2500.0, order=1)
    out = reverb_linear(out, reverb_ir(rng, 1.5, 0.5, brightness=2500.0), wet=0.3)
    return normalise(fade_edges(out, 0.002, 0.3), peak_dbfs=-10.0)


# ------------------------------------------------------------------------------------ The Last Train Home (W06)

def yard_bed(seed: int = 11001, seconds: float = 32.0) -> np.ndarray:
    """Snowy rail yard: cold wind, fine snow hiss, creaking cold metal, a distant engine idling (on the loop grid)."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros((n, 2))
    gust = 0.4 + 0.6 * smooth_random(rng, n, seconds, 4)
    wind = spectral_filter(noise(rng, n, 2), lo=200.0, hi=3000.0, tilt=-0.5)
    out += wind / np.std(wind) * gust[:, None] * 0.3
    snow = spectral_filter(noise(rng, n, 2), lo=4000.0, hi=10000.0)
    out += snow / np.std(snow) * gust[:, None] * 0.03
    idle = np.zeros(n)
    for freq, amp in ((31.25, 1.0), (62.5, 0.6), (93.75, 0.3)):  # engine idle, k/32 Hz
        idle += amp * np.sin(2 * np.pi * freq * t + rng.uniform(0, 6.28))
    idle *= 0.7 + 0.3 * (0.5 + 0.5 * np.sin(2 * np.pi * 4.0 * t)) ** 2  # chug
    out += spectral_filter(idle, hi=300.0, order=1)[:, None] * 0.12
    for _ in range(5):  # cold metal creaks
        m = int(0.5 * SR)
        tt = np.arange(m) / SR
        f = rng.uniform(500.0, 900.0) * (1.0 + 0.05 * np.sin(2 * np.pi * 11.0 * tt))
        creak = np.sin(2 * np.pi * np.cumsum(f) / SR) * env_ar(m, 0.05, 0.3) * 0.5
        add_circular(out, int(rng.uniform(0, seconds) * SR), creak, pan=rng.uniform(-0.8, 0.8), gain=0.03)
    out = reverb_circular(out, reverb_ir(rng, 2.0, 0.5, brightness=5000.0), wet=0.2)
    return normalise(out, rms_dbfs=-24.0)


def train_depart_cue(seed: int = 11002) -> np.ndarray:
    """Departure: a two-tone whistle, brake release, then wheel clacks speeding up (stereo)."""
    rng = np.random.default_rng(seed)
    seconds = 6.0
    n = int(seconds * SR)
    out = np.zeros((n, 2))
    m = int(1.2 * SR)
    tt = np.arange(m) / SR
    whistle = (np.sin(2 * np.pi * 440.0 * tt) + np.sin(2 * np.pi * 554.0 * tt) + 0.3 * np.sin(2 * np.pi * 880.0 * tt)) * env_ar(m, 0.08, 0.3)
    breath = spectral_filter(noise(rng, m), lo=800.0, hi=3000.0) * env_ar(m, 0.08, 0.3)
    w = whistle * 0.3 + breath / np.std(breath) * 0.05
    out[:m] += np.stack([w * 0.8, w], axis=1)
    m = int(0.6 * SR)
    hiss = spectral_filter(noise(rng, m), lo=1500.0, hi=8000.0) * np.exp(-np.arange(m) / SR / 0.2)
    add_linear(out[:, 0], int(1.3 * SR), hiss / np.std(hiss) * 0.15)
    add_linear(out[:, 1], int(1.3 * SR), hiss / np.std(hiss) * 0.15)
    position, gap = 2.0, 0.55
    while position < seconds - 0.2:
        for offset in (0.0, 0.11):  # clack-clack
            cm = int(0.05 * SR)
            ctt = np.arange(cm) / SR
            clack = spectral_filter(noise(rng, cm), lo=300.0, hi=2500.0) * np.exp(-ctt / 0.012)
            add_circular(out, int((position + offset) * SR), clack / np.std(clack), pan=rng.uniform(-0.2, 0.2), gain=0.18)
        position += gap
        gap = max(0.25, gap * 0.9)
    out = reverb_linear(out, reverb_ir(rng, 1.5, 0.4), wet=0.2)
    return normalise(fade_edges(out, 0.01, 0.5), peak_dbfs=-8.0)


def train_command_cue(seed: int = 11003) -> np.ndarray:
    """Train Command: a heavy relay clunk and a rising power hum."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(1.0 * SR))
    m = int(0.08 * SR)
    tt = np.arange(m) / SR
    clunk = np.sin(2 * np.pi * 120.0 * tt) * np.exp(-tt / 0.02) + spectral_filter(noise(rng, m), lo=200.0, hi=2000.0) * np.exp(-tt / 0.01) * 0.3
    add_linear(out, 0, clunk)
    m = int(0.8 * SR)
    tt = np.arange(m) / SR
    hum = np.sin(2 * np.pi * np.cumsum(100.0 + 60.0 * tt) / SR) * env_ar(m, 0.1, 0.3) * 0.4
    add_linear(out, int(0.1 * SR), hum)
    return normalise(fade_edges(out, 0.002, 0.15), peak_dbfs=-10.0)


# ------------------------------------------------------------------------------------------- Dreamwalker (W07)

def dream_bed(seed: int = 12001, seconds: float = 32.0) -> np.ndarray:
    """Floating sea: an airy lydian pad that breathes slowly, sparse glass bells, soft air (07 audio direction:
    airy tonal motifs, glass harmonics, a soft pulse, no fatiguing highs and no chaotic stereo movement)."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros((n, 2))
    grid = 1.0 / seconds  # every partial sits on the loop grid, so the loop is seamless
    breath = 0.6 + 0.4 * (0.5 + 0.5 * np.sin(2 * np.pi * 8 * grid * t))  # soft pulse, 4 s period
    for index, note in enumerate((51, 58, 63, 67, 69, 74)):  # Eb lydian colour (A natural)
        freq = round(midi_hz(note) / grid) * grid
        drift = 0.5 + 0.5 * smooth_random(rng, n, seconds, 3)
        voice = np.sin(2 * np.pi * freq * t + rng.uniform(0, 6.28)) + 0.2 * np.sin(2 * np.pi * 2 * freq * t + rng.uniform(0, 6.28))
        pan = (-0.35, 0.35)[index % 2] * (0.5 + 0.5 * index / 5)
        left, right = pan_gains(pan)
        voice = voice * drift * breath * (0.16 if note < 60 else 0.1)
        out[:, 0] += voice * left
        out[:, 1] += voice * right
    air = spectral_filter(noise(rng, n, 2), lo=300.0, hi=2500.0, tilt=-0.5)
    out += air / np.std(air) * (0.3 + 0.7 * smooth_random(rng, n, seconds, 2))[:, None] * 0.04
    for _ in range(7):  # glass bells, placed around the loop
        note = rng.choice((75, 79, 81, 86))
        ping = bell(midi_hz(note), 3.0, rng, partials=((1.0, 1.0, 1.0), (2.0, 0.3, 0.6), (3.01, 0.12, 0.3)))
        add_circular(out, int(rng.uniform(0, seconds) * SR), ping, pan=rng.uniform(-0.5, 0.5), gain=0.05)
    out = spectral_filter(out, hi=6000.0, order=1)
    out = reverb_circular(out, reverb_ir(rng, 3.0, 0.8, brightness=4500.0), wet=0.35)
    return normalise(out, rms_dbfs=-24.0)


def dream_gravity_cue(seed: int = 12002) -> np.ndarray:
    """Gravity turns: a falling glide that stops and reverses into a rising air sweep, ending on a glass ping."""
    rng = np.random.default_rng(seed)
    seconds = 1.6
    n = int(seconds * SR)
    out = np.zeros(n)
    m = int(0.55 * SR)
    tt = np.arange(m) / SR
    glide = np.sin(2 * np.pi * np.cumsum(520.0 * np.exp(-tt * 2.6)) / SR) * env_ar(m, 0.02, 0.2) * 0.35
    add_linear(out, 0, glide)
    m = int(0.7 * SR)
    centre = np.geomspace(250.0, 2500.0, m)
    sweep = band_noise_sweep(rng, m, centre) * env_ar(m, 0.25, 0.25) * 0.12
    add_linear(out, int(0.45 * SR), sweep)
    add_linear(out, int(1.0 * SR), bell(midi_hz(81), 0.6, rng) * 0.25)
    out = reverb_linear(out, reverb_ir(rng, 1.2, 0.4, brightness=4000.0), wet=0.25)
    return normalise(fade_edges(out, 0.002, 0.3), peak_dbfs=-10.0)


def dream_time_cue(seed: int = 12003) -> np.ndarray:
    """Time turns: a reversed glass swell that resolves into the same note played forward."""
    rng = np.random.default_rng(seed)
    seconds = 1.8
    n = int(seconds * SR)
    out = np.zeros(n)
    swell = bell(midi_hz(74), 0.8, rng)[::-1] * np.linspace(0.0, 1.0, int(0.8 * SR)) * 0.3
    add_linear(out, 0, swell)
    add_linear(out, int(0.8 * SR), bell(midi_hz(74), 0.9, rng) * 0.3)
    add_linear(out, int(0.8 * SR), bell(midi_hz(81), 0.7, rng) * 0.12)
    out = reverb_linear(out, reverb_ir(rng, 1.4, 0.5, brightness=4000.0), wet=0.3)
    return normalise(fade_edges(out, 0.01, 0.3), peak_dbfs=-10.0)


# ------------------------------------------------------------------------------------------------- Primeval (W08)

def basin_bed(seed: int = 13001, seconds: float = 32.0) -> np.ndarray:
    """Fern floodplain: warm humid air, a dense insect bed, distant water, fern rustle and a far herd rumble."""
    rng = np.random.default_rng(seed)
    n = int(seconds * SR)
    t = np.arange(n) / SR
    out = np.zeros((n, 2))
    gust = 0.5 + 0.5 * smooth_random(rng, n, seconds, 3)
    air = spectral_filter(noise(rng, n, 2), lo=150.0, hi=2000.0, tilt=-0.6)
    out += air / np.std(air) * gust[:, None] * 0.12
    for centre, rate in ((4200.0, 31.0), (5600.0, 47.0), (3300.0, 23.0)):  # insects: band noise pulsed on the loop grid
        band = spectral_filter(noise(rng, n), lo=centre * 0.85, hi=centre * 1.15)
        rate = round(rate * seconds) / seconds
        pulse = (0.5 + 0.5 * np.sin(2 * np.pi * rate * t)) ** 3
        swell = 0.4 + 0.6 * smooth_random(rng, n, seconds, 2)
        voice = band / np.std(band) * pulse * swell * 0.035
        left, right = pan_gains(rng.uniform(-0.6, 0.6))
        out[:, 0] += voice * left
        out[:, 1] += voice * right
    water = spectral_filter(noise(rng, n, 2), lo=300.0, hi=1500.0)
    out += water / np.std(water) * 0.04
    rumble = np.zeros(n)
    for freq in (round(24.0 * seconds) / seconds, round(31.0 * seconds) / seconds):  # far herd, below 40 Hz
        rumble += np.sin(2 * np.pi * freq * t + rng.uniform(0, 6.28))
    out += (rumble * (0.3 + 0.7 * smooth_random(rng, n, seconds, 2)) * 0.05)[:, None]
    for _ in range(6):  # fern rustles
        m = int(0.6 * SR)
        rustle = spectral_filter(noise(rng, m), lo=1500.0, hi=6000.0) * env_ar(m, 0.15, 0.35)
        add_circular(out, int(rng.uniform(0, seconds) * SR), rustle / np.std(rustle), pan=rng.uniform(-0.8, 0.8), gain=0.03)
    out = reverb_circular(out, reverb_ir(rng, 1.8, 0.5, brightness=5000.0), wet=0.2)
    return normalise(out, rms_dbfs=-24.0)


def field_study_cue(seed: int = 13002) -> np.ndarray:
    """Field Study: a scanner's two soft chirps, then a recorder click (distinct from Field Ecology's shutter)."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(0.9 * SR))
    for start, f0, f1 in ((0.0, 1400.0, 1900.0), (0.16, 1600.0, 2200.0)):
        add_linear(out, int(start * SR), chirp(f0, f1, 0.1, harmonic2=0.1) * 0.3)
    m = int(0.03 * SR)
    click = spectral_filter(noise(rng, m), lo=800.0, hi=5000.0) * np.exp(-np.arange(m) / SR / 0.006)
    add_linear(out, int(0.38 * SR), click / np.std(click) * 0.15)
    out = reverb_linear(out, reverb_ir(rng, 0.6, 0.2, brightness=5000.0), wet=0.15)
    return normalise(fade_edges(out, 0.002, 0.15), peak_dbfs=-10.0)


def triceratops_call(seed: int = 13003) -> np.ndarray:
    """Herd call impression: a low, nasal honk with a falling tail, heard at a distance (synthetic placeholder)."""
    rng = np.random.default_rng(seed)
    seconds = 2.4
    m = int(1.4 * SR)
    tt = np.arange(m) / SR
    freq = 95.0 + 25.0 * np.exp(-tt * 3.0) - 15.0 * tt
    phase = 2 * np.pi * np.cumsum(freq) / SR
    voice = sum(amp * np.sin(k * phase) for k, amp in ((1, 1.0), (2, 0.6), (3, 0.45), (4, 0.25), (5, 0.15)))
    voice = spectral_filter(voice * env_ar(m, 0.12, 0.5), lo=60.0, hi=1200.0)
    out = np.zeros(int(seconds * SR))
    add_linear(out, 0, voice)
    out = reverb_linear(out, reverb_ir(rng, 2.0, 0.6, brightness=2500.0), wet=0.4)
    return normalise(fade_edges(out, 0.01, 0.5), peak_dbfs=-10.0)


def guardian_steps(seed: int = 13004) -> np.ndarray:
    """The guardian's footfalls: two heavy, slow steps with ground thump and debris (the patrol is learnable by ear)."""
    rng = np.random.default_rng(seed)
    seconds = 3.0
    out = np.zeros(int(seconds * SR))
    for start in (0.05, 1.1):
        m = int(0.6 * SR)
        tt = np.arange(m) / SR
        thump = np.sin(2 * np.pi * (38.0 + 20.0 * np.exp(-tt * 12.0)) * tt) * np.exp(-tt / 0.18)
        debris = spectral_filter(noise(rng, m), lo=300.0, hi=3000.0) * np.exp(-tt / 0.05) * 0.15
        add_linear(out, int(start * SR), thump + debris)
    out = reverb_linear(out, reverb_ir(rng, 1.5, 0.5, brightness=1500.0), wet=0.3)
    return normalise(fade_edges(out, 0.002, 0.4), peak_dbfs=-6.0)


def guardian_rumble(seed: int = 13005) -> np.ndarray:
    """The guardian notices you: a deep closed-mouth rumble that you feel more than hear (not a movie roar)."""
    rng = np.random.default_rng(seed)
    seconds = 3.2
    m = int(2.2 * SR)
    tt = np.arange(m) / SR
    freq = 32.0 + 6.0 * np.sin(2 * np.pi * 0.7 * tt)
    phase = 2 * np.pi * np.cumsum(freq) / SR
    body = np.sin(phase) + 0.5 * np.sin(2 * phase) + 0.25 * np.sin(3 * phase)
    breath = spectral_filter(noise(rng, m), lo=80.0, hi=600.0)
    rumble = (body * 0.8 + breath / np.std(breath) * 0.25) * env_ar(m, 0.4, 0.8)
    out = np.zeros(int(seconds * SR))
    add_linear(out, 0, spectral_filter(rumble, hi=900.0))
    out = reverb_linear(out, reverb_ir(rng, 1.8, 0.6, brightness=1200.0), wet=0.3)
    return normalise(fade_edges(out, 0.02, 0.5), peak_dbfs=-6.0)


# ------------------------------------------------------------------------------------------ Encounters (M13)

def hunter_glide(seed: int = 14001) -> np.ndarray:
    """The Deep Blue hunter moving: a slow, low, whale-like groan under a water swell (its patrol is learnable by ear)."""
    rng = np.random.default_rng(seed)
    seconds = 3.4
    m = int(2.6 * SR)
    tt = np.arange(m) / SR
    freq = 55.0 + 18.0 * np.sin(np.pi * tt / 2.6)
    phase = 2 * np.pi * np.cumsum(freq) / SR
    groan = (np.sin(phase) + 0.4 * np.sin(2.01 * phase) + 0.2 * np.sin(3.02 * phase)) * env_ar(m, 0.6, 1.2)
    swell = spectral_filter(noise(rng, m), lo=60.0, hi=400.0)
    swell = swell / np.std(swell) * 0.2 * env_ar(m, 1.0, 1.0)
    out = np.zeros(int(seconds * SR))
    add_linear(out, 0, spectral_filter(groan * 0.8 + swell, hi=700.0))
    out = reverb_linear(out, reverb_ir(rng, 2.5, 0.7, brightness=900.0), wet=0.45)
    return normalise(fade_edges(out, 0.05, 0.6), peak_dbfs=-9.0)


def hunter_turn(seed: int = 14002) -> np.ndarray:
    """The hunter notices you: a burst of low clicks, then a rising groan (synthetic; a warning, not a jump scare)."""
    rng = np.random.default_rng(seed)
    seconds = 3.0
    out = np.zeros(int(seconds * SR))
    for index in range(7):
        m = int(0.05 * SR)
        tt = np.arange(m) / SR
        click = np.sin(2 * np.pi * rng.uniform(380.0, 460.0) * tt) * np.exp(-tt / 0.008)
        add_linear(out, int((0.05 + index * 0.07) * SR), click * 0.6)
    m = int(1.8 * SR)
    tt = np.arange(m) / SR
    freq = 45.0 + 40.0 * (tt / 1.8)
    phase = 2 * np.pi * np.cumsum(freq) / SR
    groan = (np.sin(phase) + 0.5 * np.sin(2 * phase)) * env_ar(m, 0.3, 0.9)
    add_linear(out, int(0.55 * SR), spectral_filter(groan, hi=800.0))
    out = reverb_linear(out, reverb_ir(rng, 2.2, 0.6, brightness=1200.0), wet=0.35)
    return normalise(fade_edges(out, 0.002, 0.5), peak_dbfs=-7.0)


def lure_beacon(seed: int = 14003) -> np.ndarray:
    """The old lure beacon flares: a lamp thump, then a slow ticking ping that carries through water."""
    rng = np.random.default_rng(seed)
    seconds = 3.2
    out = np.zeros(int(seconds * SR))
    m = int(0.3 * SR)
    tt = np.arange(m) / SR
    add_linear(out, 0, np.sin(2 * np.pi * 70.0 * tt) * np.exp(-tt / 0.07) * 0.6)
    for index in range(5):
        m = int(0.4 * SR)
        tt = np.arange(m) / SR
        ping = np.sin(2 * np.pi * 640.0 * tt) * np.exp(-tt / 0.1) * env_ar(m, 0.003, 0.2)
        add_linear(out, int((0.35 + index * 0.55) * SR), ping * (0.5 - index * 0.06))
    out = spectral_filter(out, hi=2000.0, order=1)
    out = reverb_linear(out, reverb_ir(rng, 1.8, 0.5, brightness=1800.0), wet=0.35)
    return normalise(fade_edges(out, 0.002, 0.4), peak_dbfs=-10.0)


def sentinel_wake(seed: int = 14004) -> np.ndarray:
    """The dream sentinel sees you: stone grinding into a hollow chord that folds back on itself (time reversing)."""
    rng = np.random.default_rng(seed)
    seconds = 3.2
    out = np.zeros(int(seconds * SR))
    m = int(0.9 * SR)
    grind = spectral_filter(noise(rng, m), lo=120.0, hi=900.0)
    grind = grind / np.std(grind) * 0.25 * env_ar(m, 0.1, 0.5)
    add_linear(out, 0, grind)
    m = int(2.0 * SR)
    tt = np.arange(m) / SR
    chord = sum(np.sin(2 * np.pi * f * tt) * g for f, g in ((110.0, 0.5), (164.8, 0.35), (233.1, 0.25)))
    swell = chord * env_ar(m, 0.9, 0.9)
    add_linear(out, int(0.6 * SR), swell[::-1] * 0.5 + swell * 0.3)
    out = reverb_linear(out, reverb_ir(rng, 2.4, 0.65, brightness=2500.0), wet=0.4)
    return normalise(fade_edges(out, 0.01, 0.5), peak_dbfs=-8.0)


# ------------------------------------------------------------------------- Movement systems (M14-M17)

def hull_scrape(seed: int = 15001) -> np.ndarray:
    """The submersible's hull scraping rock: a jagged metal grind over a low creak (it holds; a warning, not damage)."""
    rng = np.random.default_rng(seed)
    seconds = 1.8
    n = int(1.2 * SR)
    tt = np.arange(n) / SR
    grind = spectral_filter(noise(rng, n), lo=250.0, hi=2600.0)
    grind = grind / np.std(grind)
    judder = 0.55 + 0.45 * np.abs(np.sin(2 * np.pi * 9.0 * tt + rng.uniform(0, np.pi)))
    grind = grind * judder * env_ar(n, 0.02, 0.5) * 0.35
    freq = 95.0 - 25.0 * (tt / 1.2)
    creak = np.sin(2 * np.pi * np.cumsum(freq) / SR) * env_ar(n, 0.1, 0.6) * 0.5
    out = np.zeros(int(seconds * SR))
    add_linear(out, 0, grind + spectral_filter(creak, hi=600.0))
    out = spectral_filter(out, hi=3000.0, order=1)  # heard through the hull and water
    out = reverb_linear(out, reverb_ir(rng, 1.4, 0.5, brightness=1500.0), wet=0.3)
    return normalise(fade_edges(out, 0.003, 0.4), peak_dbfs=-9.0)


def train_brake(seed: int = 15002) -> np.ndarray:
    """The emergency brake: a wheel squeal over an air-brake hiss, settling to a stop."""
    rng = np.random.default_rng(seed)
    seconds = 2.6
    n = int(2.2 * SR)
    tt = np.arange(n) / SR
    freq = 2150.0 + 60.0 * np.sin(2 * np.pi * 7.0 * tt) - 300.0 * (tt / 2.2)
    squeal = (np.sin(2 * np.pi * np.cumsum(freq) / SR) + 0.2 * np.sin(4 * np.pi * np.cumsum(freq) / SR)) * env_ar(n, 0.08, 0.7) * 0.22
    hiss = spectral_filter(noise(rng, n), lo=2500.0, hi=8000.0)
    hiss = hiss / np.std(hiss) * 0.12 * np.exp(-tt / 0.9)
    out = np.zeros(int(seconds * SR))
    add_linear(out, 0, squeal + hiss)
    m = int(0.3 * SR)
    t2 = np.arange(m) / SR
    add_linear(out, int(2.1 * SR), np.sin(2 * np.pi * 60.0 * t2) * np.exp(-t2 / 0.08) * 0.4)  # the stop: a buffer thud
    out = reverb_linear(out, reverb_ir(rng, 1.2, 0.4, brightness=5000.0), wet=0.2)
    return normalise(fade_edges(out, 0.01, 0.3), peak_dbfs=-10.0)


def trial_checkpoint(seed: int = 15003) -> np.ndarray:
    """A time-trial gate passed: one clear glass ping."""
    rng = np.random.default_rng(seed)
    out = bell(1318.5, 0.9, rng) * 0.6
    out = reverb_linear(np.pad(out, (0, int(0.4 * SR))), reverb_ir(rng, 1.2, 0.4, brightness=7000.0), wet=0.3)
    return normalise(fade_edges(out, 0.002, 0.2), peak_dbfs=-12.0)


def trial_finish(seed: int = 15004) -> np.ndarray:
    """The trial finished: a rising three-note glass arpeggio."""
    rng = np.random.default_rng(seed)
    out = np.zeros(int(2.0 * SR))
    for index, note in enumerate((76, 81, 88)):
        add_linear(out, int(index * 0.16 * SR), bell(midi_hz(note), 1.4, rng) * 0.45)
    out = reverb_linear(out, reverb_ir(rng, 1.6, 0.5, brightness=7000.0), wet=0.35)
    return normalise(fade_edges(out, 0.002, 0.3), peak_dbfs=-10.0)


def presence_rush(seed: int = 15005) -> np.ndarray:
    """The presence gives chase: footsteps on old boards quickening under a rush of cold air (learnable, never a shriek)."""
    rng = np.random.default_rng(seed)
    seconds = 2.8
    out = np.zeros(int(seconds * SR))
    when = 0.0
    gap = 0.42
    for index in range(8):
        m = int(0.2 * SR)
        tt = np.arange(m) / SR
        thud = np.sin(2 * np.pi * rng.uniform(70.0, 90.0) * tt) * np.exp(-tt / 0.05)
        board = spectral_filter(noise(rng, m), lo=300.0, hi=1500.0) * np.exp(-tt / 0.025)
        add_linear(out, int(when * SR), (thud * 0.6 + board / np.std(board) * 0.07) * (0.6 + 0.05 * index))
        when += gap
        gap *= 0.85
    n = int(2.4 * SR)
    air = band_noise_sweep(rng, n, np.linspace(300.0, 1400.0, n)) * env_ar(n, 1.2, 0.8) * 0.12
    add_linear(out, int(0.2 * SR), air)
    out = spectral_filter(out, hi=2200.0, order=1)
    out = reverb_linear(out, reverb_ir(rng, 1.5, 0.45, brightness=2000.0), wet=0.3)
    return normalise(fade_edges(out, 0.005, 0.3), peak_dbfs=-9.0)


def guardian_charge(seed: int = 15006) -> np.ndarray:
    """The guardian commits to a chase: heavy footfalls closing fast under a low, rising growl."""
    rng = np.random.default_rng(seed)
    seconds = 3.0
    out = np.zeros(int(seconds * SR))
    when = 0.0
    gap = 0.5
    for index in range(6):
        m = int(0.35 * SR)
        tt = np.arange(m) / SR
        foot = np.sin(2 * np.pi * rng.uniform(38.0, 46.0) * tt) * np.exp(-tt / 0.09)
        add_linear(out, int(when * SR), foot * (0.5 + 0.08 * index))
        when += gap
        gap *= 0.88
    n = int(2.6 * SR)
    tt = np.arange(n) / SR
    freq = 60.0 + 30.0 * (tt / 2.6)
    growl = np.sin(2 * np.pi * np.cumsum(freq) / SR) * (0.6 + 0.4 * np.sin(2 * np.pi * 23.0 * tt))
    add_linear(out, int(0.2 * SR), spectral_filter(growl * env_ar(n, 0.6, 0.8) * 0.35, hi=500.0))
    out = reverb_linear(out, reverb_ir(rng, 2.0, 0.55, brightness=1200.0), wet=0.3)
    return normalise(fade_edges(out, 0.005, 0.4), peak_dbfs=-8.0)


# ------------------------------------------------------------------------------------------------ catalog

SOUNDS = [
    # name, function, loop, bus, unreal content folder, world, category, description
    ("SW_HubBed", hub_bed, True, "Ambience", "/Game/Core/Audio/Slice", "W00", "Ambience bed",
     "Concourse: ventilation, deep structural resonance, distant gate pulses, far metal resonances"),
    ("SW_MeridianTheme", meridian_theme, True, "Music", "/Game/Core/Audio/Slice", "Shared", "Music layer",
     "Meridian motif placeholder: D minor pad (i-VI-III-VII) with sparse bell melody; shared hub/Echoes layer"),
    ("SW_CanopyBed", canopy_bed, True, "Ambience", "/Game/Core/Audio/Slice", "W01", "Ambience bed",
     "Echoes canopy: wind, leaves, bird calls, insects, water drips, far stream"),
    ("SW_UI_Interact", ui_interact, False, "Ui", "/Game/Core/Audio/UI", "Shared", "UI", "Interaction / dialogue advance click"),
    ("SW_UI_Positive", ui_positive, False, "Ui", "/Game/Core/Audio/UI", "Shared", "UI", "Objective / quest completed chime"),
    ("SW_UI_Refuse", ui_refuse, False, "Ui", "/Game/Core/Audio/UI", "Shared", "UI", "Soft refusal ('Not yet', locked gate)"),
    ("SW_UI_Save", ui_save, False, "Ui", "/Game/Core/Audio/UI", "Shared", "UI", "Progress saved tick"),
    ("SW_MemoryVision_Activate", memory_vision_activate, False, "Sfx", "/Game/Core/Audio/Abilities", "W01", "Ability",
     "Memory Vision activation: reversed tonal breath with a soft transient"),
    ("SW_Ability_Fail", ability_fail, False, "Sfx", "/Game/Core/Audio/Abilities", "Shared", "Ability",
     "Ability refused (no target / no charges)"),
    ("SW_Gate_Travel", gate_travel, False, "Sfx", "/Game/Core/Audio/Gates", "W00", "Gate", "Gate activation and travel rush"),
    # Chapter 2 (appended: earlier files keep their dither seeds, so they stay byte-identical)
    ("SW_RainBed", rain_bed, True, "Ambience", "/Game/Core/Audio/W02", "W02", "Ambience bed",
     "Last Signal street: rain, droplets, transformer hum, distant traffic, far transit chime"),
    ("SW_TensionPulse", tension_pulse, True, "Music", "/Game/Core/Audio/W02", "W02", "Music layer",
     "Detection layer: 100 bpm low pulse, off-beat ticks, quiet minor-second pad"),
    ("SW_SignalHijack", hijack_cue, False, "Sfx", "/Game/Core/Audio/Abilities", "W02", "Ability",
     "Signal Hijack activation: data chirps and a rising digital sweep"),
    ("SW_Detected", detected_sting, False, "Sfx", "/Game/Core/Audio/W02", "W02", "Security",
     "Detection sting: two-tone alarm (tritone)"),
    # Chapter 3
    ("SW_HouseTone", house_tone, True, "Ambience", "/Game/Core/Audio/W03", "W03", "Ambience bed",
     "House: low room tone, mains buzz, slow clock, wood creaks, distant plumbing"),
    ("SW_HouseDread", house_dread, True, "Music", "/Game/Core/Audio/W03", "W03", "Music layer",
     "Pressure layer: slow heartbeat under a soft low swell"),
    ("SW_SpatialEcho", spatial_echo_cue, False, "Sfx", "/Game/Core/Audio/Abilities", "W03", "Ability",
     "Spatial Echo: low spatial tone with thin high outlines"),
    ("SW_RoomShift", room_shift_cue, False, "Sfx", "/Game/Core/Audio/W03", "W03", "Room state",
     "Room-state change: subtle wood settling and a low exhale"),
    ("SW_PresenceSteps", presence_steps, False, "Creature", "/Game/Core/Audio/W03", "W03", "Presence",
     "The presence: four slow heavy footsteps, heard through a wall"),
    # Chapter 4
    ("SW_ForestBed", forest_bed, True, "Ambience", "/Game/Core/Audio/W04", "W04", "Ambience bed",
     "Wild Earth forest edge: leaf wind, songbirds, distant stream, woodpecker"),
    ("SW_FieldEcology", field_ecology_cue, False, "Sfx", "/Game/Core/Audio/Abilities", "W04", "Ability",
     "Field Ecology: soft camera shutter and pencil note"),
    ("SW_CallLynx", lynx_call, False, "Creature", "/Game/Core/Audio/W04", "W04", "Wildlife call",
     "Lynx call impression: low wavering moan at a distance (synthetic)"),
    # Chapter 5
    ("SW_DockBed", dock_bed, True, "Ambience", "/Game/Core/Audio/W05", "W05", "Ambience bed",
     "Research dock: lapping water, sea wind, generator hum, rope creaks"),
    ("SW_UnderwaterBed", underwater_bed, True, "Ambience", "/Game/Core/Audio/W05", "W05", "Ambience bed",
     "Submerged: low rumble, quiet breathing and bubbles, distant synthetic song"),
    ("SW_EchoPulse", echo_pulse_cue, False, "Sfx", "/Game/Core/Audio/Abilities", "W05", "Ability",
     "Echo Pulse: soft sonar ping with two fainter returns"),
    # Chapter 6
    ("SW_YardBed", yard_bed, True, "Ambience", "/Game/Core/Audio/W06", "W06", "Ambience bed",
     "Snowy rail yard: cold wind, snow hiss, creaking metal, distant engine idle"),
    ("SW_TrainDepart", train_depart_cue, False, "Vehicle", "/Game/Core/Audio/W06", "W06", "Train",
     "Departure: two-tone whistle, brake release, accelerating wheel clacks"),
    ("SW_TrainCommand", train_command_cue, False, "Sfx", "/Game/Core/Audio/Abilities", "W06", "Ability",
     "Train Command: relay clunk and rising power hum"),
    # Chapter 7
    ("SW_DreamBed", dream_bed, True, "Ambience", "/Game/Core/Audio/W07", "W07", "Ambience bed",
     "Floating sea: airy lydian pad with a slow breath, sparse glass bells, soft air"),
    ("SW_DreamGravity", dream_gravity_cue, False, "Sfx", "/Game/Core/Audio/W07", "W07", "Dream rule",
     "Gravity turns: falling glide reversing into a rising air sweep and a glass ping"),
    ("SW_DreamTime", dream_time_cue, False, "Sfx", "/Game/Core/Audio/W07", "W07", "Dream rule",
     "Time turns: reversed glass swell resolving into the same note played forward"),
    # Chapter 8
    ("SW_BasinBed", basin_bed, True, "Ambience", "/Game/Core/Audio/W08", "W08", "Ambience bed",
     "Fern floodplain: humid air, insect bed, distant water, fern rustle, far herd rumble"),
    ("SW_FieldStudy", field_study_cue, False, "Sfx", "/Game/Core/Audio/Abilities", "W08", "Ability",
     "Field Study: two soft scanner chirps and a recorder click"),
    ("SW_CallTriceratops", triceratops_call, False, "Creature", "/Game/Core/Audio/W08", "W08", "Wildlife call",
     "Triceratops call impression: low nasal honk with a falling tail (synthetic)"),
    ("SW_GuardianSteps", guardian_steps, False, "Creature", "/Game/Core/Audio/W08", "W08", "Predator",
     "The guardian's footfalls: two heavy slow steps with ground thump"),
    ("SW_GuardianRumble", guardian_rumble, False, "Creature", "/Game/Core/Audio/W08", "W08", "Predator",
     "The guardian notices you: deep closed-mouth rumble (synthetic, not a roar)"),
    # Encounters (M13)
    ("SW_HunterGlide", hunter_glide, False, "Creature", "/Game/Core/Audio/W05", "W05", "Predator",
     "The canyon hunter moving: slow low whale-like groan under a water swell"),
    ("SW_HunterTurn", hunter_turn, False, "Creature", "/Game/Core/Audio/W05", "W05", "Predator",
     "The hunter notices you: a burst of low clicks, then a rising groan (synthetic)"),
    ("SW_LureBeacon", lure_beacon, False, "Sfx", "/Game/Core/Audio/W05", "W05", "Lure",
     "The old lure beacon flares: lamp thump and a slow ticking ping"),
    ("SW_SentinelWake", sentinel_wake, False, "Creature", "/Game/Core/Audio/W07", "W07", "Guardian",
     "The dream sentinel sees you: stone grind into a hollow chord that folds back on itself"),
    ("SW_HullScrape", hull_scrape, False, "Vehicle", "/Game/Core/Audio/W05", "W05", "Submersible",
     "The submersible's hull scraping rock: jagged grind over a low creak"),
    ("SW_TrainBrake", train_brake, False, "Vehicle", "/Game/Core/Audio/W06", "W06", "Train",
     "Emergency brake: wheel squeal over an air-brake hiss, then the stop"),
    ("SW_TrialCheckpoint", trial_checkpoint, False, "Sfx", "/Game/Core/Audio/W07", "W07", "Trial",
     "A time-trial gate passed: one clear glass ping"),
    ("SW_TrialFinish", trial_finish, False, "Sfx", "/Game/Core/Audio/W07", "W07", "Trial",
     "Time trial finished: a rising three-note glass arpeggio"),
    ("SW_PresenceRush", presence_rush, False, "Creature", "/Game/Core/Audio/W03", "W03", "Pursuit",
     "The presence gives chase: quickening footsteps under a rush of cold air"),
    ("SW_GuardianCharge", guardian_charge, False, "Creature", "/Game/Core/Audio/W08", "W08", "Pursuit",
     "The guardian commits to a chase: heavy footfalls closing under a rising growl"),
]


def to_pcm16(x: np.ndarray, seed: int) -> bytes:
    """TPDF-dithered 16-bit little-endian PCM."""
    rng = np.random.default_rng(seed)
    dither = (rng.uniform(-0.5, 0.5, x.shape) + rng.uniform(-0.5, 0.5, x.shape))
    pcm = np.clip(np.round(x * 32767.0 + dither), -32768, 32767).astype("<i2")
    return pcm.tobytes()


def wav_bytes(x: np.ndarray, seed: int) -> bytes:
    channels = 1 if x.ndim == 1 else x.shape[1]
    buffer = io.BytesIO()
    with wave.open(buffer, "wb") as handle:
        handle.setnchannels(channels)
        handle.setsampwidth(2)
        handle.setframerate(SR)
        handle.writeframes(to_pcm16(x, seed))
    return buffer.getvalue()


def measure(x: np.ndarray, loop: bool) -> dict:
    stereo = x if x.ndim == 2 else x[:, None]
    diffs = np.abs(np.diff(stereo, axis=0))
    typical_step = float(np.percentile(diffs, 99.9))
    seam = float(np.max(np.abs(stereo[0] - stereo[-1]))) if loop else 0.0
    return {
        "rmsDbfs": round(db(float(np.sqrt(np.mean(stereo ** 2)))), 2),
        "peakDbfs": round(db(float(np.max(np.abs(stereo)))), 2),
        "dcOffset": round(float(np.max(np.abs(stereo.mean(axis=0)))), 6),
        "seamStep": round(seam, 6),
        "typicalStep999": round(typical_step, 6),
        "startAbs": round(float(np.max(np.abs(stereo[0]))), 6),
        "endAbs": round(float(np.max(np.abs(stereo[-1]))), 6),
    }


def check(name: str, loop: bool, metrics: dict) -> list[str]:
    problems = []
    if metrics["peakDbfs"] > -0.9:
        problems.append(f"{name}: peak {metrics['peakDbfs']} dBFS (clipping risk)")
    if metrics["dcOffset"] > 0.002:
        problems.append(f"{name}: DC offset {metrics['dcOffset']}")
    if loop and metrics["seamStep"] > metrics["typicalStep999"]:
        problems.append(f"{name}: loop seam step {metrics['seamStep']} exceeds the 99.9th percentile step {metrics['typicalStep999']}")
    if not loop and (metrics["startAbs"] > 0.01 or metrics["endAbs"] > 0.001):
        problems.append(f"{name}: one-shot does not start/end at silence (click risk)")
    return problems


def render_all() -> tuple[dict[str, bytes], list[dict], list[str]]:
    files: dict[str, bytes] = {}
    manifest: list[dict] = []
    problems: list[str] = []
    for index, (name, func, loop, bus, folder, world, category, description) in enumerate(SOUNDS):
        x = func()
        metrics = measure(x, loop)
        problems += check(name, loop, metrics)
        data = wav_bytes(x, seed=90000 + index)
        files[f"{name}.wav"] = data
        manifest.append({
            "name": name,
            "file": f"SourceArt/Audio/Generated/{name}.wav",
            "contentPath": f"{folder}/{name}",
            "loop": loop,
            "bus": bus,
            "world": world,
            "category": category,
            "description": description,
            "seconds": round(x.shape[0] / SR, 3),
            "sampleRate": SR,
            "bitDepth": 16,
            "channels": 1 if x.ndim == 1 else 2,
            "sha256": hashlib.sha256(data).hexdigest(),
            **metrics,
        })
    return files, manifest, problems


REGISTER = REPO_ROOT / "Docs" / "AUDIO_REGISTER.csv"
REGISTER_PREFIX = "GEN-AUD-"


def register_rows(manifest: list[dict], existing: dict[str, dict], today: str) -> list[dict]:
    """AUDIO_REGISTER.csv rows for the generated sounds. A row keeps its date while its file is unchanged."""
    rows = []
    for entry in manifest:
        audio_id = REGISTER_PREFIX + entry["name"]
        short_hash = entry["sha256"][:12]
        previous = existing.get(audio_id)
        date = previous["DownloadDate"] if previous and short_hash in (previous.get("Notes") or "") else today
        rows.append({
            "AudioID": audio_id,
            "AssetName": entry["contentPath"],
            "World": entry["world"],
            "Category": entry["category"],
            "SourceURL": GENERATOR,
            "Creator": "THE MERIDIAN project (procedural generator written with Claude Code)",
            "License": "Project-original",
            "CommercialUse": "Yes (project-owned)",
            "Attribution": "No",
            "DownloadDate": date,
            "SourceFile": entry["file"],
            "Modified": "No",
            "ValidationStatus": "NEEDS_REVIEW",
            "Notes": (f"{entry['description']}. Placeholder: replace, or approve after listening tests on headphones "
                      f"and speakers (decision 0004). sha256 {short_hash}"),
            "EditHistory": "Synthesised by the generator (seeded, deterministic); seam, clipping and DC checks passed",
            "SampleRate": str(entry["sampleRate"]),
            "BitDepth": str(entry["bitDepth"]),
            "ChannelLayout": "Stereo" if entry["channels"] == 2 else "Mono",
            "LoudnessTarget": f"RMS {entry['rmsDbfs']} dBFS, peak {entry['peakDbfs']} dBFS (not LUFS-measured)",
            "LoopPoints": "Whole file (seamless circular render)" if entry["loop"] else "One-shot",
            "AttenuationProfile": "2D (non-spatial)",
            "Bus": entry["bus"],
            "Tags": "placeholder;procedural",
            "SubtitleNeeded": "No",
            "LocalizationStatus": "N/A",
            "TestScene": "Tools/Build/RunAutoplay.ps1 (hub + Echoes)",
        })
    return rows


def updated_register_text(manifest: list[dict], today: str) -> tuple[str, str]:
    """Returns (current text, text with the generated rows replaced) for Docs/AUDIO_REGISTER.csv."""
    current = REGISTER.read_text(encoding="utf-8-sig") if REGISTER.is_file() else ""
    reader = csv.DictReader(io.StringIO(current))
    columns = reader.fieldnames or []
    kept, existing = [], {}
    for row in reader:
        if (row.get("AudioID") or "").startswith(REGISTER_PREFIX):
            existing[row["AudioID"]] = row
        else:
            kept.append(row)
    out = io.StringIO()
    writer = csv.DictWriter(out, fieldnames=columns, lineterminator="\n")
    writer.writeheader()
    for row in kept + register_rows(manifest, existing, today):
        writer.writerow({column: row.get(column, "") for column in columns})
    return current, out.getvalue()


def main(argv: list[str]) -> int:
    check_only = "--check" in argv
    files, manifest, problems = render_all()
    manifest_bytes = (json.dumps({"generator": GENERATOR, "sampleRate": SR, "sounds": manifest}, indent=2) + "\n").encode("utf-8")
    for entry in manifest:
        print(f"{entry['name']:<26} {'loop' if entry['loop'] else 'once':<5} {entry['seconds']:>6.2f}s "
              f"{entry['channels']}ch rms {entry['rmsDbfs']:>6.1f} peak {entry['peakDbfs']:>5.1f} "
              f"seam {entry['seamStep']:.4f}/{entry['typicalStep999']:.4f}")
    current_register, new_register = updated_register_text(manifest, datetime.date.today().isoformat())
    if check_only:
        for name, data in list(files.items()) + [("manifest.json", manifest_bytes)]:
            path = OUT_DIR / name
            if not path.is_file() or path.read_bytes() != data:
                problems.append(f"{name}: differs from the file on disk (regenerate)")
        if current_register.replace("\r\n", "\n") != new_register:
            problems.append("Docs/AUDIO_REGISTER.csv: generated-audio rows are out of date (regenerate)")
    else:
        OUT_DIR.mkdir(parents=True, exist_ok=True)
        for name, data in files.items():
            (OUT_DIR / name).write_bytes(data)
        (OUT_DIR / "manifest.json").write_bytes(manifest_bytes)
        REGISTER.write_text(new_register, encoding="utf-8", newline="")
        print(f"wrote {len(files)} sounds + manifest.json to {OUT_DIR}; updated {REGISTER.name}")
    for problem in problems:
        print("PROBLEM:", problem)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
