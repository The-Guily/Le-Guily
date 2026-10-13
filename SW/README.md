# Software

Partie software embarquée du projet Le-Guily.

## Installation

## Prérequis (macOS, une seule fois)

**1. Homebrew** (gestionnaire de logiciels du Mac — installe aussi `git` et `make` s'ils manquent) :

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

Le script demande le mot de passe du Mac, puis d'appuyer sur Entrée.
À la fin, il affiche « Next steps » avec deux commandes à copier-coller.
Sur un Mac Apple (M1/M2/M3/M4), ce sont :

```bash
echo 'eval "$(/opt/homebrew/bin/brew shellenv)"' >> ~/.zprofile
eval "$(/opt/homebrew/bin/brew shellenv)"
```

**2. Docker Desktop et stlink** (stlink sert à flasher le STM32) :

```bash
brew install --cask docker-desktop
brew install stlink
```

**3. Lancer Docker Desktop** :

```bash
open -a Docker
```

Attendre que la baleine 🐳 de la barre de menus soit immobile.
Docker Desktop doit être lancé à chaque fois avant d'utiliser `make`.

Sous Linux : `sudo apt install git make docker.io stlink-tools`.

**4. Se connecter à GitHub** (le dépôt est privé) :

```bash
brew install gh
gh auth login
```

Choisir : GitHub.com → HTTPS → Yes → Login with a web browser.
Il faut avoir été ajouté au dépôt `The-Guily/Le-Guily` au préalable.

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
