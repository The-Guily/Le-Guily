# Software

Partie software embarquée du projet Le-Guily.

## Installation

Prérequis : Docker Desktop (lancé), make, git, et pour flasher : `stlink`
(macOS : `brew install stlink` · Linux : `sudo apt install stlink-tools`).

```bash
git clone https://github.com/The-Guily/Le-Guily.git
cd Le-Guily/SW
make build    # 1re fois : construit l'image Docker (~10 min)
make flash
```
