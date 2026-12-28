"""Analyse d'un essai : des nombres qui disent si le robot tient bien.

Toutes les fonctions prennent les mesures brutes du robot et ne modifient rien.

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import numpy as np

SETTLED_DEG = 1.0      # en dessous de cet écart, on considère le robot stable
SETTLED_FOR_S = 1.0    # ... s'il y reste au moins ce temps
SATURATED = 0.99       # part de la commande maximale à partir de laquelle on dit « à fond »
CUT_END_S = 1.0        # fin ignorée après une chute : on y voit la chute, pas le réglage
MIN_FREQ, MAX_FREQ = 0.2, 25.0
MIN_CYCLES = 3         # il faut voir au moins 3 allers-retours pour parler d'oscillation
OVERSHOOT_S = 2.0      # le dépassement se mesure au début, avant toute poussée
CLEAR_PEAK = 0.35      # part de l'énergie autour du pic pour parler d'une oscillation nette


def to_arrays(rows):
    """Passe des unités du robot à des unités lisibles : s, degrés, m/s, %."""
    a = np.asarray(rows, dtype=float)
    return {
        "t": (a[:, 0] - a[0, 0]) / 1000,
        "angle": np.degrees(a[:, 1] / 1000),
        "target": np.degrees(a[:, 2] / 1000),
        "speed": a[:, 3] / 1000,
        "cmd": a[:, 4] / 10,
    }


def default_window(t, stop_mode):
    """Partie de l'essai analysée si l'utilisateur ne choisit rien."""
    end = float(t[-1])
    if stop_mode == 2 and end > 3 * CUT_END_S:
        end -= CUT_END_S
    return 0.0, end


def spectrum(t, x):
    """Amplitude de chaque fréquence contenue dans le signal (transformée de Fourier)."""
    n = len(t)
    if n < 64 or t[-1] <= t[0]:
        return np.array([]), np.array([])
    grid = np.linspace(t[0], t[-1], n)       # pas régulier, même s'il manque des lignes
    y = np.interp(grid, t, x)
    y = y - np.polyval(np.polyfit(grid, y, 1), grid)
    w = np.hanning(n)
    amp = 2 * np.abs(np.fft.rfft(y * w)) / w.sum()
    freq = np.fft.rfftfreq(n, (grid[-1] - grid[0]) / (n - 1))
    low = max(MIN_FREQ, MIN_CYCLES / (grid[-1] - grid[0]))
    keep = (freq >= low) & (freq <= MAX_FREQ)
    return freq[keep], amp[keep]


def settling_time(t, error):
    """Instant à partir duquel l'écart reste petit pendant SETTLED_FOR_S. None si jamais."""
    start = None
    for ti, ok in zip(t, np.abs(error) <= SETTLED_DEG):
        if not ok:
            start = None
        elif start is None:
            start = ti
        if start is not None and ti - start >= SETTLED_FOR_S:
            return float(start - t[0])
    return None


def analyse(rows, gains, stop_mode, start=None, end=None):
    """Calcule les résultats d'un essai entre start et end (secondes)."""
    s = to_arrays(rows)
    t = s["t"]
    d0, d1 = default_window(t, stop_mode)
    start = d0 if start is None else max(0.0, start)
    end = d1 if end is None else min(float(t[-1]), end)
    keep = (t >= start) & (t <= end)
    if keep.sum() < 10:
        raise ValueError("La partie choisie est trop courte : il faut au moins 10 mesures.")

    t, angle, target, speed, cmd = (s[k][keep] for k in ("t", "angle", "target", "speed", "cmd"))
    error = angle - target
    dt = np.diff(t)
    max_cmd = gains.get("max_cmd") or 100.0

    freq, amp = spectrum(t, error)
    osc_freq = osc_amp = None
    osc_clear = False
    if len(freq) and amp.max() > 0:
        k = int(np.argmax(amp))
        osc_freq, osc_amp = float(freq[k]), float(amp[k])
        power = amp ** 2
        osc_clear = bool(power[max(0, k - 2):k + 3].sum() / power.sum() >= CLEAR_PEAK and osc_amp >= 0.2)

    first = error[0]
    overshoot = None
    if abs(first) >= 0.5:  # sans écart au départ, parler de dépassement n'a pas de sens
        early = error[t <= t[0] + OVERSHOOT_S]
        overshoot = max(0.0, float(np.max(-np.sign(first) * early) / abs(first) * 100))

    metrics = {
        "start_s": start,
        "end_s": end,
        "duration_s": float(t[-1] - t[0]),
        "rms_error_deg": float(np.sqrt(np.mean(error ** 2))),
        "mean_error_deg": float(np.mean(error)),
        "max_error_deg": float(np.max(np.abs(error))),
        "max_angle_deg": float(np.max(np.abs(angle))),
        "overshoot_pct": overshoot,
        "settling_s": settling_time(t, error),
        "osc_freq_hz": osc_freq,
        "osc_amp_deg": osc_amp,
        "osc_clear": osc_clear,
        "rms_cmd_pct": float(np.sqrt(np.mean(cmd ** 2))),
        "saturated_pct": float(np.mean(np.abs(cmd) >= SATURATED * max_cmd) * 100),
        "max_speed_m_s": float(np.max(np.abs(speed))),
        "drift_m": float(np.sum((speed[1:] + speed[:-1]) / 2 * dt)),
        "period_ms": float(np.median(dt) * 1000),
        "worst_gap_ms": float(np.max(dt) * 1000),
    }
    return {
        "metrics": metrics,
        "spectrum": {"freq": np.round(freq, 3).tolist(), "amp": np.round(amp, 4).tolist()},
        "hints": hints(metrics, gains),
    }


def hints(m, gains):
    """Pistes de réglage. Ce sont des hypothèses à vérifier, pas des certitudes."""
    out = []
    if m["duration_s"] < 3:
        out.append(["info", "Partie de moins de 3 s : les résultats sont peu fiables."])
    if m["saturated_pct"] >= 5:
        out.append(["warn", f"Moteurs à fond {m['saturated_pct']:.0f} % du temps : le régulateur demande plus "
                            "que ce qu'ils peuvent donner. Gain trop fort, ou robot trop penché au départ ?"])
    if m["osc_clear"]:
        out.append(["warn", f"Oscillation nette à {m['osc_freq_hz']:.1f} Hz ({m['osc_amp_deg']:.1f}° d'amplitude). "
                            "Pistes : baisser un peu ANGLE_KP, ou augmenter ANGLE_KD."])
    if abs(m["mean_error_deg"]) >= 0.5:
        side = "l'avant" if m["mean_error_deg"] > 0 else "l'arrière"
        out.append(["info", f"Le robot reste penché de {abs(m['mean_error_deg']):.1f}° vers {side} en moyenne. "
                            "Centre de gravité décalé, IMU montée de travers, ou ANGLE_KI à 0 ?"])
    if abs(m["drift_m"]) >= 0.5 and gains.get("speed_kp", 0) < 0.2:
        out.append(["info", f"Il a dérivé de {abs(m['drift_m']):.1f} m. Piste : la boucle de vitesse (SPEED_KP) "
                            "est peut-être trop faible."])
    if m["worst_gap_ms"] >= 3 * m["period_ms"]:
        out.append(["warn", f"Un trou de {m['worst_gap_ms']:.0f} ms dans les mesures (période normale : "
                            f"{m['period_ms']:.0f} ms) : ligne perdue pendant l'envoi, ou boucle en retard."])
    if not out:
        out.append(["ok", "Rien d'anormal détecté sur cette partie."])
    return out
