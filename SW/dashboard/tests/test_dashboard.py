"""Tests du tableau de bord, sans robot :  python3 -m unittest discover tests

Un faux robot répond sur un port série virtuel, et un faux module « bleak »
remplace le Bluetooth.
"""

import json
import os
import struct
import sys
import tempfile
import threading
import time
import types
import unittest
import urllib.error
import urllib.request
from pathlib import Path
import re

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from leguily import analysis, demo, protocol
from leguily.hub import Hub
from leguily.links import has
from leguily.server import make_server, safe_name

LOG = "\x1b[1;33m[00:01:02.150,000] <wrn> safety: batterie faible : 10320 mV\x1b[0m\r\n"


def wait(condition, seconds=6):
    end = time.time() + seconds
    while time.time() < end:
        if condition():
            return True
        time.sleep(0.02)
    return False


class Protocol(unittest.TestCase):
    def test_frame(self):
        data = struct.pack("<hhhhhhhHBBH", -1234, 56, 100, -200, 210, -1000, 1000, 12600, 1, 255, 230)
        f = protocol.parse_frame(data)
        self.assertEqual((f["angle_deg"], f["speed_left"], f["battery_mv"], f["seq"]), (-12.34, -200, 12600, 255))
        self.assertEqual(protocol.parse_frame(struct.pack("<i", 12600)), {"battery_mv": 12600})
        self.assertIsNone(protocol.parse_frame(b"\x01"))

    def test_log(self):
        p = protocol.parse_log(protocol.clean_line(LOG))
        self.assertEqual(p, {"level": "wrn", "module": "safety", "uptime_ms": 62150,
                             "message": "batterie faible : 10320 mV"})
        self.assertEqual(protocol.parse_log("*** Booting Zephyr ***")["level"], "raw")

    def test_datalog(self):
        trial = protocol.parse_datalog_text(demo.simulate(seed=1))
        self.assertTrue(trial.complete)
        self.assertEqual(trial.gains["angle_kp"], 700)
        self.assertEqual(protocol.parse_datalog_text(
            protocol.format_datalog(trial.gains, trial.stop_mode, trial.rows)).rows, trial.rows)

    def test_datalog_with_logs_inside(self):
        lines = demo.simulate(seed=1).splitlines()
        lines.insert(40, LOG)
        lines[60] = "[00:00:09.000,000] <inf> con" + lines[60]
        trial = protocol.parse_datalog_text("\n".join(lines))
        self.assertTrue(trial.complete)

    def test_lost_line_is_seen(self):
        lines = demo.simulate(seed=1).splitlines()
        del lines[100]
        self.assertFalse(protocol.parse_datalog_text("\n".join(lines)).complete)

    def test_states(self):
        names = {"IDLE": "repos", "BALANCE": "équilibre", "FALLEN": "chute",
                 "FAULT": "défaut", "LOW_BATTERY": "batterie faible"}
        header = Path(__file__).resolve().parents[2] / "src/services/robot_mode/robot_mode.h"
        found = re.findall(r"ROBOT_(\w+) = (\d+)", header.read_text(encoding="utf-8"))
        self.assertEqual({int(n): names[k] for k, n in found}, protocol.STATES)


