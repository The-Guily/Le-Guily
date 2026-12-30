# Le-Guily

**Le-Guily est une plateforme pédagogique multiniveau pour apprendre la programmation embarquée sur un projet concret : un robot à deux roues qui tient debout tout seul.**

Un novice peut y brancher un capteur et le lire en quelques lignes d'Arduino. Un étudiant avancé peut y travailler l'asservissement et le temps réel avec Zephyr RTOS. Tous travaillent sur le même robot, chacun à son niveau.

Projet développé dans le cadre du **CESI A4 - SPI**.

> Le détail du matériel (carte, alimentation, brochage, choix des composants) se trouve dans le [README hardware](HW/README.md). La liste des composants et leur coût sont dans la [BOM](Project_management/BOM/BOM_Le-Guily.xlsx).

---

## Une plateforme, plusieurs niveaux

| Niveau | Ce que l'on apprend | Où l'on travaille | Outils |
|--------|---------------------|-------------------|--------|
| **1 - Découverte** | Lire un capteur, allumer une LED, envoyer une mesure au robot | Extension (ESP32) | Arduino, librairie LeGuily-Module |
| **2 - Intermédiaire** | Créer son propre module, piloter un actionneur, programmer sans bloquer | Extension (ESP32) | Arduino / C++, protocole série |
| **3 - Avancé** | Drivers, threads, temps réel, asservissement PID / LQR | Base (STM32WB55) | C, Zephyr RTOS |

Le robot est séparé en deux cartes pour rendre cela possible :

- **La base (STM32WB55)** gère l'équilibre et la sécurité.
- **Les extensions (ESP32)** accueillent les programmes des étudiants, sans qu'ils aient à modifier la base.

Une extension **demande**, la base **décide** : une erreur dans le programme d'une extension ne doit pas faire tomber le robot. On peut donc expérimenter et se tromper.

## Liens utiles

