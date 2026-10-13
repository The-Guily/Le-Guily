# Software

Partie software embarquée du projet Le-Guily.

## Installation

Prérequis : Docker Desktop (lancé), make, git, et pour flasher : `stlink`
(macOS : `brew install stlink` · Linux : `sudo apt install stlink-tools`).
Cloner **uniquement la partie SW**, dans un dossier dédié : Zephyr y sera téléchargé, à côté du dépôt.

```bash
mkdir le-guily-ws && cd le-guily-ws
git clone --filter=blob:none --sparse https://github.com/The-Guily/Le-Guily.git
cd Le-Guily
git sparse-checkout set SW
cd SW
make init
make build
```

- `make init` : à faire une seule fois, télécharge Zephyr et ses modules (~5-15 min).
- `make build` : compile le firmware.
- `make flash` : flashe le STM32 (ST-Link branché).

Pour récupérer tout le dépôt (HW, Meca…) : `git sparse-checkout disable`.
```
`make help` affiche toutes les commandes.

## Développer avec VS Code

Ouvrir le dossier `SW` et accepter les extensions recommandées.
`Cmd+Shift+B` (Mac) / `Ctrl+Shift+B` (Windows/Linux) lance `make build`.
