"""Essais simulés, pour essayer l'analyse sans robot.

Le modèle est très simplifié : un pendule inversé, dont la commande agit avec un
petit retard. Ses résultats ne prédisent PAS le comportement du vrai robot.

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import math
import random

from .protocol import format_datalog

DEFAULT_GAINS = {
    "filter_alpha": 0.98, "speed_kp": 0.1, "speed_ki": 0.0, "speed_kd": 0.0, "max_angle": 0.1,
    "angle_kp": 700.0, "angle_ki": 0.0, "angle_kd": 60.0, "max_cmd": 100.0,
}
DT = 0.005
FALL_RAD = 0.5


def clamp(v, limit):
    return max(-limit, min(limit, v))


def simulate(gains=None, seconds=12.0, seed=None):
    """Renvoie le texte qu'enverrait le robot après cet essai."""
    g = dict(DEFAULT_GAINS, **(gains or {}))
    rng = random.Random(seed)
    angle, rate, speed, force = 0.05, 0.0, 0.0, 0.0
    integral = 0.0
    rows, stop = [], 0
    t0 = rng.randint(8000, 60000)
    push_at = rng.uniform(4.0, 6.0)  # quelqu'un pousse un peu le robot

    for i in range(int(seconds / DT)):
        t = i * DT
        measured = angle + rng.gauss(0, 0.0015)
        target = clamp(-g["speed_kp"] * speed, g["max_angle"])
        error = target - measured
        integral = clamp(integral + g["angle_ki"] * error * DT, g["max_cmd"])
        cmd = clamp(g["angle_kp"] * error + integral - g["angle_kd"] * rate, g["max_cmd"])

        force += (cmd - force) * DT / 0.03                       # retard des moteurs : 30 ms
        accel = 75.0 * math.sin(angle) + 0.42 * force            # gravité + moteurs
        if push_at <= t < push_at + 0.05:
            accel += 18.0
        rate += accel * DT
        angle += rate * DT
        speed += (-0.03 * force - 0.4 * speed) * DT

        rows.append((t0 + round(t * 1000), round(measured * 1000), round(target * 1000),
                     round(speed * 1000), round(cmd * 10)))
        if abs(angle) > FALL_RAD:
            stop = 2
            break
    if not stop:
        stop = 2  # à la fin, on couche le robot à la main pour arrêter l'enregistrement
        for j in range(120):
            rows.append((rows[-1][0] + 5, round(angle * 1000 + 510 * (j / 119) ** 2), 0, rows[-1][3], 0))
    return format_datalog(g, stop, rows)
