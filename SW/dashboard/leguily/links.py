"""Liaisons avec le robot : câble USB (logs et datalog) et Bluetooth (direct et pilotage).

Chaque liaison travaille dans son propre thread et prévient l'appli par des
fonctions qu'on lui donne au départ (callbacks).

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import asyncio
import importlib.util
import threading
import time
from concurrent.futures import TimeoutError as FutureTimeout

from . import protocol

ZEPHYR_VID = 0x2FE3  # identifiant USB déclaré par le firmware (CONFIG_CDC_ACM_SERIAL_VID)


def has(module):
    return importlib.util.find_spec(module) is not None


class UsbLink:
    """Lit le port série USB, et se reconnecte tout seul si la carte redémarre."""

    def __init__(self, on_line, on_state):
        self.on_line = on_line      # on_line(texte)
        self.on_state = on_state    # on_state("off" | "waiting" | "on", nom)
        self.port = None
        self._serial = None
        self._thread = None
        self._stop = threading.Event()
        self._write_lock = threading.Lock()

    @staticmethod
    def ports():
        if not has("serial"):
            return []
        from serial.tools import list_ports
        found = []
        for p in list_ports.comports():
            if p.vid is None:  # ports Bluetooth et internes du Mac : sans intérêt ici
                continue
            found.append({"device": p.device, "name": p.product or p.description or p.device,
                          "robot": p.vid == ZEPHYR_VID})
        return sorted(found, key=lambda p: not p["robot"])

    @property
    def connected(self):
        return self._serial is not None

    def connect(self, port):
        self.disconnect()
        self.port = port
        self._stop = threading.Event()
        self._thread = threading.Thread(target=self._run, args=(port, self._stop), daemon=True)
        self._thread.start()

    def disconnect(self):
        self._stop.set()
        thread, self._thread = self._thread, None
        if thread and thread is not threading.current_thread():
            thread.join(timeout=3)

    def write(self, data):
        with self._write_lock:
            if self._serial is None:
                raise ConnectionError("Le câble USB n'est pas connecté.")
            self._serial.write(data)

    def _run(self, port, stop):
        import serial
        last_state = None

        def state(value):
            nonlocal last_state
            if value != last_state:
                last_state = value
                self.on_state(value, port)

        while not stop.is_set():
            try:
                link = serial.Serial(port, 115200, timeout=0.1, write_timeout=2)
            except (OSError, ValueError):
                state("waiting")  # débranché, ou carte en train de redémarrer
                stop.wait(1)
                continue
            self._serial = link
            state("on")
            pending = b""
            try:
                while not stop.is_set():
                    pending += link.read(max(1, link.in_waiting))
                    *lines, pending = pending.split(b"\n")
                    for raw in lines:
                        text = protocol.clean_line(raw.decode("utf-8", "replace"))
                        if text.strip():
                            self.on_line(text)
                    pending = pending[-4096:]  # une ligne sans fin ne doit pas remplir la mémoire
            except (OSError, TypeError):
                pass  # câble débranché pendant la lecture
            finally:
                with self._write_lock:
                    self._serial = None
                try:
                    link.close()
                except OSError:
                    pass
        state("off")


class BleLink:
    """Bluetooth : reçoit la télémétrie et envoie les commandes."""

    def __init__(self, on_frame, on_state):
        self.on_frame = on_frame    # on_frame(octets)
        self.on_state = on_state    # on_state("off" | "connecting" | "on", nom)
        self._client = None
        self._devices = {}
        self._loop = asyncio.new_event_loop()
        threading.Thread(target=self._loop.run_forever, daemon=True).start()

    def _call(self, coroutine, timeout):
        future = asyncio.run_coroutine_threadsafe(coroutine, self._loop)
        try:
            return future.result(timeout)
        except (TimeoutError, FutureTimeout):  # deux types différents avant Python 3.11
            future.cancel()
            raise ConnectionError("Le Bluetooth ne répond pas.") from None

    @property
    def connected(self):
        return self._client is not None and self._client.is_connected

    def scan(self, seconds=4):
        return self._call(self._scan(seconds), seconds + 10)

    async def _scan(self, seconds):
        from bleak import BleakScanner
        found = await BleakScanner.discover(timeout=seconds, return_adv=True)
        robots = []
        for address, (device, adv) in found.items():
            name = adv.local_name or device.name or ""
            if name.startswith(protocol.NAME_PREFIX):
                self._devices[address] = device
                robots.append({"address": address, "name": name, "rssi": adv.rssi})
        return sorted(robots, key=lambda r: -r["rssi"])

    def connect(self, address, name):
        self.on_state("connecting", name)
        try:
            self._call(self._connect(address, name), 25)
        except Exception:
            self.on_state("off", name)
            raise

    async def _connect(self, address, name):
        from bleak import BleakClient

        def lost(client):
            if self._client is client:
                self._client = None
                self.on_state("off", name)

        client = BleakClient(self._devices.get(address, address), disconnected_callback=lost)
        await client.connect()
        try:
            await client.start_notify(protocol.UUID_TELEMETRY, lambda _, data: self.on_frame(bytes(data)))
        except Exception:
            await client.disconnect()
            raise
        self._client = client
        self.on_state("on", name)

    def send(self, data):
        if not self.connected:
            raise ConnectionError("Le robot n'est pas connecté en Bluetooth.")
        self._call(self._client.write_gatt_char(protocol.UUID_COMMAND, data, response=False), 2)

    def disconnect(self):
        """Arrête les moteurs, puis coupe la liaison."""
        client = self._client
        if client is None:
            return
        try:
            self.send(protocol.CMD_STOP)
            time.sleep(0.1)
        except Exception:
            pass  # déjà déconnecté : le robot s'arrête de lui-même sans commande
        try:
            self._call(client.disconnect(), 5)
        except Exception:
            pass
