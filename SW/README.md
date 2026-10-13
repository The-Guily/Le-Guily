# Software

Partie software embarquée du projet Le-Guily.

## Installation

## Prérequis (macOS, une seule fois)

**1. Outils de ligne de commande d'Apple** (fournissent `git` et `make`) :

```bash
xcode-select --install
```

Si le message dit qu'ils sont déjà installés, passer à l'étape 2.

**2. Homebrew** (gestionnaire de logiciels du Mac) :

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

À la fin, Homebrew affiche « Next steps » avec deux commandes à copier-coller pour l'ajouter au terminal.
Sur un Mac Apple (M1/M2/M3/M4), ce sont :

```bash
echo 'eval "$(/opt/homebrew/bin/brew shellenv)"' >> ~/.zprofile
eval "$(/opt/homebrew/bin/brew shellenv)"
```

**3. Docker Desktop et stlink** (stlink sert à flasher le STM32) :

```bash
brew install --cask docker-desktop
brew install stlink
```

**4. Lancer Docker Desktop** depuis le dossier Applications et attendre que la baleine 🐳 de la barre de menus soit immobile.
Docker Desktop doit être lancé à chaque fois avant d'utiliser `make`.

Sous Linux : `sudo apt install git make docker.io stlink-tools`.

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
