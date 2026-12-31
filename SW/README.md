# SW – Firmware du robot Le-Guily

Firmware embarqué du robot, écrit en **C** avec **Zephyr RTOS**, pour le STM32WB55 de la carte WeAct.

> **Installer l'environnement de développement :** voir [installation.md](installation.md).
>
> Le matériel (brochage, alimentation, connecteurs) est décrit dans le [README hardware](../HW/README.md).

---

## En bref

| Élément | Valeur |
|---------|--------|
| Microcontrôleur | STM32WB55CGU6 |
| Carte Zephyr | `weact_stm32wb55_core` |
| Système d'exploitation | Zephyr RTOS, version figée dans le `Makefile` (`ZEPHYR_REV`) |
| Compilation | Dans un conteneur Docker (`zephyrprojectrtos/zephyr-build`), lancé par le `Makefile` |
| Langage | C |

Commandes principales, à lancer depuis le dossier `SW` :

| Commande | Rôle |
|----------|------|
| `make build` | Compiler le firmware pour la carte |
| `make rebuild` | Tout recompiler depuis zéro |
| `make flash` | Programmer le STM32 avec une sonde ST-Link |
| `make flash_usb` | Programmer le STM32 par USB (mode DFU) |
| `make test` | Lancer tous les tests du firmware dans le simulateur QEMU, sans carte |
| `make dashboard` | **Contrôler le robot** depuis un PC, avec l'appli Python : direct, essais, comparaison, logs (voir [dashboard/README.md](dashboard/README.md)) |
| `make help` | Afficher toutes les commandes |

---

## Architecture logicielle

L'architecture logicielle est divisée en plusieurs couches.

```text
                          APPLICATION LE-GUILY
                                   │
       ┌───────────────┬───────────┴───┬───────────────┐
       │               │               │               │
       ▼               ▼               ▼               ▼
    CONTROL          SAFETY      MODULE MANAGER    TELEMETRY
       │               │               │               │
   PID / LQR      Protections      Extensions     BLE / mesures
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
     ┌───────────┬─────────────┼─────────────┬─────────────┐
     ▼           ▼             ▼             ▼             ▼
    IMU        MOTORS       ENCODERS      BATTERY         BLE
                               │
                               ▼
                          ZEPHYR RTOS
                               │
     ┌───────────┬─────────────┼─────────────┬─────────────┐
     ▼           ▼             ▼             ▼             ▼
    SPI         PWM          TIMERS         ADC           BLE
     │
     ├── UART (LPUART1)
     ├── USB (console)
     └── GPIO
                               │
                               ▼
                           STM32WB55
```

Le BLE fait partie intégrante du système de base. Il n'est donc pas considéré comme un module d'extension.

La console de débogage passe par l'**USB** de la carte (USART1 n'est pas disponible avec le brochage retenu).

---

## Organisation du code

