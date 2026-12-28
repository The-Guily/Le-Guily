"""Formats échangés avec le robot : trames Bluetooth, logs Zephyr et datalog.

Ce fichier ne fait que traduire des octets ou du texte. Il n'ouvre aucune
liaison, il se teste donc sans robot.

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import re
import struct
from dataclasses import dataclass, field

UUID_SERVICE = "4c470001-0000-1000-8000-00805f9b34fb"
UUID_TELEMETRY = "4c470002-0000-1000-8000-00805f9b34fb"
UUID_COMMAND = "4c470003-0000-1000-8000-00805f9b34fb"
NAME_PREFIX = "Le_Guily"

CMD_STOP = bytes([0x02])

# Mêmes numéros que robot_mode.h
STATES = {0: "repos", 1: "équilibre", 2: "chute", 3: "défaut", 4: "batterie faible"}

# Mêmes noms que ceux envoyés par recorder.c
GAIN_NAMES = (
    "filter_alpha",
    "speed_kp",
    "speed_ki",
    "speed_kd",
    "max_angle",
    "angle_kp",
    "angle_ki",
    "angle_kd",
    "max_cmd",
)

FRAME = struct.Struct("<hhhhhhhHBBH")  # 20 octets, little-endian


def parse_frame(data):
    """Décode une trame de télémétrie. Renvoie None si elle est illisible."""
    if len(data) >= FRAME.size:
        v = FRAME.unpack_from(data)
        return {
            "angle_deg": v[0] / 100,
            "gyro_dps": v[1] / 10,
            "target_deg": v[2] / 100,
            "speed_left": v[3],
            "speed_right": v[4],
            "cmd_left": v[5],
            "cmd_right": v[6],
            "battery_mv": v[7],
            "state": v[8],
            "seq": v[9],
            "loop_us": v[10],
        }
    if len(data) == 4:  # ancien format : seulement la tension
        return {"battery_mv": struct.unpack("<i", data)[0]}
    return None


# ---------------------------------------------------------------- logs Zephyr

_ANSI = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")
_LOG = re.compile(r"\[(\d+):(\d\d):(\d\d)\.(\d{3}),?(\d{3})?\] <(err|wrn|inf|dbg)> ([^:\s]+): ?(.*)")


def clean_line(line):
    """Retire les couleurs du terminal et les caractères de contrôle."""
    return _ANSI.sub("", line).replace("\x00", "").strip("\r\n")


def parse_log(line):
    """Décode une ligne de log. Un texte sans format reconnu garde le niveau « raw »."""
    m = _LOG.search(line)
    if m:
        h, mn, s, ms = (int(m.group(i)) for i in range(1, 5))
        return {
            "level": m.group(6),
            "module": m.group(7),
            "uptime_ms": ((h * 60 + mn) * 60 + s) * 1000 + ms,
            "message": m.group(8),
        }
    level = "wrn" if "messages dropped" in line else "raw"
    return {"level": level, "module": "", "uptime_ms": None, "message": line}


# ------------------------------------------------------------------- datalog

_ROW = re.compile(r"(\d+);(-?\d+);(-?\d+);(-?\d+);(-?\d+)$")
_META = re.compile(r"#([a-z_]+)=(-?[0-9.]+)$")


@dataclass
class Trial:
    """Un essai reçu du robot. Unités : ms, mrad, mrad, mm/s, pour mille."""

    expected: int = 0
    stop_mode: int = 0
    gains: dict = field(default_factory=dict)
    rows: list = field(default_factory=list)
    ended: bool = False

    @property
    def complete(self):
        return self.ended and self.expected > 0 and len(self.rows) == self.expected


class DatalogReader:
    """Reconstruit un essai ligne par ligne.

    feed() renvoie :
      None      la ligne ne concerne pas le datalog (c'est sûrement un log)
      "begin"   un envoi commence
      "data"    une ligne utile a été rangée
      "end"     l'envoi est fini, l'essai est dans .trial
      "empty"   le robot n'a aucun essai en mémoire
    """

    def __init__(self):
        self.trial = None

    @property
    def active(self):
        return self.trial is not None and not self.trial.ended

    def reset(self):
        self.trial = None

    def feed(self, line):
        # « in » et non « == » : un log coupé peut précéder le repère sur la même ligne
        if "#DATALOG_EMPTY" in line:
            self.trial = None
            return "empty"
        if "#DATALOG_BEGIN" in line:
            self.trial = Trial()
            return "begin"
        if not self.active:
            return None
        if "#DATALOG_END" in line:
            self.trial.ended = True
            return "end"
        m = _META.search(line)
        if m:
            name, value = m.groups()
            if name == "lignes":
                self.trial.expected = int(value)
            elif name == "arret":
                self.trial.stop_mode = int(value)
            elif name in GAIN_NAMES:
                self.trial.gains[name] = float(value)
            return "data"
        if line.startswith("temps_ms;"):
            return "data"
        if _LOG.search(line):
            return None
        m = _ROW.search(line)
        if m:
            self.trial.rows.append(tuple(int(v) for v in m.groups()))
            return "data"
        return None


def parse_datalog_text(text):
    """Lit un fichier complet (capture de terminal ou export). Renvoie l'essai ou None."""
    reader = DatalogReader()
    for line in text.splitlines():
        if reader.feed(clean_line(line)) == "end":
            return reader.trial
    return reader.trial


CSV_HEADER = "temps_ms;angle_mrad;angle_voulu_mrad;vitesse_mm_s;commande_pour_mille"


def format_datalog(gains, stop_mode, rows):
    """Écrit un essai dans le format exact du robot."""
    out = ["#DATALOG_BEGIN", f"#lignes={len(rows)}", f"#arret={stop_mode}"]
    out += [f"#{n}={gains[n]:.6f}" for n in GAIN_NAMES if n in gains]
    out.append(CSV_HEADER)
    out += [";".join(str(v) for v in r) for r in rows]
    out.append("#DATALOG_END")
    return "\r\n".join(out) + "\r\n"
