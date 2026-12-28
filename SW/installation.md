# Installation de l'environnement de développement

Ce guide explique comment installer tout ce qu'il faut pour compiler le firmware du robot et programmer la carte.

> Retour à la présentation du firmware : [README.md](README.md)

Tout se compile dans un **conteneur Docker** : une petite machine Linux déjà prête, qui contient le compilateur et les outils Zephyr. Sur ton ordinateur, il suffit d'installer quelques outils ; Zephyr et ses modules sont téléchargés automatiquement par `make init`.

> Copier les commandes **une par une** dans le terminal.

---

## 1. Prérequis (une seule fois)

| Outil | À quoi il sert |
|-------|----------------|
| **Docker Desktop** | Fait tourner le conteneur qui compile le firmware |
| **git** | Récupère le projet et gère les versions |
| **make** | Lance les commandes du projet (`make build`, `make flash`…) |
| **gh** | Connexion à GitHub, pour envoyer ses modifications (le dépôt est public) |
| **stlink** | Programme la carte avec une sonde ST-Link (`make flash`) |
| **dfu-util** | Programme la carte par USB, sans sonde (`make flash_usb`) |
| **VS Code** | Éditeur de code (conseillé) |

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

**2. Docker Desktop, gh, stlink et dfu-util** :

```bash
brew install --cask docker-desktop
brew install gh stlink dfu-util
```

**3. Lancer Docker Desktop** (accepter les conditions au premier lancement) :

```bash
open -a Docker
```

Attendre que la baleine 🐳 de la barre de menus soit immobile. **Docker Desktop doit être lancé avant chaque utilisation de `make`.**

### Windows

Sous Windows, on travaille dans **WSL** (un Linux Ubuntu intégré à Windows) : ensuite, tout est identique à Linux.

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
>
> WSL ne voit pas les ports USB : sous Windows, on programme la carte avec STM32CubeProgrammer (voir la partie 4).

### Linux

```bash
sudo apt update
sudo apt install -y git make gh docker.io stlink-tools dfu-util
sudo usermod -aG docker $USER
```

La dernière commande autorise ton utilisateur à se servir de Docker sans `sudo`. **Se déconnecter puis se reconnecter** à la session pour qu'elle prenne effet.

### Se connecter à GitHub (tous systèmes)

```bash
gh auth login
```

Choisir avec les flèches : **GitHub.com** → **HTTPS** → **Yes** → **Login with a web browser**.
Noter le code affiché, appuyer sur Entrée, coller le code dans le navigateur et valider.
Il faut avoir été ajouté au dépôt `The-Guily/Le-Guily` au préalable.

> Si le terminal demande « Username for 'https://github.com' », cette étape n'a pas été faite : `Ctrl+C`, puis `gh auth login`.

---

## 2. Récupérer le projet

### Le dossier de travail

Le projet s'installe dans un **dossier de travail dédié** (ici `le-guily-ws`). `make init` télécharge Zephyr et ses modules **à côté** du dépôt, dans ce dossier :

```text
le-guily-ws/          ← dossier de travail (à créer)
├── .west/            ← réglages de l'outil west de Zephyr (créé par make init)
├── zephyr/           ← code source de Zephyr (téléchargé par make init)
├── modules/          ← bibliothèques de Zephyr : ST, CMSIS… (téléchargées par make init)
└── Le-Guily/         ← le dépôt Git du projet
    ├── HW/
    ├── Meca/
    ├── Project_management/
    └── SW/           ← le firmware : c'est ici qu'on lance les commandes make
```

Règles importantes :

- Le chemin du dossier de travail **ne doit pas contenir d'espaces**.
- `.west/`, `zephyr/`, `modules/` et `Le-Guily/` doivent **rester côte à côte**. Si on déplace ou renomme l'un d'eux, la compilation ne marche plus (voir le dépannage, partie 8).
- Ne rien mettre d'autre dans ce dossier.

### Cloner le dépôt

```bash
cd ~
mkdir le-guily-ws
cd le-guily-ws
git clone https://github.com/The-Guily/Le-Guily.git
```

`git clone` télécharge **tout le dépôt** (HW, Meca, Project_management et SW), avec son historique.

---

## 3. Installer Zephyr et compiler

```bash
cd ~/le-guily-ws/Le-Guily/SW
make init
make build
```

- `make init` : **une seule fois**. Démarre le conteneur Docker, puis télécharge Zephyr et ses modules (environ 5 à 15 minutes).
- `make build` : compile le firmware.