```text
SW/
├── Makefile                  commandes make (compilation dans Docker, flash, tests…)
├── CMakeLists.txt            point de départ de la compilation : appelle celui de chaque couche
├── VERSION                   version du firmware, à changer avant chaque release
├── prj.conf                  options Zephyr communes à toutes les cartes
├── sections-rom.ld           table des drivers (remplie par LEGUILY_DRIVER_DEFINE et LEGUILY_DRIVER_DEFINE_CRITICAL)
├── boards/
│   ├── weact_stm32wb55_core.conf       options Zephyr de la vraie carte
│   └── weact_stm32wb55_core.overlay    description du matériel (SPI, ADC, encodeurs, console)
│
├── scripts/
│   ├── check_layers.py       vérifie le respect des couches (make check_layers)
│   └── zephyr_init.sh        téléchargement de Zephyr et de ses modules (make init)
├── tests/                    tests Ztest, un dossier par test (make test)
├── LeGuilyModule/            librairie Arduino pour la passerelle ESP32
├── dashboard/                appli Python pour contrôler le robot (make dashboard)
└── src/
    ├── main.c                point d'entrée : initialise les drivers
    ├── robot_config.h        TOUS LES RÉGLAGES DU ROBOT
    ├── driver_init.h         macros LEGUILY_DRIVER_DEFINE et LEGUILY_DRIVER_DEFINE_CRITICAL (driver indispensable)
    ├── user/                 VOS MODULES (avec un exemple à copier)
    ├── app/                  couche APPLICATION
    │   ├── priorities.h      priorités des threads et taille de leur pile
    │   ├── boot/             feu vert de main quand les drivers sont prêts
    │   ├── channels/         données partagées entre les threads (zbus)
    │   ├── control/          boucle d'équilibre
    │   ├── safety/           surveillance de la batterie
    │   ├── module_manager/   dialogue avec la passerelle ESP32
    │   ├── telemetry/        envoi des données par Bluetooth
    │   └── recorder/         enregistrement des essais (datalog)
    ├── services/             couche SERVICES
    │   ├── balance/          filtre d'angle + double PID
    │   ├── wheels/           position et vitesse des roues
    │   ├── safety_check/     règles de sécurité : chute, départ, batterie, IMU
    │   ├── robot_mode/       états du robot
    │   ├── datalog/          tampon circulaire des mesures
    │   └── motion/
    ├── drivers/              couche DRIVERS
    │   ├── imu/  motor/  encoder/  battery/
    │   ├── ble/  ext_uart/   liaisons Bluetooth et ESP32
    │   └── watchdog/  led/
    └── algorithms/           calculs utilisés par les services
        └── angle/  pid/
```