| | Lien |
|---|---|
| **Contrôler le robot** : depuis un **PC uniquement**, avec l'appli Python (pilotage, analyse des essais, logs) : `make dashboard` depuis `SW/` | [SW/dashboard/README.md](SW/dashboard/README.md) |
| **Documentation du firmware** (Doxygen) | [the-guily.github.io/Le-Guily/doc](https://the-guily.github.io/Le-Guily/doc/) |
| **Le robot en vidéo** | [Voir le film](https://the-guily.github.io/Le-Guily/film/Le-Guily_pub.mp4) |

Les pages en ligne sont régénérées automatiquement à chaque fusion dans `main` (workflow [`site.yml`](.github/workflows/site.yml)).

---

## Équipe

| Membre | Rôle | Dossier |
|--------|------|---------|
| Lucas | Software | `SW/` |
| Joseph | Hardware | `HW/` |
| Axel | Hardware | `HW/` |
| Julien | Mécanique | `Meca/` |

La **gestion de projet** (`Project_management/`) est assurée collectivement par l'ensemble du groupe.

## Projet

**CESI A4 - SPI**

Objectif : concevoir et réaliser une plateforme pédagogique, sous la forme d'un robot auto-équilibré à deux roues, qui permette d'apprendre la programmation embarquée à plusieurs niveaux de difficulté. Son architecture modulaire permet d'ajouter des fonctionnalités sans modifier la base.

Le système est séparé en deux parties :

- **Fonctions essentielles** : équilibre, moteurs, IMU, encodeurs, sécurité et BLE.
- **Fonctions optionnelles** : capteurs supplémentaires, actionneurs, moyens de communication supplémentaires, unités de calcul, LiDAR, bras robotique, etc.

Le fonctionnement du robot ne doit pas dépendre des modules optionnels.

### Contraintes du projet

| Contrainte | Valeur |
|------------|--------|
| Masse maximale du robot | **2 kg**, options comprises : le robot doit rester stable dans sa configuration la plus lourde |
| Budget total | **200 €** |
| Fournisseurs | Mouser, RS Components, Conrad, Gotronic, Amazon (uniquement les articles **vendus et expédiés par Amazon**) |
| Fournisseur exceptionnel | AliExpress, uniquement en cas d'extrême nécessité, justifié dans la BOM |

---

## Principe général

Le **STM32WB55 associé à Zephyr RTOS** constitue le noyau temps réel du robot.

Les fonctions nécessaires au fonctionnement du robot restent directement gérées par ce noyau :

- acquisition de l'IMU ;
- acquisition des encodeurs ;
- estimation de l'état du robot ;
- asservissement ;
- commande des moteurs ;
- surveillance de la batterie ;
- gestion des sécurités ;
- BLE et télémétrie.

Les fonctionnalités supplémentaires sont considérées comme des **modules optionnels** et passent par le **système d'extension** : une carte passerelle ESP32 reliée à la base par une liaison série.

L'objectif est de pouvoir ajouter ou retirer un module sans modifier le firmware de la base.

Une défaillance du système d'extension ne doit pas arrêter le robot. La boucle d'équilibrage reste active tant que le robot est sous tension.

Cette architecture permet ainsi de conserver un robot :

- modulaire ;
- évolutif ;
- maintenable ;
- testable ;
- indépendant des modules optionnels.

---

## Architecture

```text
                         LE-GUILY
                            │
        ┌───────────────────┼───────────────────┐
        │                   │                   │
        ▼                   ▼                   ▼
   MÉCANIQUE          ÉLECTRONIQUE          SOFTWARE
        │                   │                   │
        │                   ▼                   ▼
        │              STM32WB55          ZEPHYR RTOS
        │                   │                   │
        │           ┌───────┼───────┐           │
        │           │       │       │           │
        │          IMU   Moteurs  Encodeurs     │
        │                                       │
        └───────────────────┼───────────────────┘
                            │
                            ▼
                  SYSTÈME D'EXTENSION
                   (passerelle ESP32)
                            │
           ┌────────────────┼────────────────┐
           │                │                │
           ▼                ▼                ▼
        CAPTEURS        ACTIONNEURS     COMMUNICATION
           │                │                │
       LiDAR / ToF      Bras / Servo      Wi-Fi / LoRa
       GPS / etc.       Tourelle / etc.   etc.
```

---

## Architecture Hardware

Tous les éléments sont réunis sur une **carte porteuse** (PCB) : la carte microcontrôleur, le module IMU et les deux modules drivers s'y enfichent.

```text
                   BATTERIE LiPo 3S (11,1 V nominal)
                                  │
                        FUSIBLE 6,3 A temporisé
                                  │ 12 V
        ┌─────────────────────────┼──────────────────────────────┐
        │                         │                              │
        ▼                         ▼                              ▼
 2 × DRIVER DRV8871        RÉGULATEUR BUCK                 PONT DIVISEUR
   │           │             12 V → 5 V                  (mesure batterie)
   ▼           ▼                  │                              │
MOTEUR G    MOTEUR D              ├──► MOSFET ──► 5 V            ▼
JGB37-520   JGB37-520             │         des extensions   ADC du STM32
                                  ▼                          (broche PA4)
                           RÉGULATEUR LDO
                            5 V → 3,3 V
                                  │
          ┌───────────────────────┼────────────────────────┐
          │                       │                        │
          ▼                       ▼                        ▼
  STM32WB55 (WeAct)       IMU LSM6DSOX (SPI)     MOSFET ──► 3,3 V
     + encodeurs                                    des extensions
          │
          ├── PB0 : commande des deux MOSFET (thread SAFETY)
          │
          └── LPUART1 ◄──► PASSERELLE ESP32 (alimentée en 3,3 V permanent)
```

Points principaux :

- **Pas d'interrupteur** : le robot s'allume en branchant la batterie et s'éteint en la débranchant. Un **fusible** protège l'ensemble du circuit.
- **Deux régulateurs** : un régulateur à découpage (buck) 12 V → 5 V, puis un régulateur linéaire (LDO) 5 V → 3,3 V.
- Les **moteurs** sont alimentés directement en 12 V par leurs drivers.
- Les **alimentations des extensions** (5 V et 3,3 V) passent par deux MOSFET commandés par le STM32 : le thread SAFETY peut les couper à tout moment. La passerelle ESP32 reste alimentée en permanence pour garder la communication avec la base.
- Un **pont diviseur** permet au STM32 de mesurer la tension de la batterie.
- La carte possède un **plan de masse commun** sur ses deux faces, pour limiter le bruit électrique des moteurs.

Le schéma détaillé, le brochage, les connecteurs, le choix des composants et le dimensionnement des moteurs sont décrits dans le [README hardware](HW/README.md).

---

## Architecture Software

Le firmware principal est développé avec **Zephyr RTOS** sur le STM32WB55.

L'architecture logicielle est divisée en plusieurs couches.

```text
                      APPLICATION LE-GUILY
                               │
   ┌───────────────┬───────────┴───┬───────────────┐
   │               │               │               │
   ▼               ▼               ▼               ▼
CONTROL          SAFETY      MODULE MANAGER    TELEMETRY
   │               │               │               │
PID / LQR     Protections      Extensions     BLE / mesures
   │               │               │               │
   └───────────────┴───────┬───────┴───────────────┘
                           │
                           ▼
                       SERVICES
                           │
               ┌───────────┴───────────┐
               │                       │
               ▼                       ▼
             MOTION                 BALANCE
               │                       │
               └───────────┬───────────┘
                           │
                           ▼
                        DRIVERS
                           │
     ┌─────────┬───────────┼───────────┬───────────┐
     ▼         ▼           ▼           ▼           ▼
    IMU      MOTORS     ENCODERS     BATTERY      BLE
                           │
                           ▼
                     ZEPHYR RTOS
                           │
     ┌─────────┬───────────┼───────────┬───────────┐
     ▼         ▼           ▼           ▼           ▼
    SPI       PWM         TIMERS       ADC         BLE
     │
     ├── UART (LPUART1)
     ├── USB (console)
     └── GPIO
                           │
                           ▼
                       STM32WB55
```

Le détail du firmware (organisation du code, threads Zephyr, fonctionnement temps réel) et son installation sont décrits dans le [README software](SW/README.md).

---

## Système d'extension

Le robot dispose d'un système d'extension permettant d'ajouter de nouvelles fonctionnalités sans modifier l'architecture principale du robot.

Toutes les options sont gérées par une **carte passerelle ESP32**, reliée à la base par une seule liaison série (LPUART1).

```text
                         LE-GUILY
                            │
                     BASE STM32WB55
                            │ LPUART1
                            ▼
                    PASSERELLE ESP32
                   (librairie LeGuily-Module)
                            │
        ┌───────────────────┼───────────────────┐
        │                   │                   │
        ▼                   ▼                   ▼
    ACTIONNEURS         CAPTEURS          COMMUNICATION
        │ (via MOSFET)      │                   │
        │                   │                   │
        ├─ Bras             ├─ LiDAR            ├─ Wi-Fi (intégré à l'ESP32)
        ├─ Pince            ├─ ToF              ├─ LoRa
        ├─ Tourelle         ├─ Ultrasons        ├─ GNSS
        └─ Servo            ├─ Température      └─ autre radio
                            ├─ Humidité
                            └─ Gaz
```

Les alimentations 5 V et 3,3 V des extensions passent par deux MOSFET commandés par PB0 : en dernier recours, le thread SAFETY les coupe, quel que soit le comportement de l'ESP32. La passerelle reste alimentée en permanence pour garder la communication avec la base.

### Proposition de modules

```text
OPTIONS
│
├── ACTIONNEURS
│   ├── Bras robotique
│   ├── Pince
│   ├── Tourelle
│   ├── Servo
│   └── Mécanisme de transport
│
├── PERCEPTION
│   ├── LiDAR
│   ├── Capteurs ToF
│   ├── Ultrasons
│   ├── Caméra
│   └── Microphone
│
├── NAVIGATION
│   ├── GNSS
│   ├── Magnétomètre
│   ├── Odométrie
│   └── Balises
│
├── COMMUNICATION
│   ├── BLE                  ← intégré à la base
│   ├── Wi-Fi                ← intégré à la passerelle ESP32
│   ├── LoRa                 ← module
│   └── Autre radio
│
├── INTERFACE
│   ├── Écran OLED
│   ├── LEDs RGB
│   ├── Buzzer
│   └── Boutons
│
├── ENVIRONNEMENT
│   ├── Température
│   ├── Humidité
│   ├── Pression
│   ├── CO₂
│   └── Qualité de l'air
│
├── ÉNERGIE
│   ├── Batterie secondaire
│   ├── Monitoring énergétique
│   └── Station de recharge
│
└── COMPUTE
    └── Raspberry Pi (reliée à la passerelle ESP32)
        ├── Linux
        ├── ROS 2
        ├── Caméra
        ├── Vision
        └── IA
```

Le fonctionnement détaillé du système d'extension (protocole de communication, classes d'impact, autorisation des actions, librairie Arduino **LeGuily-Module**) est décrit dans le [README software](SW/README.md).

---

## Architecture générale

```text
                                     LE-GUILY
                                        │
             ┌──────────────────────────┴──────────────────────────┐
             │                                                     │
             ▼                                                     ▼
          ÉNERGIE                                              STM32WB55
   Batterie LiPo 3S 11,1 V                                    ZEPHYR RTOS
   Fusible 6,3 A temporisé                                         │
   Buck 12 V → 5 V                                                 │
   LDO 5 V → 3,3 V                    ┌────────────────────────────┼─────────────────────┐
                                      │                            │                     │
                                      ▼                            ▼                     ▼
                                 ÉQUILIBRAGE                    SAFETY               TELEMETRY
                                      │                            │                     │
                            ┌─────────┼─────────┐        MOSFET des extensions          BLE
                            │         │         │
                            ▼         ▼         ▼
                       LSM6DSOX    MOTEURS   ENCODEURS
                         (SPI)        │
                                 2 × DRV8871
                                 ┌────┴────┐
                                 │         │
                                 ▼         ▼
                             MOTEUR G   MOTEUR D
                            JGB37-520  JGB37-520
                                 │         │
                                 ▼         ▼
                              ROUE G    ROUE D

                                        │
                                        ▼
                               SYSTÈME D'EXTENSION
                                        │
                            protocole série documenté
                                        │
                                 UART (LPUART1)
                                        │
                                        ▼
                                PASSERELLE ESP32
                                        │
                        ┌───────────────┼───────────────┐
                        │               │               │
                        ▼               ▼               ▼
                     CAPTEURS       ACTIONNEURS     COMMUNICATION
                        │          (5 V / 3,3 V         │
                        │            commutés)          │
                    LiDAR / ToF        Bras            Wi-Fi
                    Caméra             Pince           LoRa
                    GNSS               Servo           etc.
                        │               │               │
                        └───────────────┼───────────────┘
                                        │
                                        ▼
                                  FUTURS MODULES
```

---

## Git workflow

### Organisation des branches

```text
main                         ← version stable du projet
└── dev                      ← intégration de tous les domaines
    ├── dev_hardware         ← électronique : KiCad, BOM, brochage, datasheets (HW/)
    │   └── dev_hardware_<tâche>
    ├── dev_software         ← firmware Zephyr (SW/)
    │   └── dev_software_<tâche>
    ├── dev_meca             ← mécanique et modèles 3D (Meca/)
    │   └── dev_meca_<tâche>
    └── dev_gestion          ← comptes rendus, BOM, présentations (Project_management/)
        └── dev_gestion_<tâche>
```

- `main`, `dev` et les quatre branches de domaine ne reçoivent **jamais** de commit direct.
- On travaille **uniquement** sur une branche de tâche, nommée `dev_<domaine>_<tâche>`.
  Exemples : `dev_hardware_alimentation`, `dev_software_pid`, `dev_meca_chassis`.
- Une branche de tâche part toujours de **sa** branche de domaine.

### Circuit des Pull Requests

Les modifications remontent **toujours** dans cet ordre, par Pull Request (PR) :

```text
dev_<domaine>_<tâche>  ──PR──►  dev_<domaine>  ──PR──►  dev  ──PR──►  main
```

| Destination      | Sources autorisées                                         |
|------------------|------------------------------------------------------------|
| `main`           | `dev` uniquement                                           |
| `dev`            | `dev_hardware`, `dev_software`, `dev_meca`, `dev_gestion`  |
| `dev_<domaine>`  | les branches `dev_<domaine>_<tâche>` uniquement            |

- Toute PR vers `dev` ou `main` doit être relue et approuvée par le responsable du dépôt avant fusion.
- Les force-push sont interdits sur toutes les branches partagées.

### Travailler sur une tâche

```bash
# 1. Se mettre à jour
git switch main
git pull

# 2. Créer sa branche de tâche à partir de son domaine (exemple : hardware)
git switch -c dev_hardware_alimentation origin/dev_hardware

# 3. Travailler, puis enregistrer
git add HW
git commit -m "HW : ajout du fusible sur l'alimentation 3,3 V"

# 4. Envoyer sur GitHub
git push -u origin dev_hardware_alimentation
```

Ouvrir ensuite la PR sur GitHub vers la branche de domaine (`base: dev_hardware`).

> ⚠️ **GitHub propose `main` par défaut : il faut changer la base à chaque fois.** Le plus sûr est d'ouvrir la PR par un lien où elle est déjà choisie :
> `https://github.com/The-Guily/Le-Guily/compare/dev_<domaine>...dev_<domaine>_<tâche>`
>
> Attendre ensuite la fin des vérifications avant de fusionner : elles ferment une PR qui part vers la mauvaise branche.

Règles :
- Une branche de tâche = un sujet. On ne mélange pas HW et SW dans la même branche.
- Message de commit : `<DOMAINE> : <ce qui a été fait>` (`HW :`, `SW :`, `Meca :`, `Gestion :`).
- Une fois la PR fusionnée, la branche de tâche est supprimée.

### Modifier un fichier depuis le site GitHub

Ne jamais enregistrer directement dans `main` ou `dev`.
Au moment de valider la modification, choisir :
**« Create a new branch for this commit and start a pull request »**,
et nommer la branche `dev_<domaine>_<tâche>`.

### Robot de vérification

Le fichier `.github/workflows/verif-branches.yml` contrôle automatiquement le dépôt :

- **Pull Request hors circuit** (par exemple `dev_software` → `main`) : la PR est **fermée automatiquement** avec un commentaire.
- **Push direct sur `main` ou `dev`** : la branche est **remise dans son état précédent** et une issue est ouverte. Les commits ne sont pas perdus : ils restent sur l'ordinateur de leur auteur, il suffit de les mettre sur une branche de tâche et d'ouvrir une PR.
- Le robot ne peut pas annuler une modification des fichiers `.github/workflows/` : ces fichiers ne se modifient que par PR.

### Après une fusion dans `main` (responsable du dépôt)

Le responsable réaligne toutes les branches de développement sur `main` :

```bash
git switch main
git pull
git push origin main:dev main:dev_meca main:dev_hardware main:dev_software main:dev_gestion
```

Sans cette étape, une branche de domaine travaillerait sur une version dépassée du projet.

### Fichiers KiCad, Excel, PowerPoint, SolidWorks

Git ne sait pas fusionner deux modifications d'un même fichier binaire ou KiCad.
**Une seule personne à la fois** travaille sur un même schéma, PCB, tableur ou présentation : prévenir l'équipe avant de commencer.

### Fichiers à ne pas envoyer

Le fichier `.gitignore` exclut automatiquement :
`.DS_Store`, fichiers verrou Office (`~$…`), préférences et sauvegardes KiCad (`*.kicad_prl`, `*-backups/`, `.history/`), dossiers de compilation (`SW/build/`, `SW/.cache/`).
Ne pas forcer leur ajout.
---

## Licence

Le travail de l'équipe est publié sous licence [MIT](LICENSE) : il peut être utilisé, modifié et partagé, à condition de conserver le nom des auteurs et le texte de la licence.

Les documents et modèles 3D de tiers (datasheets, fabricants, CESI) restent la propriété de leurs auteurs.
