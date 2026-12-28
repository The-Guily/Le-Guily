"""Base de données SQLite : essais, mesures, logs et sessions Bluetooth.

Un seul fichier : data/leguily.db (ignoré par Git).
On peut l'ouvrir avec « DB Browser for SQLite » pour écrire ses propres requêtes.

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import hashlib
import json
import sqlite3
import threading
import time

SCHEMA = """
CREATE TABLE IF NOT EXISTS sessions (
    id INTEGER PRIMARY KEY,
    started_at REAL NOT NULL,
    ended_at REAL,
    link TEXT NOT NULL,              -- 'usb' ou 'ble'
    name TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS trials (
    id INTEGER PRIMARY KEY,
    created_at REAL NOT NULL,
    session_id INTEGER REFERENCES sessions(id),
    source TEXT NOT NULL,            -- 'usb', 'fichier' ou 'demo'
    label TEXT NOT NULL DEFAULT '',
    notes TEXT NOT NULL DEFAULT '',
    tags TEXT NOT NULL DEFAULT '',
    stop_mode INTEGER NOT NULL,
    expected INTEGER NOT NULL,
    count INTEGER NOT NULL,
    complete INTEGER NOT NULL,
    duration_ms INTEGER NOT NULL,
    gains TEXT NOT NULL,             -- JSON
    metrics TEXT NOT NULL DEFAULT '{}',
    fingerprint TEXT NOT NULL UNIQUE
);
CREATE TABLE IF NOT EXISTS samples (
    trial_id INTEGER NOT NULL REFERENCES trials(id) ON DELETE CASCADE,
    idx INTEGER NOT NULL,
    time_ms INTEGER NOT NULL,
    angle_mrad INTEGER NOT NULL,
    target_mrad INTEGER NOT NULL,
    speed_mm_s INTEGER NOT NULL,
    cmd_permille INTEGER NOT NULL,
    PRIMARY KEY (trial_id, idx)
) WITHOUT ROWID;
CREATE TABLE IF NOT EXISTS logs (
    id INTEGER PRIMARY KEY,
    at REAL NOT NULL,
    session_id INTEGER REFERENCES sessions(id),
    origin TEXT NOT NULL,            -- 'robot' ou 'appli'
    level TEXT NOT NULL,             -- err, wrn, inf, dbg, raw
    module TEXT NOT NULL,
    uptime_ms INTEGER,
    message TEXT NOT NULL
);
CREATE INDEX IF NOT EXISTS logs_session ON logs(session_id, uptime_ms);
CREATE TABLE IF NOT EXISTS telemetry (
    id INTEGER PRIMARY KEY,
    session_id INTEGER NOT NULL REFERENCES sessions(id),
    at REAL NOT NULL,
    angle_deg REAL, gyro_dps REAL, target_deg REAL,
    speed_left INTEGER, speed_right INTEGER,
    cmd_left INTEGER, cmd_right INTEGER,
    battery_mv INTEGER, state INTEGER, loop_us INTEGER
);
CREATE INDEX IF NOT EXISTS telemetry_session ON telemetry(session_id);
"""

TELEMETRY_FIELDS = (
    "angle_deg", "gyro_dps", "target_deg", "speed_left", "speed_right",
    "cmd_left", "cmd_right", "battery_mv", "state", "loop_us",
)


def fingerprint(trial):
    """Empreinte du contenu : reconnaît un essai déjà enregistré."""
    raw = json.dumps([trial.stop_mode, sorted(trial.gains.items()), trial.rows])
    return hashlib.sha256(raw.encode()).hexdigest()


class Database:
    def __init__(self, path):
        self.path = path
        self.lock = threading.RLock()  # plusieurs threads utilisent la même connexion
        self.db = sqlite3.connect(str(path), check_same_thread=False)
        self.db.row_factory = sqlite3.Row
        self.db.execute("PRAGMA journal_mode=WAL")
        self.db.execute("PRAGMA foreign_keys=ON")
        self.db.executescript(SCHEMA)
        self.db.commit()

    def close(self):
        with self.lock:
            self.db.commit()
            self.db.close()

    def commit(self):
        with self.lock:
            self.db.commit()

    # ------------------------------------------------------------- sessions
    def start_session(self, link, name):
        with self.lock:
            cur = self.db.execute(
                "INSERT INTO sessions(started_at, link, name) VALUES (?, ?, ?)", (time.time(), link, name))
            self.db.commit()
            return cur.lastrowid

    def end_session(self, session_id):
        with self.lock:
            self.db.execute("UPDATE sessions SET ended_at = ? WHERE id = ?", (time.time(), session_id))
            self.db.commit()

    # --------------------------------------------------------------- essais
    def find_trial(self, trial):
        with self.lock:
            row = self.db.execute(
                "SELECT id FROM trials WHERE fingerprint = ?", (fingerprint(trial),)).fetchone()
        return row["id"] if row else None

    def add_trial(self, trial, source, session_id=None, label="", metrics=None):
        """Range un essai et ses mesures. Tout est écrit, ou rien."""
        duration = trial.rows[-1][0] - trial.rows[0][0]
        with self.lock, self.db:
            cur = self.db.execute(
                "INSERT INTO trials(created_at, session_id, source, label, stop_mode, expected, count,"
                " complete, duration_ms, gains, metrics, fingerprint) VALUES (?,?,?,?,?,?,?,?,?,?,?,?)",
                (time.time(), session_id, source, label, trial.stop_mode, trial.expected, len(trial.rows),
                 int(trial.complete), duration, json.dumps(trial.gains), json.dumps(metrics or {}),
                 fingerprint(trial)))
            trial_id = cur.lastrowid
            self.db.executemany(
                "INSERT INTO samples VALUES (?,?,?,?,?,?,?)",
                ((trial_id, i, *row) for i, row in enumerate(trial.rows)))
        return trial_id

    @staticmethod
    def _trial(row):
        d = dict(row)
        d["gains"] = json.loads(d["gains"])
        d["metrics"] = json.loads(d["metrics"])
        d["complete"] = bool(d["complete"])
        del d["fingerprint"]
        return d

    def trials(self):
        with self.lock:
            rows = self.db.execute("SELECT * FROM trials ORDER BY created_at DESC, id DESC").fetchall()
        return [self._trial(r) for r in rows]

    def trial(self, trial_id):
        with self.lock:
            row = self.db.execute("SELECT * FROM trials WHERE id = ?", (trial_id,)).fetchone()
        return self._trial(row) if row else None

    def samples(self, trial_id):
        with self.lock:
            rows = self.db.execute(
                "SELECT time_ms, angle_mrad, target_mrad, speed_mm_s, cmd_permille"
                " FROM samples WHERE trial_id = ? ORDER BY idx", (trial_id,)).fetchall()
        return [tuple(r) for r in rows]

    def update_trial(self, trial_id, **values):
        allowed = {k: str(v) for k, v in values.items() if k in ("label", "notes", "tags")}
        with self.lock:
            for key, value in allowed.items():  # key vient de la liste ci-dessus, jamais de l'extérieur
                self.db.execute(f"UPDATE trials SET {key} = ? WHERE id = ?", (value, trial_id))
            self.db.commit()

    def delete_trial(self, trial_id):
        with self.lock, self.db:
            self.db.execute("DELETE FROM trials WHERE id = ?", (trial_id,))

    # ----------------------------------------------------------------- logs
    def add_log(self, origin, level, module, message, uptime_ms=None, session_id=None):
        at = time.time()
        with self.lock:
            cur = self.db.execute(
                "INSERT INTO logs(at, session_id, origin, level, module, uptime_ms, message)"
                " VALUES (?,?,?,?,?,?,?)", (at, session_id, origin, level, module, uptime_ms, message))
        return {"id": cur.lastrowid, "at": at, "origin": origin, "level": level, "module": module,
                "uptime_ms": uptime_ms, "message": message}

    def logs(self, limit=1000):
        with self.lock:
            rows = self.db.execute(
                "SELECT id, at, origin, level, module, uptime_ms, message FROM logs"
                " ORDER BY id DESC LIMIT ?", (limit,)).fetchall()
        return [dict(r) for r in reversed(rows)]

    def trial_logs(self, trial_id):
        """Logs reçus pendant l'essai, si le câble USB était branché à ce moment-là."""
        trial = self.trial(trial_id)
        if not trial or trial["session_id"] is None:
            return []
        with self.lock:
            t = self.db.execute("SELECT MIN(time_ms) a, MAX(time_ms) b FROM samples WHERE trial_id = ?",
                                (trial_id,)).fetchone()
            rows = self.db.execute(
                "SELECT id, at, origin, level, module, uptime_ms, message FROM logs"
                " WHERE session_id = ? AND origin = 'robot' AND at <= ? AND uptime_ms BETWEEN ? AND ?"
                " ORDER BY id", (trial["session_id"], trial["created_at"], t["a"] - 2000, t["b"] + 5000)).fetchall()
        return [dict(r) for r in rows]

    # ----------------------------------------------------------- télémétrie
    def add_telemetry(self, session_id, frame):
        cols = ", ".join(TELEMETRY_FIELDS)
        marks = ", ".join("?" * len(TELEMETRY_FIELDS))
        with self.lock:
            self.db.execute(
                f"INSERT INTO telemetry(session_id, at, {cols}) VALUES (?, ?, {marks})",
                (session_id, time.time(), *(frame.get(f) for f in TELEMETRY_FIELDS)))

    # ----------------------------------------------------------- sauvegarde
    def backup(self, path):
        with self.lock:
            self.db.commit()
            target = sqlite3.connect(str(path))
            try:
                self.db.backup(target)
            finally:
                target.close()