class Analysis(unittest.TestCase):
    @staticmethod
    def rows(angle, n=2000):
        return [(i * 5, round(angle(i * 0.005) * 1000), 0, 100, 0) for i in range(n)]

    def test_known_oscillation(self):
        import math
        rows = self.rows(lambda t: math.radians(2) * math.sin(2 * math.pi * 3 * t))
        m = analysis.analyse(rows, {"max_cmd": 100}, 3)["metrics"]
        self.assertAlmostEqual(m["osc_freq_hz"], 3, delta=0.1)
        self.assertAlmostEqual(m["osc_amp_deg"], 2, delta=0.1)
        self.assertAlmostEqual(m["rms_error_deg"], 2 / math.sqrt(2), delta=0.02)
        self.assertAlmostEqual(m["drift_m"], 1.0, delta=0.01)
        self.assertTrue(m["osc_clear"])

    def test_constant_lean(self):
        r = analysis.analyse(self.rows(lambda t: 0.02), {}, 3)
        self.assertAlmostEqual(r["metrics"]["mean_error_deg"], 1.146, places=2)
        self.assertFalse(r["metrics"]["osc_clear"])
        self.assertIn("l'avant", r["hints"][0][1])

    def test_fall_is_cut(self):
        self.assertAlmostEqual(analysis.analyse(self.rows(lambda t: 0), {}, 2)["metrics"]["end_s"], 8.995, places=2)

    def test_too_short(self):
        with self.assertRaises(ValueError):
            analysis.analyse(self.rows(lambda t: 0), {}, 2, 1.0, 1.01)

    def test_json(self):
        json.dumps(analysis.analyse(self.rows(lambda t: 0.05 * (1 - t / 5)), {}, 2))