Chaque module a un fichier `.c` (le code) et un fichier `.h` (les fonctions qu'il propose aux autres modules).

Les threads ne sont pas lancés par `main.c` : chacun est déclaré dans son propre fichier avec `K_THREAD_DEFINE`, et Zephyr le démarre automatiquement. `main.c` se contente d'initialiser les drivers, puis se termine. `control` et `safety` attendent son feu vert (`app/boot`), donné une fois les drivers indispensables prêts : IMU, encodeurs, moteurs et batterie.

### État d'avancement

| Module | Couche | État actuel |
|--------|--------|-------------|
| `app/boot` | Application | Fait attendre CONTROL et SAFETY jusqu'à ce que les drivers indispensables soient prêts. Si l'un d'eux échoue, le robot passe en défaut |
| `app/control` | Application | Boucle à 200 Hz (toutes les 5 ms), cadencée par un timer qui **remplace provisoirement** l'interruption de l'IMU. Lit les capteurs, calcule la commande, applique la sécurité et commande les moteurs |
| `app/safety` | Application | Mesure la batterie environ deux fois par seconde (moyenne sur 10 mesures), avertit sous 10,5 V et demande l'arrêt sous 9,9 V |
| `app/module_manager` | Application | Envoie le heartbeat à la passerelle et décode les trames reçues. La liste des modules et les autorisations restent à écrire |
| `app/telemetry` | Application | Envoie la tension de la batterie en BLE toutes les 150 ms. La trame complète de 20 octets reste à écrire |
| `app/recorder` | Application | Garde les 20 dernières secondes d'équilibre, les copie en flash à l'arrêt et les envoie en CSV par USB |
| `app/channels` | Application | Deux canaux zbus : état du robot (publié par CONTROL) et batterie (publié par SAFETY) |
| `services/balance` | Services | Filtre complémentaire et double PID : la vitesse choisit l'angle, l'angle choisit la commande |
| `services/wheels` | Services | Position et vitesse des roues et du robot, à partir de l'angle des encodeurs |
| `services/safety_check` | Services | Détection de chute, départ après une seconde droit et immobile, batterie trop faible, IMU débranchée, mesure de batterie périmée |
| `services/robot_mode` | Services | Cinq états : repos, équilibre, chute, défaut, batterie faible |
| `services/datalog` | Services | Tampon circulaire utilisé par `recorder` |
| `drivers/imu` | Drivers | Initialisation et lecture de l'accéléromètre et du gyroscope en SPI |
| `drivers/motor` | Drivers | Commande des deux DRV8871 en PWM à 20 kHz (TIM16 et TIM17). Seul CONTROL a le droit de s'en servir |
| `drivers/encoder` | Drivers | Lecture de l'angle des deux roues (TIM1 et TIM2 en mode encodeur, 836 impulsions par tour de roue) |
| `drivers/battery` | Drivers | Lecture de la tension sur l'ADC (PA4), corrigée du pont diviseur |
| `drivers/ble` | Drivers | Annonce BLE sous le nom `Le_Guily`, service avec une caractéristique de télémétrie (envoi) et une de commande. Les commandes reçues **ne sont pas encore traitées** |
| `drivers/ext_uart` | Drivers | Liaison série avec la passerelle ESP32 (LPUART1) |
| `drivers/watchdog` | Drivers | Redémarre la carte si la boucle de contrôle se bloque plus de 100 ms |
| `drivers/led` | Drivers | LED de la carte (PE4), allumée dès que le programme a démarré |
| `algorithms/angle`, `algorithms/pid` | Algorithmes | Écrits et testés |
| `services/motion` | Services | Fichiers vides, pas encore compilés |

> Le firmware compile et ses tests passent en simulation, mais il **n'a pas encore tourné sur la vraie carte**. `MOTORS_ENABLED` vaut 0 dans `robot_config.h` : les moteurs restent coupés tant que le sens de la commande n'a pas été vérifié.

Chaque couche a son `CMakeLists.txt` (`src/drivers`, `src/algorithms`, `src/services`, `src/app`) : un fichier `.c` n'est compilé que s'il y est listé. Seule exception, `src/user/` : tout ce qu'on y met est compilé automatiquement.

---

## Régler le robot

Tous les réglages sont dans **`src/robot_config.h`**, avec leur unité en commentaire : gains des PID, angle de chute, axes et sens de l'IMU, roues, seuils de la batterie, durée d'enregistrement.

1. Changer une valeur, puis `make build` et `make flash`.
2. Faire un essai, puis le récupérer avec `make dashboard`. Chaque essai garde les gains utilisés : on peut donc comparer plusieurs réglages.

Deux précautions :

- Changer **un seul gain à la fois**, sinon on ne sait pas lequel a agi.
- `MAX_ANGLE` doit rester bien plus petit que `MAX_FALL_ANGLE`. Sinon, le robot pourrait se pencher volontairement jusqu'à l'angle où il se croit tombé.

---

## Ajouter son module

On peut ajouter une fonctionnalité **sans modifier le reste du firmware**. Pour un module branché sur l'ESP32, voir plutôt [Interface des modules d'extension](#interface-des-modules-dextension).

**1. Copier l'exemple**, depuis `SW/` :

```bash
cp -r src/user/exemple src/user/mon_module
mv src/user/mon_module/exemple.c src/user/mon_module/mon_module.c
```

**2. Remplacer partout le mot `exemple` par `mon_module`** dans le nouveau fichier. Deux modules ne peuvent pas porter le même nom.

**3. Écrire son code** à deux endroits :

| Fonction | Quand elle s'exécute | À quoi elle sert |
|----------|----------------------|------------------|
| `mon_module_init()` | une fois, au démarrage | préparer son matériel ; renvoyer 0 si tout va bien |
| `thread_mon_module()` | en boucle, en parallèle du robot | faire le travail du module |

**4. Compiler** avec `make build`. Rien à ajouter dans un `CMakeLists.txt`.

Les messages du module (`LOG_INF`, `LOG_WRN`, `LOG_ERR`) se lisent dans l'onglet Logs de `make dashboard`.

### Lire l'état du robot

Les données du robot sont publiées sur des **canaux zbus**, que tout le monde peut lire :

```c
struct robot_state state;

if (zbus_chan_read(&robot_state_chan, &state, K_MSEC(10)) == 0) {
    // state.angle (rad), state.speed (m/s), state.cmd (%), state.mode (voir robot_mode.h)
}
```

`battery_chan` donne de la même façon la tension de la batterie (`voltage_mv`) et si elle est trop faible (`low`).

### Les règles

- **Toujours une pause dans la boucle** (`k_msleep`). Sans elle, le module occupe tout le temps de calcul laissé par les autres.
- **Garder la priorité `PRIORITY_USER`**, la plus basse : l'équilibre passe toujours avant.
- **Un module lit l'état du robot, il ne le modifie pas** : une publication sur ces canaux est refusée, et les moteurs n'obéissent qu'à CONTROL.
- La pile d'un module (`STACK_SIZE`) fait 1 024 octets : déclarer les grands tableaux en `static`.

---

## Threads Zephyr

Le logiciel est organisé autour de plusieurs tâches (threads) ayant des niveaux de priorité différents. Les priorités sont définies dans `src/app/priorities.h` : **plus le nombre est petit, plus le thread est prioritaire**.

| Thread | Priorité (`priorities.h`) |
|--------|---------------------------|
| CONTROL | 0 |
| SAFETY | 1 |
| MODULE MANAGER | 2 |
| TELEMETRY | 3 |
| RECORDER | 4 |
| USER (modules de `src/user/`) | 5 |

Rôle prévu de chaque thread :

```text
ZEPHYR
│
├── CONTROL THREAD                     priorité TRÈS HAUTE
│   │
│   ├── périodique ~200-500 Hz, cadencé par l'interruption de l'IMU
│   ├── lecture IMU
│   ├── lecture encodeurs
│   ├── estimation de l'état
│   ├── PID / LQR
│   └── commande moteurs
│
├── SAFETY                              priorité HAUTE
│   │
│   ├── angle maximum
│   ├── surveillance batterie
│   ├── watchdog
│   ├── erreurs capteurs
│   ├── détection de moteur bloqué (commande forte, encodeur immobile)
│   ├── coupure des moteurs (sorties PWM coupées → roue libre)
│   └── coupure matérielle des alimentations des extensions (MOSFET, PB0)
│
├── MODULE MANAGER                      priorité MOYENNE
│   │
│   ├── système d'extension
│   ├── décodage des trames
│   ├── autorisation des actions selon la classe d'impact
│   └── modules optionnels
│
└── TELEMETRY                           priorité BASSE
    │
    ├── BLE
    ├── commandes du PC (appli Python)
    ├── télémétrie
    └── logging / debug / mesures (console USB)
```

---

## Principe de fonctionnement temps réel

La boucle de contrôle de l'équilibre constitue la fonction critique du système.

```text
          CONTROL LOOP
           200-500 Hz
                │
                ▼
        ÉQUILIBRE DU ROBOT
                │
                │
       NE DÉPEND JAMAIS DU
                │
                ▼
       SYSTÈME D'EXTENSION
                │
    ┌───────────┼───────────┐
    │           │           │
    ▼           ▼           ▼
  Wi-Fi        Bras       LiDAR
```

Une défaillance d'un module ou du système d'extension ne doit pas empêcher la boucle de contrôle de fonctionner.

La boucle de contrôle tourne tant que le robot est sous tension. En revanche, elle **coupe les moteurs** en cas de chute, de défaut (IMU, encodeurs, moteurs) ou de batterie trop faible. Après une chute, le robot repart s'il est tenu droit et immobile pendant une seconde ; après un défaut ou une batterie faible, il faut le redémarrer.

La perte d'un module peut entraîner l'annulation des consignes provenant de ce module ou la désactivation de la fonctionnalité correspondante, mais elle ne doit pas provoquer l'arrêt de la boucle d'équilibrage.

---

## Interface des modules d'extension

### Pourquoi une passerelle ESP32

- **Carte retenue** : ESP32-DevKitC-32E (voir la [BOM](../Project_management/BOM/BOM_Le-Guily.xlsx)).
- **Une seule UART côté base** : le STM32WB55 n'en a qu'une de disponible.
- **3 UART sur l'ESP32** : une vers la base, une pour le débogage USB, une de réserve (LiDAR, Raspberry Pi…).
- **Beaucoup plus de mémoire et de puissance** qu'une Arduino Nano, qui est trop limitée pour gérer plusieurs options.
- **Wi-Fi et Bluetooth intégrés.**
- **Programmable avec l'IDE Arduino.**

Une éventuelle Raspberry Pi dialogue avec l'ESP32, et non directement avec la base.

Si une seule passerelle ne suffit plus, la liaison pourra évoluer vers un bus **RS-485**, sans modifier l'API de la librairie.

### Principe

Le robot est séparé en deux parties :

- **La base** : STM32WB55 + Zephyr RTOS, développée en C. Elle gère l'équilibre, les moteurs, les capteurs essentiels, la sécurité, le BLE et la télémétrie.
- **Les modules** : capteurs, actionneurs, communications ou unités de calcul supplémentaires, gérés par la passerelle ESP32 et développés indépendamment grâce à la librairie **LeGuily-Module**.

Toutes les extensions passent par la librairie Arduino **LeGuily-Module**, exécutée sur la passerelle ESP32.

La passerelle communique avec la base uniquement via un **protocole série documenté**.

```text
┌──────────────────────────────┐              ┌───────────────────────────┐
│        BASE LE-GUILY         │              │     PASSERELLE ESP32      │
│   STM32WB55 + ZEPHYR (C)     │              │      (IDE Arduino)        │
│                              │              │                           │
│  CONTROL / SAFETY            │              │  Sketchs des options      │
│        ▲                     │              │        │                  │
│        │ validation          │   LPUART1    │        ▼                  │
│  MODULE MANAGER  ◄───────────┼─────────────►┼─ Librairie LeGuily-Module │
│  (décodage des trames)       │              │  (encodage des trames)    │
└──────────────────────────────┘              └───────────────────────────┘
```

**Règle fondamentale : le module demande, la base décide.**

La base vérifie, borne ou refuse chaque commande reçue.

Un module défaillant, déconnecté ou mal programmé ne doit jamais compromettre l'équilibre du robot.

### Classes d'impact

La base ne connaît pas les modules un par un : elle connaît des **classes d'impact**. À sa connexion, chaque module se présente avec sa classe, et la base applique la règle de cette classe. Ajouter un nouveau module ne demande donc **aucune modification du firmware de la base**.

| Classe | Exemples | Règle appliquée par la base |
|--------|----------|-----------------------------|
| **0 — Capteur** | Distance, température, caméra | Toujours autorisé : envoi de mesures uniquement |
| **1 — Actionneur léger** | LED, buzzer, petit servo de tourelle | Autorisé si le robot est stable |
| **2 — Masse mobile** | Bras, pince chargée | Autorisé seulement si le robot est très stable et presque à l'arrêt, avec vitesse limitée |
| **3 — Mouvement du robot** | Module « cerveau » : suivi de ligne, évitement | Consignes de vitesse toujours bornées par la base |

Les seuils (inclinaison, vitesse) sont des **paramètres réglables**, sans modification du code.

### Autorisation des actions

Les modules des classes 1 et 2 (actionneurs) demandent une autorisation avant d'agir. La base accorde une autorisation **limitée dans le temps**, que le module doit renouveler :

```text
ESP32 (bras)                               STM32 (base)
     │                                          │
     │── ACTION_REQUEST ───────────────────────►│  robot stable ? batterie OK ?
     │◄── ACTION_GRANT (500 ms, vitesse max) ───│
     │   (bouge le bras)                        │
     │── ACTION_REQUEST (renouvellement) ──────►│
     │◄── ACTION_GRANT (500 ms) ────────────────│
     │                                          │  le robot penche trop !
     │◄── ACTION_REVOKE ────────────────────────│
     │   (arrête le bras)                       │
```

Si la liaison est coupée, l'autorisation expire et le module **doit s'arrêter de lui-même**.

### Communication

#### Sens des échanges

```text
MODULE ──► BASE
│
├── présentation (identifiant, nom, classe d'impact)
├── données capteur (distance, température, etc.)
├── commandes de mouvement
│   (module "cerveau" : suivi de ligne, évitement…)
├── demandes d'autorisation d'action
└── heartbeat (le module signale qu'il est vivant)

BASE ──► MODULE
│
├── commandes actionneur
├── autorisations, refus et révocations d'action
├── état du robot (angle, vitesse, batterie)
└── heartbeat
```

### Couche physique

| Liaison | Statut | Justification |
|---------|--------|---------------|
| **UART** (LPUART1) | **Retenue** | Liaison point à point vers la passerelle ESP32 (PA2 / PA3 côté STM32, IO16 / IO17 côté ESP32, par le connecteur J5), qui porte toutes les options |
| RS-485 | Évolution possible | Si plusieurs passerelles deviennent nécessaires ; transceiver RS-485 par carte |
| CAN | Écartée | Le STM32WB55 n'a pas de périphérique CAN ; il faudrait un contrôleur externe |

L'objectif est que l'API de la librairie **LeGuily-Module** reste identique quelle que soit la couche physique.

### Format de trame proposé

```text
┌──────┬───────────┬──────┬────────┬─────────────┬──────┐
│ SOF  │ ID MODULE │ TYPE │ LENGTH │   PAYLOAD   │ CRC8 │
│ 0xAA │  1 octet  │ 1 o. │ 1 o.   │  0-32 o.    │ 1 o. │
└──────┴───────────┴──────┴────────┴─────────────┴──────┘
```

| Champ | Description |
|-------|-------------|
| SOF | Début de trame, toujours `0xAA` |
| ID MODULE | Identifiant unique du module (`0x00` réservé à la base) |
| TYPE | Type de message |
| LENGTH | Nombre d'octets du payload |
| PAYLOAD | Données du message |
| CRC8 | Contrôle d'intégrité ; toute trame invalide est ignorée |

#### Types de messages proposés

| Code | Nom | Sens | Description |
|------|-----|------|-------------|
| `0x01` | HEARTBEAT | ↔ | Signal de présence |
| `0x02` | SENSOR_VALUE | module → base | Valeur d'un capteur (canal + valeur) |
| `0x03` | MOTION_CMD | module → base | Consigne de mouvement (vitesse, rotation) |
| `0x04` | ACTUATOR_CMD | base → module | Commande d'un actionneur |
| `0x05` | ROBOT_STATE | base → module | État du robot (angle, vitesse, batterie) |
| `0x06` | ERROR | ↔ | Signalement d'erreur |
| `0x07` | ACTION_REQUEST | module → base | Demande de lancer une action |
| `0x08` | ACTION_GRANT | base → module | Autorisation, avec sa durée et ses limites (vitesse max) |
| `0x09` | ACTION_DENY | base → module | Refus, avec la raison (robot instable, batterie faible…) |
| `0x0A` | ACTION_REVOKE | base → module | Arrêt immédiat de l'action en cours |
| `0x0B` | MODULE_INFO | module → base | Présentation à la connexion : identifiant, nom, classe d'impact |


#### Contrôle d'intégrité (CRC8)

| Paramètre | Valeur |
|-----------|--------|
| Variante | CRC-8 « standard » |
| Polynôme | `0x07` |
| Valeur de départ | `0x00` |
| Octets couverts | De l'ID MODULE jusqu'à la fin du PAYLOAD (le SOF est exclu) |
| Valeur de contrôle | Le CRC des 9 caractères ASCII `"123456789"` vaut `0xF4` |

Exemple : un HEARTBEAT du module `0x21` s'écrit `AA 21 01 00 3D`.

#### Champ ID MODULE

L'ID désigne toujours **le module concerné** par le message :

- quand un module parle à la base : l'ID est celui du module **expéditeur** ;
- quand la base parle à un module : l'ID est celui du module **destinataire**.

| ID | Signification |
|----|---------------|
| `0x00` | Réservé à la base, jamais attribué à un module |
| `0x01` à `0xFE` | Modules |
| `0xFF` | Tous les modules (diffusion), par exemple pour ROBOT_STATE et le HEARTBEAT de la base |

#### Contenu des payloads

Règles communes :

- Les nombres sur plusieurs octets sont envoyés en **little-endian** (octet de poids faible en premier).
- Les `float` sont au format **IEEE 754** sur 4 octets.
- L'ID et le type ne sont jamais répétés dans le payload : ils sont déjà dans l'en-tête.
- Unités du Système international : mètres, secondes, radians.

| Code | Nom | Payload | Taille |
|------|-----|---------|--------|
| `0x01` | HEARTBEAT | *(vide)* | 0 o. |
| `0x02` | SENSOR_VALUE | `uint8_t` canal + `float` valeur | 5 o. |
| `0x03` | MOTION_CMD | `float` vitesse (m/s) + `float` rotation (rad/s) | 8 o. |
| `0x04` | ACTUATOR_CMD | `uint8_t` commande + `float` valeur | 5 o. |
| `0x05` | ROBOT_STATE | `float` angle (rad) + `float` vitesse (m/s) + `uint16_t` batterie (mV) | 10 o. |
| `0x06` | ERROR | `uint8_t` code d'erreur | 1 o. |
| `0x07` | ACTION_REQUEST | *(vide)* | 0 o. |
| `0x08` | ACTION_GRANT | `uint16_t` durée (ms) + `uint8_t` vitesse max (% de la vitesse max du module) | 3 o. |
| `0x09` | ACTION_DENY | `uint8_t` raison | 1 o. |
| `0x0A` | ACTION_REVOKE | `uint8_t` raison | 1 o. |
| `0x0B` | MODULE_INFO | `uint8_t` classe d'impact + `uint8_t` version du protocole + nom (0 à 16 caractères ASCII, sans `\0` final) | 2 à 18 o. |

- **Canal** (SENSOR_VALUE) : numéro de la mesure à l'intérieur du module (exemple : 0 = température, 1 = humidité). Un module à une seule mesure utilise le canal 0.
- **Commande** (ACTUATOR_CMD) : numéro de l'action à l'intérieur du module (exemple : 0 = position du bras, 1 = pince).
- **Nom** (MODULE_INFO) : sa longueur se déduit du champ LENGTH : `LENGTH − 2`.
- **Version du protocole** : actuellement `1`.

#### Raisons de refus et de révocation (ACTION_DENY, ACTION_REVOKE)

| Code | Nom | Signification | Réaction attendue du module |
|------|-----|---------------|-----------------------------|
| `0x01` | `LEGUILY_REASON_TILT` | Robot trop incliné | Redemander plus tard |
| `0x02` | `LEGUILY_REASON_SPEED` | Robot trop rapide | Redemander plus tard |
| `0x03` | `LEGUILY_REASON_BATTERY` | Batterie faible | Ne plus demander |
| `0x04` | `LEGUILY_REASON_UNKNOWN_MODULE` | Module inconnu de la base | Renvoyer son MODULE_INFO |
| `0x05` | `LEGUILY_REASON_POWER_OFF` | Alimentation des extensions coupée | S'arrêter |

#### Codes d'erreur (ERROR)

| Code | Nom | Signification |
|------|-----|---------------|
| `0x01` | `LEGUILY_ERROR_UNKNOWN_TYPE` | Type de message inconnu |
| `0x02` | `LEGUILY_ERROR_BAD_LENGTH` | Longueur de payload incorrecte pour ce type |
| `0x03` | `LEGUILY_ERROR_FORBIDDEN_MESSAGE` | Message interdit pour la classe du module (exemple : MOTION_CMD envoyé par un capteur) |

Une trame dont le CRC est faux est ignorée sans réponse : son ID est peut-être lui-même abîmé.

Toutes ces valeurs sont définies dans `LeGuilyModule/src/leguily_protocol.h`, partagé par la passerelle ESP32 et la base STM32.

### Règles de sécurité côté base

- Toute consigne de mouvement est **bornée** (vitesse et rotation maximales).
- Chaque module est traité selon sa **classe d'impact**, jamais selon son identité.
- Les autorisations d'action sont **limitées dans le temps** et peuvent être révoquées à tout moment.
- Un module qui n'envoie plus de heartbeat pendant un délai défini est considéré comme **déconnecté**.
- Les consignes provenant d'un module déconnecté sont annulées.
- La déconnexion ou la défaillance d'un module **n'arrête pas la boucle d'équilibrage**.
- La boucle de contrôle tourne tant que le robot est sous tension ; seuls une chute, un défaut de la base ou une batterie trop faible coupent les moteurs.
- Les trames invalides (CRC faux, ID inconnu, longueur incohérente) sont **ignorées**.
- Le traitement des modules s'exécute dans un thread de priorité inférieure à CONTROL et SAFETY.
- Le système d'extension ne doit jamais pouvoir bloquer CONTROL ou SAFETY.
- En dernier recours, SAFETY **coupe les alimentations des extensions** (MOSFET commandés par PB0).

---

## Librairie Arduino LeGuily-Module

La librairie masque le protocole de communication. Elle s'exécute sur la passerelle ESP32.

L'étudiant manipule uniquement des fonctions simples sans avoir à modifier le firmware principal du STM32.

### Structure

```text
LeGuilyModule/
├── library.properties
├── src/
│   ├── LeGuilyModule.h       ce que l'étudiant utilise
│   ├── LeGuilyModule.cpp
│   ├── leguily_protocol.h    valeurs du protocole, partagées avec la base
│   ├── leguily_frame.*       encodage et décodage des trames, partagés avec la base
│   ├── leguily_payload.*     contenu des messages
│   └── leguily_module.*      fonctionnement interne d'un module
├── examples/
│   ├── BasicSensor/
│   └── BasicActuator/
└── test/                     tests du décodeur de trames
```

### API

```cpp
void begin(uint8_t id, leguily_impact_class_t impactClass, const char *name = "");  // initialisation + présentation à la base (nom : 16 caractères max)
void sendValue(uint8_t channel, float value);                  // envoi d'une donnée capteur
void sendMotion(float speed, float rotation);                  // consigne de mouvement
bool requestAction();                                          // demande (ou renouvelle) l'autorisation d'agir
bool isConnected();                                            // vrai si la base a donné des nouvelles depuis moins d'une seconde
void onCommand(void (*callback)(uint8_t cmd, float value));    // réception d'une commande
void update();                                                 // à appeler dans loop()
```

Classes d'impact : `CLASS_SENSOR`, `CLASS_LIGHT_ACTUATOR`, `CLASS_MOVING_MASS`, `CLASS_MOTION`.

### Exemples

Capteur :

```cpp
#include <LeGuilyModule.h>

LeGuilyModule robot;

void setup() {
  robot.begin(0x21, CLASS_SENSOR);
}

void loop() {
  robot.sendValue(0, analogRead(A0));
  robot.update();
}
```

Masse mobile (bras) :

```cpp
#include <LeGuilyModule.h>

LeGuilyModule robot;

void setup() {
  robot.begin(0x30, CLASS_MOVING_MASS);
}

void loop() {
  if (robot.requestAction()) {   // la base applique la règle de la classe 2
    bougerLeBras();
  } else {
    arreterLeBras();
  }
  robot.update();
}
```

### Règle importante : ne jamais bloquer

La passerelle gère plusieurs options dans le même programme. **`delay()` est interdit** : il fige toute la passerelle, y compris le heartbeat, et la base considérerait la passerelle comme déconnectée. Les options doivent s'exécuter par petites étapes dans `loop()`, en mesurant le temps avec `millis()`.

### Installation

Arduino IDE → **Croquis → Inclure une bibliothèque → Ajouter la bibliothèque .ZIP**, puis sélectionner l'archive de la librairie.

Les exemples sont ensuite disponibles dans **Fichier → Exemples → LeGuilyModule**.