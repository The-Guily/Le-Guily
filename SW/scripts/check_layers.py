"""Vérifie que chaque couche du firmware n'inclut que les couches autorisées.

    python3 scripts/check_layers.py

Le-Guily - Robot auto-équilibré à deux roues - CESI A4, projet SPI
"""

import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "src"

# Pour chaque couche : celles qu'elle a le droit d'inclure.
# src/user n'y est pas : les essais y sont libres.
ALLOWED = {
    "drivers": {"drivers"},
    "algorithms": {"algorithms"},
    "services": {"services", "algorithms"},
    "app": {"app", "services", "algorithms", "drivers"},
}

# Nom de chaque .h -> sa couche (les .h posés directement dans src sont communs à tous)
layer_of = {h.name: h.relative_to(SRC).parts[0] for h in SRC.glob("*/**/*.h")}

errors = 0
for layer, allowed in ALLOWED.items():
    for file in sorted((SRC / layer).rglob("*.[ch]")):
        for number, line in enumerate(file.read_text(encoding="utf-8").splitlines(), 1):
            found = re.match(r'\s*#\s*include\s*"([^"]+)"', line)
            if not found:
                continue
            target = layer_of.get(Path(found[1]).name)
            if target and target not in allowed:
                print(f"{file.relative_to(SRC.parent)}:{number} : {layer} ne doit pas inclure {target} ({found[1]})")
                errors += 1

print("Couches : OK" if errors == 0 else f"Couches : {errors} erreur(s)")
sys.exit(errors != 0)