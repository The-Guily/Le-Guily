#!/usr/bin/env python3
"""Lance le tableau de bord Le-Guily dans sa propre fenêtre.

    python3 main.py              fenêtre à part
    python3 main.py --navigateur dans le navigateur (si la fenêtre ne marche pas)

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import argparse
import sys
import threading
import webbrowser
from pathlib import Path

if sys.version_info < (3, 10):
    sys.exit(f"Python 3.10 ou plus récent est nécessaire (ici : {sys.version.split()[0]}).")

HERE = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description="Tableau de bord Le-Guily")
    parser.add_argument("--navigateur", action="store_true", help="ouvrir dans le navigateur")
    parser.add_argument("--sans-ouvrir", action="store_true", help="lancer seulement le serveur")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--donnees", type=Path, default=HERE / "data", help="dossier de la base de données")
    args = parser.parse_args()

    try:
        from leguily.hub import Hub
        from leguily.server import make_server
    except ModuleNotFoundError as e:
        sys.exit(f"Il manque la bibliothèque « {e.name} ». Installe-les : pip install -r requirements.txt")

    hub = Hub(args.donnees)
    try:
        server = make_server(hub, args.port)
    except OSError:
        hub.close()
        sys.exit(f"Le port {args.port} est déjà pris : le tableau de bord est-il déjà ouvert ?")
    threading.Thread(target=server.serve_forever, daemon=True).start()
    url = f"http://127.0.0.1:{args.port}/"

    webview = None
    if not args.navigateur and not args.sans_ouvrir:
        try:
            import webview
        except ModuleNotFoundError:
            print("pywebview n'est pas installé : ouverture dans le navigateur.")

    try:
        if webview:
            webview.create_window("Le-Guily", url, width=1320, height=900, min_size=(900, 600))
            # la fenêtre retient ses réglages (thème, batterie…) d'une fois sur l'autre
            webview.start(private_mode=False, storage_path=str(args.donnees / "fenetre"))
        else:
            print(f"Tableau de bord : {url} (Ctrl+C pour arrêter)")
            if not args.sans_ouvrir:
                webbrowser.open(url)
            threading.Event().wait()
    except KeyboardInterrupt:
        pass
    finally:
        hub.close()  # arrête les moteurs et ferme la base proprement


if __name__ == "__main__":
    main()