class App(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.hub = Hub(Path(self.tmp.name))
        self.server = make_server(self.hub, 0)
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.url = f"http://127.0.0.1:{self.server.server_port}"

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.hub.close()
        self.tmp.cleanup()

    def call(self, path, body=None, headers=None):
        data = None if body is None else json.dumps(body).encode()
        if headers is None:
            headers = {"X-LeGuily": "1"}
        try:
            with urllib.request.urlopen(urllib.request.Request(self.url + path, data, headers), timeout=20) as r:
                return r.status, json.loads(r.read())
        except urllib.error.HTTPError as e:
            return e.code, json.loads(e.read())

    def test_trial_life(self):
        text = demo.simulate(seed=2)
        _, r = self.call("/api/import", {"text": text})
        self.assertEqual(self.call("/api/import", {"text": text})[1], r)
        path = f"/api/trials/{r['id']}"
        self.call(path, {"label": "KP 700 é", "stop_mode": 9})
        _, t = self.call(path)
        self.assertEqual((t["label"], t["stop_mode"]), ("KP 700 é", 2))
        self.assertEqual(len(t["series"]["t"]), t["count"])
        _, a = self.call(path + "/analysis?start=1&end=3")
        self.assertAlmostEqual(a["metrics"]["duration_s"], 2, places=1)
        _, e = self.call(path + "/csv", {})
        self.assertEqual(Path(e["path"]).read_text(encoding="utf-8").splitlines(), text.splitlines())
        _, b = self.call("/api/backup", {})
        self.assertTrue(Path(b["path"]).stat().st_size > 10000)
        self.call(path + "/delete", {})
        self.assertEqual(self.call("/api/trials")[1], [])
        self.assertEqual(self.hub.db.samples(r["id"]), [])

    def test_errors_are_readable(self):
        self.assertEqual(self.call("/api/import", {"text": "bonjour"})[0], 400)
        self.assertEqual(self.call("/api/trials/99")[0], 404)
        self.assertEqual(self.call("/api/usb/dump", {})[0], 400)
        self.assertEqual(self.call("/api/ble/command", {"hex": "02"})[0], 400)

    def test_other_sites_are_refused(self):
        self.assertEqual(self.call("/api/demo", {}, {})[0], 403)
        self.assertEqual(self.call("/api/trials", None, {"Host": "exemple.com"})[0], 403)
        self.assertNotEqual(self.call("/..%2f..%2fmain.py")[0], 200)
        self.assertNotIn("/", safe_name("../../etc/passwd"))

    @unittest.skipUnless(has("serial") and hasattr(os, "openpty"), "pyserial et un port virtuel sont nécessaires")
    def test_usb_robot(self):
        import tty
        robot, port = os.openpty()
        tty.setraw(port)
        text = demo.simulate(seed=5).splitlines()
        answers = [text[:200] + text[210:], text, None]
        asked = []

        def fake_robot():
            while True:
                try:
                    key = os.read(robot, 1)
                except OSError:
                    return
                if not key:
                    return
                if key == b"d":
                    asked.append(key)
                    lines = answers.pop(0) or ["#DATALOG_EMPTY"]
                    os.write(robot, LOG.encode())
                    for line in lines:
                        os.write(robot, (line + "\r\n").encode())

        robot_thread = threading.Thread(target=fake_robot, daemon=True)
        robot_thread.start()
        events = self.hub.subscribe()
        seen = []

        def got(state):
            while not events.empty():
                e = events.get()
                if e["type"] == "dump":
                    seen.append(e["state"])
            return state in seen

        self.call("/api/usb/connect", {"port": os.ttyname(port)})
        self.assertTrue(wait(lambda: self.hub.usb.connected))
        for state in ("partial", "saved", "empty"):
            self.assertEqual(self.call("/api/usb/dump", {})[0], 200)
            self.assertTrue(wait(lambda: got(state)), (state, seen))
        self.assertEqual(len(asked), 3)
        trials = self.hub.db.trials()
        self.assertEqual([(t["source"], t["complete"]) for t in trials], [("usb", True)])
        logs = [e for e in self.hub.db.logs() if e["origin"] == "robot"]
        self.assertEqual({(e["level"], e["module"]) for e in logs}, {("wrn", "safety")})
        self.call("/api/usb/disconnect", {})
        self.assertEqual(self.hub.states["usb"]["state"], "off")
        os.close(port)
        robot_thread.join(timeout=2)
        self.assertFalse(robot_thread.is_alive())
        os.close(robot)

    def test_silent_robot(self):
        self.hub.usb._serial = types.SimpleNamespace(write=lambda data: None)
        events = self.hub.subscribe()
        self.hub.request_dump()
        self.assertEqual(self.call("/api/usb/dump", {})[0], 400)
        found = []

        def error():
            while not events.empty():
                found.append(events.get().get("state"))
            return "error" in found
        self.assertTrue(wait(error, 8))
        self.hub.usb._serial = None

    def test_bluetooth(self):
        sent, clients = [], []

        class Client:
            def __init__(self, device, disconnected_callback):
                self.is_connected, self.lost = False, disconnected_callback
                clients.append(self)

            async def connect(self):
                self.is_connected = True

            async def start_notify(self, uuid, callback):
                self.notify = callback

            async def write_gatt_char(self, uuid, data, response):
                sent.append(bytes(data))

            async def disconnect(self):
                self.is_connected = False
                self.lost(self)

        class Scanner:
            @staticmethod
            async def discover(timeout, return_adv):
                named = lambda n: (types.SimpleNamespace(name=n), types.SimpleNamespace(local_name=n, rssi=-50))
                return {"A": named("Le_Guily"), "B": named("Casque")}

        sys.modules["bleak"] = types.SimpleNamespace(BleakClient=Client, BleakScanner=Scanner)
        try:
            _, robots = self.call("/api/ble/scan", {})
            self.assertEqual([r["name"] for r in robots], ["Le_Guily"])
            self.assertEqual(self.call("/api/ble/connect", robots[0])[0], 200)
            clients[0].notify(0, bytearray(struct.pack("<hhhhhhhHBBH", 100, 0, 0, 0, 0, 0, 0, 12000, 1, 1, 200)))
            self.call("/api/ble/command", {"hex": "013200"})
            self.call("/api/ble/disconnect", {})
            self.assertEqual(sent, [bytes([1, 50, 0]), bytes([2])])
            self.assertEqual(self.hub.states["ble"]["state"], "off")
            row = self.hub.db.db.execute("SELECT angle_deg, battery_mv FROM telemetry").fetchone()
            self.assertEqual(tuple(row), (1.0, 12000))
        finally:
            del sys.modules["bleak"]


if __name__ == "__main__":
    unittest.main()
