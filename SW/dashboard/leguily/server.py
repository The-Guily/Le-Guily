"""Petit serveur local : donne la page à la fenêtre et répond à ses demandes.

Il n'écoute que cette machine (127.0.0.1). Les demandes qui agissent exigent en
plus un en-tête que seule notre page envoie : un site ouvert dans un navigateur
ne peut donc pas piloter le robot.

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import base64
import json
import mimetypes
import queue
import re
import subprocess
import sys
import time
import urllib.request
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

WEB = Path(__file__).resolve().parent.parent / "web"
THREE_URL = "https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js"
MAX_BODY = 32 * 1024 * 1024


def fetch_three(target):
    """Télécharge la bibliothèque 3D une fois pour toutes. Renvoie son contenu ou None."""
    for method in ("urllib", "curl"):  # curl en secours : certains Python de macOS n'ont pas de certificats
        try:
            if method == "urllib":
                with urllib.request.urlopen(THREE_URL, timeout=6) as r:
                    data = r.read()
            else:
                data = subprocess.run(["curl", "-fsS", "-m", "10", THREE_URL], capture_output=True, check=True).stdout
        except (OSError, subprocess.SubprocessError):
            continue
        if len(data) > 100_000 and b"REVISION" in data:
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
            return data
    return None


def safe_name(name):
    name = re.sub(r"[^\w. -]", "_", str(name), flags=re.UNICODE).strip(". ")
    return name[:100] or "export"


def make_server(hub, port=8765):
    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, *args):
            pass

        # ------------------------------------------------------- réponses
        def send_bytes(self, data, content_type, status=200):
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(data)

        def send_json(self, value, status=200):
            self.send_bytes(json.dumps(value).encode(), "application/json", status)

        def local(self):
            """Refuse les demandes adressées à un autre nom que cette machine."""
            host = (self.headers.get("Host") or "").rsplit(":", 1)[0]
            return host in ("127.0.0.1", "localhost")

        def guarded(self, action):
            try:
                self.send_json(action())
            except KeyError as e:
                self.send_json({"error": str(e.args[0]) if e.args else "Introuvable."}, 404)
            except (ValueError, ConnectionError) as e:
                self.send_json({"error": str(e)}, 400)
            except (BrokenPipeError, ConnectionResetError):
                pass
            except Exception as e:  # message lisible plutôt qu'une page qui ne répond plus
                hub.log("appli", "err", "serveur", f"{type(e).__name__} : {e}")
                self.send_json({"error": f"{type(e).__name__} : {e}"}, 500)

        # ------------------------------------------------------------ GET
        def do_GET(self):
            if not self.local():
                return self.send_json({"error": "Accès refusé."}, 403)
            url = urlsplit(self.path)
            if url.path == "/api/events":
                return self.events()
            if url.path.startswith("/api/"):
                return self.guarded(lambda: self.read(url.path, parse_qs(url.query)))
            return self.static(url.path)

        def static(self, path):
            target = (WEB / (path.lstrip("/") or "index.html")).resolve()
            if WEB not in target.parents:
                return self.send_json({"error": "Accès refusé."}, 403)
            if target.name == "three.min.js" and not target.exists():
                fetch_three(target)
            if not target.is_file():
                return self.send_json({"error": "Fichier introuvable."}, 404)
            kind = mimetypes.guess_type(target.name)[0] or "application/octet-stream"
            if kind.startswith("text/") or kind.endswith("javascript"):
                kind += "; charset=utf-8"
            self.send_bytes(target.read_bytes(), kind)

        def events(self):
            """Flux continu vers la page (Server-Sent Events)."""
            q = hub.subscribe()
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Cache-Control", "no-store")
            self.send_header("Connection", "close")
            self.end_headers()
            self.close_connection = True
            try:
                self.wfile.write(b": bonjour\n\n")
                while True:
                    try:
                        text = f"data: {json.dumps(q.get(timeout=10))}\n\n"
                    except queue.Empty:
                        text = ": toujours la\n\n"
                    self.wfile.write(text.encode())
                    self.wfile.flush()
            except OSError:
                pass  # fenêtre fermée
            finally:
                hub.unsubscribe(q)

        def read(self, path, query):
            if path == "/api/status":
                return hub.status()
            if path == "/api/usb/ports":
                return hub.usb.ports()
            if path == "/api/trials":
                return hub.db.trials()
            if path == "/api/logs":
                return hub.db.logs(min(20000, int(query.get("limit", ["2000"])[0])))
            m = re.fullmatch(r"/api/trials/(\d+)(?:/(\w+))?", path)
            if m:
                trial_id, part = int(m.group(1)), m.group(2)
                trial = hub.db.trial(trial_id)
                if trial is None:
                    raise KeyError("Essai introuvable.")
                if part is None:
                    return {**trial, "series": hub.series(trial_id)}
                if part == "analysis":
                    bounds = [float(query[k][0]) if k in query else None for k in ("start", "end")]
                    return hub.analyse(trial_id, *bounds)
                if part == "logs":
                    return hub.db.trial_logs(trial_id)
            raise KeyError("Adresse inconnue.")

        # ----------------------------------------------------------- POST
        def do_POST(self):
            size = int(self.headers.get("Content-Length") or 0)
            if not self.local() or self.headers.get("X-LeGuily") != "1" or size > MAX_BODY:
                self.close_connection = True
                return self.send_json({"error": "Accès refusé."}, 403)
            body = self.rfile.read(size)

            def action():
                data = json.loads(body) if body else {}
                if not isinstance(data, dict):
                    raise ValueError("Demande illisible.")
                return self.act(urlsplit(self.path).path, data)
            self.guarded(action)

        def act(self, path, data):
            if path == "/api/usb/connect":
                hub.usb.connect(str(data["port"]))
            elif path == "/api/usb/disconnect":
                hub.usb.disconnect()
            elif path == "/api/usb/dump":
                hub.request_dump()
            elif path == "/api/usb/keep":
                return {"id": hub.keep_partial()}
            elif path == "/api/ble/scan":
                return hub.ble.scan()
            elif path == "/api/ble/connect":
                hub.ble.connect(str(data["address"]), str(data.get("name") or "Le_Guily"))
            elif path == "/api/ble/disconnect":
                hub.ble.disconnect()
            elif path == "/api/ble/command":
                hub.ble.send(bytes.fromhex(data["hex"]))
            elif path == "/api/import":
                return {"id": hub.import_text(str(data["text"]))}
            elif path == "/api/demo":
                return {"id": hub.demo_trial(data.get("gains"))}
            elif path == "/api/logs":
                level = data.get("level") if data.get("level") in ("err", "wrn", "inf", "dbg") else "inf"
                hub.log("appli", level, "interface", str(data["message"])[:500])
            elif path == "/api/export":
                return self.export(data)
            elif path == "/api/backup":
                hub.exports_dir.mkdir(parents=True, exist_ok=True)
                target = hub.exports_dir / time.strftime("sauvegarde_%Y-%m-%d_%Hh%Mm%S.db")
                hub.db.backup(target)
                return {"path": str(target)}
            elif path == "/api/exports/open":
                hub.exports_dir.mkdir(parents=True, exist_ok=True)
                opener = {"darwin": "open", "win32": "explorer"}.get(sys.platform, "xdg-open")
                subprocess.Popen([opener, str(hub.exports_dir)])
            else:
                m = re.fullmatch(r"/api/trials/(\d+)(/delete|/csv)?", path)
                if not m:
                    raise KeyError("Adresse inconnue.")
                trial_id = int(m.group(1))
                if m.group(2) == "/delete":
                    hub.db.delete_trial(trial_id)
                elif m.group(2) == "/csv":
                    return self.export({"name": f"essai_{trial_id}.csv", "text": hub.trial_csv(trial_id)})
                else:
                    hub.db.update_trial(trial_id, **data)
            return {"ok": True}

        def export(self, data):
            """Écrit un fichier dans data/exports, sans jamais en écraser un autre."""
            hub.exports_dir.mkdir(parents=True, exist_ok=True)
            target = hub.exports_dir / safe_name(data["name"])
            stem, n = target.stem, 2
            while target.exists():
                target = target.with_name(f"{stem} ({n}){target.suffix}")
                n += 1
            if "base64" in data:
                target.write_bytes(base64.b64decode(data["base64"]))
            else:
                target.write_text(str(data["text"]), encoding="utf-8", newline="")
            return {"path": str(target)}

    class Server(ThreadingHTTPServer):
        daemon_threads = True

    return Server(("127.0.0.1", port), Handler)
