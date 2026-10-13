# Software

Partie software embarquée du projet Le-Guily.

## Installation

Prérequis : Docker Desktop (lancé), make, git, et pour flasher : `stlink`
(macOS : `brew install stlink` · Linux : `sudo apt install stlink-tools`).

Cloner le dépôt **dans un dossier dédié** : Zephyr y sera téléchargé, à côté du dépôt.

```bash
mkdir le-guily-ws && cd le-guily-ws
git clone https://github.com/The-Guily/Le-Guily.git
cd Le-Guily/SW
make init     # 1re fois : télécharge Zephyr + modules (~5-15 min)
make build    # compile
make flash    # flashe le STM32 (ST-Link)
```

`make help` affiche toutes les commandes.

## Développer avec VS Code

Ouvrir le dossier `SW` et accepter les extensions recommandées.
`Cmd+Shift+B` (Mac) / `Ctrl+Shift+B` (Windows/Linux) lance `make build`.