Si tout va bien, `make build` se termine par un tableau `Memory region … Used Size … %age Used` (l'occupation de la mémoire Flash et de la RAM). Le firmware compilé se trouve dans `SW/build/firmware/zephyr/` :

- `zephyr.hex` : utilisé par `make flash` ;
- `zephyr.bin` : utilisé par `make flash_usb`.

---

## 4. Programmer la carte

### Avec une sonde ST-Link

Brancher la sonde ST-Link sur le connecteur SWD de la carte WeAct, puis :

```bash
make flash
```

### Par USB, sans sonde

Brancher la carte en USB, puis la mettre en mode programmation (mode **DFU**) :

1. maintenir le bouton **BOOT0** enfoncé ;
2. appuyer brièvement sur **NRST** (reset) ;
3. relâcher **BOOT0**.

Puis :

```bash
make flash_usb
```

### Sous Windows

WSL ne voit pas les ports USB : `make flash` et `make flash_usb` ne trouvent pas la carte.
Programmer la carte depuis Windows avec **STM32CubeProgrammer** (gratuit, site de ST), en ouvrant le fichier `build/firmware/zephyr/zephyr.hex`.
Dans l'explorateur Windows : **Linux → Ubuntu → home → *votre nom* → le-guily-ws → Le-Guily → SW → build → firmware → zephyr**.

---

## 5. Pile Bluetooth du STM32WB55 (une fois par carte)

Le Bluetooth du STM32WB55 fonctionne sur un **second processeur** intégré au microcontrôleur (Cortex-M0+), qui a son propre programme : la **pile Bluetooth** fournie par ST.

D'après la documentation Zephyr de la carte (`zephyr/boards/weact/stm32wb55_core/doc/index.rst` dans le dossier de travail) :

- la carte WeAct est livrée avec une pile « Full Stack » **qui n'est pas compatible avec Zephyr** ;
- il faut la remplacer par une pile **« HCI Layer »** ; la version testée pour cette carte est `stm32wb5x_BLE_HCILayer_extended_fw.bin` ;
- ces fichiers se trouvent dans le paquet **STM32CubeWB** de ST, dossier `Projects/STM32WB_Copro_Wireless_Binaries/STM32WB5x/` ;
- l'installation se fait **uniquement avec une sonde ST-Link** (pas en USB) et **STM32CubeProgrammer**, à l'adresse indiquée par ST pour la version de la pile (pour la version 1.23.0 : `0x080DB000`).

Les adresses changent selon la version : vérifier le tableau de compatibilité dans `modules/hal/stm32/lib/stm32wb/README.rst` et la documentation de ST avant de programmer.

**Tant que cette étape n'est pas faite, le Bluetooth du robot ne démarre pas.** Elle n'est à faire qu'une fois par carte : la pile reste en place quand on reprogramme le firmware avec `make flash`.

---

## 6. Toutes les commandes

À lancer depuis le dossier `SW` (Docker Desktop lancé) :

| Commande | Rôle |
|----------|------|
| `make init` | Première installation : télécharge Zephyr et ses modules |
| `make build` | Compiler le firmware pour la carte |
| `make rebuild` | Supprimer la compilation précédente et tout recompiler |
| `make clean` | Supprimer le dossier `build/` : carte et tests |
| `make flash` | Programmer la carte avec une sonde ST-Link |
| `make flash_usb` | Programmer la carte par USB (mode DFU) |
| `make test` | Lancer tous les tests du firmware dans le simulateur QEMU, sans carte |
| `make test_pid`, `make test_safety`… | Lancer un seul test (liste complète : `make help`) |
| `make menuconfig` | Ouvrir le menu de configuration de Zephyr |
| `make ram_report` / `make rom_report` | Voir l'occupation de la RAM / de la Flash |
| `make dashboard` | Ouvrir le tableau de bord : direct, essais, comparaison, logs (**Python 3.10 ou plus récent**, sans Docker). Voir [dashboard/README.md](dashboard/README.md) |
| `make test_dashboard` | Lancer les tests du tableau de bord |
| `make control_robot` | Ouvrir l'ancien tableau de bord dans le navigateur (**Chrome ou Edge** obligatoire) |
| `make doc` | Générer la documentation du code avec Doxygen |
| `make shell` | Ouvrir un terminal dans le conteneur Zephyr |
| `make down` | Arrêter et supprimer le conteneur Docker |
| `make help` | Afficher la liste des commandes |

---

## 7. Développer avec VS Code

1. Ouvrir **le dossier `Le-Guily`** en entier (Fichier → Ouvrir le dossier).
2. Accepter les **extensions recommandées** proposées par VS Code.
3. `Cmd+Shift+B` (Mac) / `Ctrl+Shift+B` (Windows/Linux) lance `make build` dans le dossier `SW`.

Sous Windows : installer l'extension **WSL** de Microsoft, puis taper `code .` dans le terminal Ubuntu, depuis le dossier `Le-Guily`.

### Avant de modifier le code

On ne travaille jamais directement sur `main` ou `dev` : créer d'abord une branche de tâche, par exemple :

```bash
cd ~/le-guily-ws/Le-Guily
git switch main
git pull
git switch -c dev_software_ma_tache origin/dev_software
```

Toutes les règles sont dans la section « Git workflow » du [README principal](../README.md).

---

## 8. Dépannage

| Message ou situation | Solution |
|----------------------|----------|
| `❌ Docker Desktop n'est pas lancé.` | Lancer Docker Desktop et attendre que la baleine 🐳 soit immobile |
| `❌ Zephyr n'est pas installé : lancez d'abord 'make init'.` | Lancer `make init` |
| `Username for 'https://github.com'` | `Ctrl+C`, puis `gh auth login` |
| Linux : `permission denied` en lançant Docker | `sudo usermod -aG docker $USER`, puis se déconnecter et se reconnecter |
| Erreur CMake qui parle d'un ancien chemin, ou de dossiers source / build différents | `make rebuild` |
| Le dossier de travail a été **déplacé ou renommé** | Voir ci-dessous |

### Après avoir déplacé ou renommé le dossier de travail

Le conteneur Docker, le dossier `.west/` et le dossier `build/` mémorisent l'ancien emplacement. Vérifier d'abord que `.west/`, `zephyr/`, `modules/` et `Le-Guily/` sont toujours côte à côte, puis :

```bash
cd <nouveau dossier de travail>/Le-Guily/SW
make down
make init
make rebuild
```

- `make down` supprime le conteneur relié à l'ancien emplacement ;
- `make init` recrée le conteneur et `.west/` si besoin (presque rien n'est retéléchargé) ;
- `make rebuild` recompile avec les nouveaux chemins.

---

## 9. Désinstaller

```bash
cd ~/le-guily-ws/Le-Guily/SW
make down
```

Puis supprimer le dossier de travail **uniquement s'il ne contient que** `.west/`, `zephyr/`, `modules/` et `Le-Guily/`.

L'image Docker reste installée (environ plusieurs Go) : on peut la supprimer depuis Docker Desktop, onglet **Images**.