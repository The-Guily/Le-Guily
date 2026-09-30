# Software

Partie software embarquée du projet Le-Guily.


# Installation de l'environnement de développement

## Principe

L'installation de l'environnement Zephyr (Python, west, CMake, Ninja, SDK, dtc…) est automatisée afin que chaque étudiant puisse disposer d'un environnement fonctionnel **en une seule commande**, quel que soit son niveau.

Objectifs :

- démarrer le développement dès la première séance ;
- garantir que **tous les étudiants disposent du même environnement** ;
- permettre la reprise du projet par les promotions suivantes **sans incompatibilité de versions**.

> Les étudiants développant uniquement des modules Arduino (niveau 1) n'ont pas besoin de cet environnement : l'Arduino IDE et la librairie LeGuily-Module suffisent.

---

## Installation

### Linux / macOS / WSL

```bash
git clone <url-du-repository> le-guily && cd le-guily && ./scripts/setup.sh
```

### Windows (PowerShell)

```powershell
git clone <url-du-repository> le-guily; cd le-guily; .\scripts\setup.ps1
```

---

## Ce que fait l'installation

Le script est volontairement lisible et documenté. Il réalise les étapes suivantes :

```text
SETUP
│
├── 1. Vérification des prérequis (Git, Python)
├── 2. Création d'un environnement virtuel Python (.venv)
├── 3. Installation de west (outil de gestion Zephyr)
├── 4. Initialisation du workspace à partir du manifest west.yml
├── 5. Téléchargement de Zephyr et des modules dans les versions figées
├── 6. Installation des dépendances Python de Zephyr
├── 7. Installation de la toolchain (Zephyr SDK, CMake, Ninja, dtc)
└── 8. Compilation d'un firmware de test pour valider l'installation
```

Comprendre ces étapes fait partie de l'apprentissage : en cas de problème, l'étudiant doit pouvoir identifier l'étape en échec.

---

## Versions figées

Les versions de Zephyr et de ses modules sont fixées dans le fichier **`west.yml`** (manifest west). La version du SDK est fixée dans le script d'installation.

| Composant   | Version     |
|-------------|-------------|
| Zephyr RTOS | à définir   |
| Zephyr SDK  | à définir   |
| Python      | ≥ à définir |

**Toute mise à jour de version doit passer par une Pull Request** et être validée par une compilation complète du projet. Cela garantit que le projet reste compilable d'une promotion à l'autre.

---

## Vérification de l'environnement

Une commande de diagnostic permet de vérifier l'installation :

```bash
./scripts/check.sh          # Linux / macOS / WSL
.\scripts\check.ps1         # Windows
```

Elle indique pour chaque composant s'il est installé, dans quelle version, et ce qui manque éventuellement.

**En cas de problème, lancer cette commande avant de demander de l'aide**, et joindre son résultat à la demande.

---

## Compilation et flash

Une fois l'environnement installé :

```bash
source .venv/bin/activate            # Windows : .venv\Scripts\activate
west build -b <carte> app/           # compilation
west flash                           # téléversement sur la carte
```

---

## Évolution envisagée : devcontainer

À terme, un **devcontainer Docker** pourra être proposé pour VS Code. L'environnement complet serait alors contenu dans une image identique pour tous, indépendamment du système d'exploitation.

Cette solution n'est pas retenue en première version car l'accès USB (flash de la carte) depuis Docker sous Windows reste contraignant.
