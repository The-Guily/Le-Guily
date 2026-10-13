# Software

Partie software embarquée du projet Le-Guily.

## Prérequis (une seule fois)

Il faut : **Docker Desktop**, **git**, **make**, **gh** (connexion à GitHub, le dépôt est privé) et, pour flasher, **stlink**.
Tout le reste (Zephyr, compilateur, modules) s'installe automatiquement avec `make init`.

> Copier les commandes **une par une** dans le terminal.

### macOS

**1. Homebrew** (gestionnaire de logiciels du Mac, installe aussi `git` et `make` s'ils manquent) :

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

Le script demande le mot de passe du Mac (rien ne s'affiche quand on le tape, c'est normal), puis d'appuyer sur Entrée.
À la fin, il affiche « Next steps » avec deux commandes à copier-coller. Sur un Mac Apple (M1/M2/M3/M4), ce sont :

```bash
echo 'eval "$(/opt/homebrew/bin/brew shellenv)"' >> ~/.zprofile
eval "$(/opt/homebrew/bin/brew shellenv)"
```

**2. Docker Desktop, gh et stlink** :

```bash
brew install --cask docker-desktop
brew install gh stlink
```

**3. Lancer Docker Desktop** (accepter les conditions au premier lancement) :

```bash
open -a Docker
```

Attendre que la baleine 🐳 de la barre de menus soit immobile. Docker Desktop doit être lancé avant chaque utilisation de `make`.

### Windows

Sous Windows, on travaille dans **WSL** (un Linux Ubuntu intégré à Windows) : ensuite, tout est identique à macOS/Linux.

**1. Installer WSL** : ouvrir PowerShell **en administrateur** (clic droit sur Démarrer → Terminal (administrateur)) :

```powershell
wsl --install
```

Redémarrer le PC. Ubuntu s'ouvre et demande de créer un nom d'utilisateur et un mot de passe Linux.

**2. Installer Docker Desktop** (toujours dans PowerShell) :

```powershell
winget install Docker.DockerDesktop
```

Lancer Docker Desktop, puis dans **Settings** :
- **General** : cocher « Use the WSL 2 based engine » ;
- **Resources → WSL integration** : activer **Ubuntu**.

**3. Dans le terminal Ubuntu** (Démarrer → Ubuntu) :

```bash
sudo apt update
sudo apt install -y git make gh
```

> ⚠️ Toutes les commandes suivantes se tapent dans le terminal **Ubuntu**, et le projet doit être dans le dossier Linux (`cd ~`), **pas** dans `C:\` ni `/mnt/c/` (très lent, et les espaces dans les chemins cassent `make`).

### Linux

```bash
sudo apt install -y git make gh docker.io stlink-tools
```

### Se connecter à GitHub (tous systèmes)

```bash
gh auth login
```

Choisir avec les flèches : **GitHub.com** → **HTTPS** → **Yes** → **Login with a web browser**.
Noter le code affiché, appuyer sur Entrée, coller le code dans le navigateur et valider.
Il faut avoir été ajouté au dépôt `The-Guily/Le-Guily` au préalable.

> Si le terminal demande « Username for 'https://github.com' », cette étape n'a pas été faite : `Ctrl+C`, puis `gh auth login`.

## Installation

Cloner **uniquement la partie SW**, dans un dossier dédié : Zephyr y sera téléchargé, à côté du dépôt.
Le chemin du dossier ne doit pas contenir d'espaces.

```bash
mkdir le-guily-ws && cd le-guily-ws
git clone --filter=blob:none --sparse https://github.com/The-Guily/Le-Guily.git
cd Le-Guily
git sparse-checkout set SW
cd SW
make init
make build
```

- `make init` : une seule fois, télécharge Zephyr et ses modules (~5-15 min).
- `make build` : compile le firmware.
- `make flash` : flashe le STM32 (ST-Link branché).
- `make help` : affiche toutes les commandes.

Pour récupérer tout le dépôt (HW, Meca…) : `git sparse-checkout disable`.

Pour supprimer une installation : `make down` dans `SW`, puis supprimer le dossier `le-guily-ws`.

### Flasher sous Windows

WSL ne voit pas les ports USB : `make flash` ne trouve pas le ST-Link.
Flasher depuis Windows avec **STM32CubeProgrammer** (gratuit, site de ST) en ouvrant le fichier `build/zephyr/zephyr.hex`.
Dans l'explorateur Windows : **Linux → Ubuntu → home → *votre nom* → le-guily-ws → Le-Guily → SW → build → zephyr**.

## Développer avec VS Code

Ouvrir le dossier `SW` et accepter les extensions recommandées.
`Cmd+Shift+B` (Mac) / `Ctrl+Shift+B` (Windows/Linux) lance `make build`.

Sous Windows : installer l'extension **WSL** de Microsoft, puis taper `code .` dans le terminal Ubuntu, depuis le dossier `SW`.
