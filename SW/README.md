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
| `make run_test` | Compiler et lancer le firmware dans le simulateur QEMU |
| `make control_robot` | Ouvrir le tableau de bord Bluetooth (`le_guily.html`) |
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
                 MOTION                  POWER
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
├── Makefile                  commandes make (compilation dans Docker, flash, QEMU…)
├── CMakeLists.txt            liste des fichiers .c compilés et des dossiers d'en-têtes
├── prj.conf                  options Zephyr communes à toutes les cartes
├── boards/
│   ├── weact_stm32wb55_core.conf       options Zephyr de la vraie carte
│   ├── weact_stm32wb55_core.overlay    description du matériel (SPI, ADC, encodeurs, console)
│   ├── qemu_cortex_m3.conf             options pour le simulateur QEMU
│   └── qemu_cortex_m3.overlay          ADC émulé pour le simulateur
├── scripts/
│   └── zephyr_init.sh        téléchargement de Zephyr et de ses modules (make init)
├── le_guily.html             tableau de bord Bluetooth (make control_robot)
└── src/
    ├── main.c                point d'entrée : initialise les drivers
    ├── include.h             regroupe les en-têtes des modules
    ├── app/                  couche APPLICATION : un thread par dossier
    │   ├── priorities.h      priorités des threads et taille de leur pile
    │   ├── control/
    │   ├── safety/
    │   ├── module_manager/
    │   └── telemetry/
    ├── services/             couche SERVICES
    │   ├── motion/
    │   └── power/
    ├── drivers/              couche DRIVERS
    │   ├── imu/
    │   ├── motor/
    │   ├── encoder/
    │   ├── battery/
    │   └── ble/
    └── algorithms/           algorithmes de commande utilisés par CONTROL
        ├── pid/
        └── lqr/
```

Chaque module a un fichier `.c` (le code) et un fichier `.h` (les fonctions qu'il propose aux autres modules).

Les threads ne sont pas lancés par `main.c` : chacun est déclaré dans son propre fichier avec `K_THREAD_DEFINE`, et Zephyr le démarre automatiquement. `main.c` se contente d'initialiser les drivers, puis se termine.

### État d'avancement

| Module | Couche | État actuel |
|--------|--------|-------------|
| `app/control` | Application | Boucle à 200 Hz (toutes les 5 ms), cadencée par un timer qui **simule** l'interruption de l'IMU. Met à jour la position et la vitesse des roues, affiche la période mesurée |
| `app/safety` | Application | Lit la tension de la batterie toutes les 500 ms, en fait une moyenne glissante sur 10 mesures et l'affiche |
| `app/module_manager` | Application | Thread créé, boucle vide (toutes les 100 ms) |
| `app/telemetry` | Application | Envoie la tension de la batterie en BLE toutes les 150 ms |
| `drivers/imu` | Drivers | Initialisation et lecture de l'accéléromètre et du gyroscope en SPI |
| `drivers/encoder` | Drivers | Lecture des deux encodeurs (TIM1 et TIM2 en mode encodeur, 836 impulsions par tour de roue), calcul de la position et de la vitesse des roues et du robot |
| `drivers/battery` | Drivers | Lecture de la tension sur l'ADC (PA4) |
| `drivers/ble` | Drivers | Annonce BLE sous le nom `Le_Guily`, service avec une caractéristique de télémétrie (envoi) et une de commande (réception) |
| `drivers/motor` | Drivers | Fichiers vides, pas encore compilés |
| `services/motion`, `services/power` | Services | Fichiers vides, pas encore compilés |
| `algorithms/pid`, `algorithms/lqr` | Algorithmes | Fichiers vides, pas encore compilés |

Un fichier n'est compilé que s'il est listé dans `CMakeLists.txt` : il faut l'y ajouter quand on commence à l'écrire.

---

## Threads Zephyr

Le logiciel est organisé autour de plusieurs tâches (threads) ayant des niveaux de priorité différents. Les priorités sont définies dans `src/app/priorities.h` : **plus le nombre est petit, plus le thread est prioritaire**.

| Thread | Priorité (`priorities.h`) |
|--------|---------------------------|
| CONTROL | 0 |
| SAFETY | 1 |
| MODULE MANAGER | 2 |
| TELEMETRY | 3 |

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
    ├── commandes smartphone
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

La boucle d'équilibrage reste active tant que le robot est sous tension.

La perte d'un module peut entraîner l'annulation des consignes provenant de ce module ou la désactivation de la fonctionnalité correspondante, mais elle ne doit pas provoquer l'arrêt de la boucle d'équilibrage.