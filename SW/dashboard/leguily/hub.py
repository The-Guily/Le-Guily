"""Cœur de l'appli : relie les liaisons, la base de données et la fenêtre.

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import queue
import threading
import time

from . import analysis, demo, protocol
from .database import Database
from .links import BleLink, UsbLink, has

DUMP_TIMEOUT_S = 4  # sans nouvelle du robot pendant ce temps, on abandonne


class Hub:
    def __init__(self, data_dir):
        data_dir.mkdir(parents=True, exist_ok=True)
        self.data_dir = data_dir
        self.exports_dir = data_dir / "exports"
        self.db = Database(data_dir / "leguily.db")
        self.usb = UsbLink(self._usb_line, self._usb_state)
        self.ble = BleLink(self._ble_frame, self._ble_state)
        self.states = {"usb": {"state": "off", "name": ""}, "ble": {"state": "off", "name": ""}}
        self.sessions = {"usb": None, "ble": None}
        self.reader = protocol.DatalogReader()
        self.dump_at = None       # heure de la dernière nouvelle pendant une récupération
        self.partial = None       # dernier essai reçu incomplet, gardé si on le demande
        self._listeners = set()
        self._lock = threading.RLock()
        self._closing = threading.Event()
        threading.Thread(target=self._every_second, daemon=True).start()

    def close(self):
        if self._closing.is_set():
            return
        self._closing.set()
        self.ble.disconnect()
        self.usb.disconnect()
        self.db.close()

    def _every_second(self):
        while not self._closing.wait(1):
            self.db.commit()
            with self._lock:
                late = self.dump_at is not None and time.monotonic() - self.dump_at > DUMP_TIMEOUT_S
            if late:
                self._finish_dump()

    # --------------------------------------------------- messages à la fenêtre
    def subscribe(self):
        q = queue.Queue(maxsize=5000)
        with self._lock:
            self._listeners.add(q)
        return q

    def unsubscribe(self, q):
        with self._lock:
            self._listeners.discard(q)

    def publish(self, kind, **data):
        with self._lock:
            for q in list(self._listeners):
                try:
                    q.put_nowait({"type": kind, **data})
                except queue.Full:
                    self._listeners.discard(q)  # fenêtre fermée ou bloquée

    def log(self, origin, level, module, message, uptime_ms=None, session_id=None):
        entry = self.db.add_log(origin, level, module, message, uptime_ms, session_id)
        self.publish("log", entry=entry)

    def status(self):
        return {
            "usb": self.states["usb"],
            "ble": self.states["ble"],
            "modules": {"usb": has("serial"), "ble": has("bleak")},
            "database": str(self.db.path),
            "exports": str(self.exports_dir),
        }

    # ------------------------------------------------------------ liaisons
    def _set_state(self, link, state, name):
        with self._lock:
            before = self.states[link]["state"]
            self.states[link] = {"state": state, "name": name}
            if state == "on" and self.sessions[link] is None:
                self.sessions[link] = self.db.start_session(link, name)
            elif state == "off" and self.sessions[link] is not None:
                self.db.end_session(self.sessions[link])
                self.sessions[link] = None
        self.publish("link", link=link, state=state, name=name)
        words = {"on": ("inf", "connecté"), "off": ("inf", "déconnecté"),
                 "waiting": ("wrn", "en attente du port"), "connecting": ("inf", "connexion…")}
        if state != before and not self._closing.is_set():
            level, text = words[state]
            self.log("appli", level, link, f"{text} ({name})")

    def _usb_state(self, state, name):
        self._set_state("usb", state, name)

    def _ble_state(self, state, name):
        self._set_state("ble", state, name)

    def _ble_frame(self, data):
        self.publish("frame", hex=data.hex())
        frame = protocol.parse_frame(data)
        session = self.sessions["ble"]
        if frame and session is not None:
            self.db.add_telemetry(session, frame)

    def _usb_line(self, line):
        with self._lock:
            event = self.reader.feed(line)
            if event is not None and self.dump_at is not None:
                self.dump_at = time.monotonic()
        if event is None:
            p = protocol.parse_log(line)
            self.log("robot", p["level"], p["module"], p["message"], p["uptime_ms"], self.sessions["usb"])
        elif event == "empty":
            self.dump_at = None
            self.publish("dump", state="empty", message="Le robot n'a aucun essai en mémoire.")
        elif event == "begin":
            self.dump_at = time.monotonic()  # « d » a pu être tapé ailleurs : on suit quand même
        elif event == "end":
            self._finish_dump()
        elif event == "data":
            n = len(self.reader.trial.rows)
            if n % 100 == 0:
                self.publish("dump", state="progress", got=n, total=self.reader.trial.expected)

    # ----------------------------------------------------------- récupération
    def request_dump(self):
        with self._lock:
            if self.dump_at is not None:
                raise ValueError("Une récupération est déjà en cours.")
            self.reader.reset()
            self.usb.write(b"d")
            self.dump_at = time.monotonic()
        self.publish("dump", state="progress", got=0, total=0)

    def _finish_dump(self):
        with self._lock:
            if self.dump_at is None:
                return
            self.dump_at = None
            trial = self.reader.trial
            self.reader.reset()
        if trial is None:
            self.publish("dump", state="error", message="Le robot n'a pas répondu. Le firmware avec le datalog "
                                                        "est-il bien installé, et le robot arrêté ?")
        elif trial.complete:
            self.save_trial(trial, "usb", self.sessions["usb"])
        else:
            self.partial = trial
            self.publish("dump", state="partial", got=len(trial.rows), total=trial.expected,
                         message=f"Essai incomplet : {len(trial.rows)} lignes sur {trial.expected}. Il est toujours "
                                 "dans le robot, tu peux recommencer.")

    def keep_partial(self):
        trial, self.partial = self.partial, None
        if trial is None or len(trial.rows) < 10:
            raise ValueError("Il n'y a pas assez de lignes à garder.")
        return self.save_trial(trial, "usb", self.sessions["usb"])

    def save_trial(self, trial, source, session_id=None, label=""):
        if len(trial.rows) < 10:
            raise ValueError("Cet essai contient moins de 10 lignes, il n'y a rien à analyser.")
        known = self.db.find_trial(trial)
        if known:
            self.publish("dump", state="known", trial=known, message="Cet essai est déjà dans la base.")
            return known
        metrics = analysis.analyse(trial.rows, trial.gains, trial.stop_mode)["metrics"]
        trial_id = self.db.add_trial(trial, source, session_id, label, metrics)
        self.publish("dump", state="saved", trial=trial_id, message=f"Essai n° {trial_id} enregistré.")
        return trial_id

    def import_text(self, text):
        trial = protocol.parse_datalog_text(text)
        if trial is None:
            raise ValueError("Ce fichier ne contient pas de datalog (repère #DATALOG_BEGIN introuvable).")
        return self.save_trial(trial, "fichier")

    def demo_trial(self, gains):
        clean = {k: float(v) for k, v in (gains or {}).items() if k in protocol.GAIN_NAMES}
        trial = protocol.parse_datalog_text(demo.simulate(clean))
        return self.save_trial(trial, "demo", label="Simulation")

    def analyse(self, trial_id, start=None, end=None):
        trial = self.db.trial(trial_id)
        if trial is None:
            raise KeyError("Essai introuvable.")
        return analysis.analyse(self.db.samples(trial_id), trial["gains"], trial["stop_mode"], start, end)

    def series(self, trial_id):
        s = analysis.to_arrays(self.db.samples(trial_id))
        return {k: v.round(4).tolist() for k, v in s.items()}

    def trial_csv(self, trial_id):
        trial = self.db.trial(trial_id)
        if trial is None:
            raise KeyError("Essai introuvable.")
        return protocol.format_datalog(trial["gains"], trial["stop_mode"], self.db.samples(trial_id))
