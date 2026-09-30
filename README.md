# Le-Guily

Robot auto-équilibré à deux roues, développé dans le cadre du projet **CESI A4 - SPI**.

L'architecture du robot est pensée pour être **modulaire et évolutive**. Le robot doit pouvoir fonctionner de manière autonome dans sa configuration minimale tout en permettant l'ajout ultérieur de capteurs, d'actionneurs ou de moyens de communication.

---

## Git workflow

La branche `main` représente la version stable du projet.

- Aucun développement directement sur `main`.
- Chaque modification doit être réalisée sur une branche dédiée.
- Toute intégration dans `main` doit passer par une Pull Request.
- Toute Pull Request doit être relue et approuvée par le responsable du repository avant fusion.
- Les force-push sur `main` sont interdits.

---

## Projet

**CESI A4 - SPI**

Objectif : conception et réalisation d'un robot auto-équilibré à deux roues disposant d'une architecture modulaire permettant l'ajout futur de nouvelles fonctionnalités.

---

# Proposition d'architecture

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
                    BUS D'EXTENSION
                            │
           ┌────────────────┼────────────────┐
           │                │                │
           ▼                ▼                ▼
        CAPTEURS        ACTIONNEURS     COMMUNICATION
           │                │                │
       LiDAR / ToF      Bras / Servo      Wi-Fi / LoRa
       GPS / etc.       Tourelle / etc.   etc.
```

Le système est séparé en deux parties :

- **Fonctions essentielles** : équilibre, moteurs, IMU, encodeurs et sécurité.
- **Fonctions optionnelles** : communication, capteurs supplémentaires, bras robotique, LiDAR, etc.

Le fonctionnement du robot ne doit pas dépendre des modules optionnels.

---

# Architecture Hardware

## Architecture principale

```text
                           BATTERIE
                           Li-Ion/Po
                              │
                 ┌────────────┴────────────┐
                 │                         │
                 ▼                         ▼
          PUISSANCE MOTEURS          POWER MANAGEMENT
                 │                         │
                 │                    5 V / 3.3 V
                 │                         │
                 │                         ▼
                 │                    STM32WB55
                 │                         │
                 │      ┌──────────────────┼─────────────────┐
                 │      │                  │                 │
                 │      ▼                  ▼                 ▼
                 │     I²C              TIMERS             ADC
                 │      │                  │                 │
                 │      ▼                  ▼                 ▼
                 │     IMU             ENCODEURS         BATTERIE
                 │   MPU6050          gauche/droit       monitoring
                 │
                 ▼
          DRIVER MOTEURS
         double pont en H
          │           │
          ▼           ▼
      MOTEUR G     MOTEUR D
          │           │
          ▼           ▼
        ROUE G       ROUE D
```

## Proposition de choix matériel

```text
Moteurs :

2 × JGA25-370
│
├── Alimentation : 12 V
├── Vitesse cible : ~100-150 RPM
├── Réducteur métallique
└── Encodeur quadrature intégré

gyroscope accéléromètre :

https://www.amazon.fr/ARCELI-MPU6050-Accéléromètre-Gyroscope-Convertisseur/dp/B07BVXN2GP/ref=asc_df_B07BVXN2GP?mcid=8aa5024e9ff43f0197e61f8862b608f2&tag=googshopfr-21&linkCode=df0&hvadid=701440269274&hvpos=&hvnetw=g&hvrand=4771606008470141350&hvpone=&hvptwo=&hvqmt=&hvdev=c&hvdvcmdl=&hvlocint=&hvlocphy=1005811&hvtargid=pla-928293154057&psc=1&hvocijid=4771606008470141350-B07BVXN2GP-&hvexpln=0

Driver moteur :

Double pont en H qui accepte le PWM.

https://fr.aliexpress.com/item/1005012572348485.html?aff_fsk=_oCAGN8R&src=AwinFR&pdp_npi=4%40dis%21EUR%210.63%210.63%21%21%21%21%21%40%2112000058717707621%21afff%21%21%21&af=720095&dp=26009_1790775982_54bcd058435e9e2e9c429904f3841de8&cn=26009&Afref=Best+Products+Reviews&sv1=affiliate&sv_campaign_id=720095&awc=26009_1790775982_54bcd058435e9e2e9c429904f3841de8&aff_fcid=0be2ca79dd4840e6b8f91b58459d71ca-1790775983263-09465-_ATOzdh&tt=CPS_NORMAL&aff_fsk=_ATOzdh&aff_platform=portals-tool&sk=_ATOzdh&aff_trace_key=0be2ca79dd4840e6b8f91b58459d71ca-1790775983263-09465-_ATOzdh&terminal_id=fa88690488174f548226f2c7d6357dc1&afSmartRedirect=y

batterie :

A choisi

système d'alim :

A choisir ou peut etre prendre batterie avec système compris.

Car alim logique et puissance pas la même certainement

Bornier d'option :

A choisir

roues :

A définir

chassi modèle 3D :

A voir modèle existant

```

La référence et le rapport de réduction définitifs devront être validés en fonction :

- de la masse finale du robot ;
- du diamètre des roues ;
- de la hauteur du centre de gravité ;
- du couple nécessaire ;
- du courant nominal ;
- du courant de blocage du moteur.

Le driver moteur sera dimensionné en fonction de ces caractéristiques.

---

## Architecture Hardware modulaire

Le STM32WB55 constitue le contrôleur principal du robot.

Plusieurs interfaces sont prévues afin de permettre l'ajout de nouveaux modules.

```text
                           STM32WB55
                               │
       ┌──────────┬────────────┼────────────┬──────────┐
       │          │            │            │          │
       ▼          ▼            ▼            ▼          ▼
      I²C        SPI          UART         CAN      GPIO/PWM
       │          │            │            │          │
       │          │            │            │          │
   CAPTEURS     MODULES     COMMUNICATION  MODULES   MODULES
    SIMPLES      RAPIDES       EXTERNES   INTELLIGENTS SIMPLES
       │          │            │            │          │
      ToF       écran         GPS          Bras       Servo
      temp      etc.          Wi-Fi        Tourelle   LED
      magnéto                  LoRa         etc.       Buzzer
```

### Connectique envisagée

```text
┌─────────────────────────────────────────────────────────┐
│                     MAIN BOARD                          │
│                                                        │
│                     STM32WB55                           │
│                                                        │
│  MOTOR L   MOTOR R      IMU       ENCODERS             │
│                                                        │
│ ───────────────── EXTENSIONS ────────────────────────   │
│                                                        │
│  I²C      SPI       UART       CAN       GPIO/PWM       │
│   ○        ○          ○         ○            ○          │
│                                                        │
│  3V3      5V        VBAT       GND                      │
│   ○        ○          ○         ○                       │
└─────────────────────────────────────────────────────────┘
```

Cette connectique permettra de développer de nouveaux modules sans modifier l'architecture principale du robot.

---

# Architecture Software

Le firmware principal est développé avec **Zephyr RTOS** sur le STM32WB55.

L'architecture logicielle est divisée en plusieurs couches.

```text
                    APPLICATION LE-GUILY
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
        ▼                  ▼                  ▼
     CONTROL            SAFETY          MODULE MANAGER
        │                  │                  │
     PID / LQR         Protections         Extensions
        │                                     │
        └──────────────────┬──────────────────┘
                           │
                           ▼
                       SERVICES
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
        ▼                  ▼                  ▼
     MOTION            TELEMETRY          POWER
        │                  │                  │
        └──────────────────┼──────────────────┘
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
    I²C       PWM         TIMERS       ADC         BLE
     │
     ├── SPI
     ├── UART
     ├── CAN
     └── GPIO
                           │
                           ▼
                       STM32WB55
```

---

## Threads Zephyr

Le logiciel est organisé autour de plusieurs tâches ayant des niveaux de priorité différents.

```text
ZEPHYR
│
├── CONTROL THREAD                     priorité TRÈS HAUTE
│   │
│   ├── périodique ~200-500 Hz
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
│   └── arrêt d'urgence
│
├── MODULE MANAGER                      priorité MOYENNE
│   │
│   ├── CAN
│   ├── I²C
│   ├── UART
│   └── modules optionnels
│
├── BLE                                 priorité MOYENNE/BASSE
│   │
│   ├── commandes smartphone
│   └── télémétrie
│
└── LOGGING                             priorité BASSE
    │
    └── debug / mesures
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
       NE DÉPEND JAMAIS DE
                │
    ┌───────────┼───────────┐
    │           │           │
    ▼           ▼           ▼
   BLE         Wi-Fi       Bras
```

Une défaillance d'un module optionnel ne doit donc pas empêcher le système de contrôle de fonctionner ou de placer le robot dans un état sûr.

---

# Architecture des modules

Le robot dispose d'un système d'extension permettant d'ajouter de nouvelles fonctionnalités.

```text
                         LE-GUILY
                            │
                     EXTENSION BUS
                            │
        ┌───────────────────┼───────────────────┐
        │                   │                   │
        ▼                   ▼                   ▼
    ACTIONNEURS         CAPTEURS          COMMUNICATION
        │                   │                   │
        ├─ Bras             ├─ LiDAR            ├─ Wi-Fi
        ├─ Pince            ├─ ToF              ├─ LoRa
        ├─ Tourelle         ├─ Ultrasons        ├─ GNSS
        └─ Servo            ├─ Température      └─ autre radio
                            ├─ Humidité
                            └─ Gaz
```

---

## Proposition de modules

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
│   ├── BLE                  ← intégré
│   ├── Wi-Fi                ← module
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
    └── Raspberry Pi
        ├── Linux
        ├── ROS 2
        ├── Caméra
        ├── Vision
        └── IA
```

---

# Types de modules

Afin de conserver une architecture modulaire, les extensions peuvent être séparées en trois catégories.

## Type A — Module simple

Capteur ou périphérique directement contrôlé par le STM32.

```text
STM32WB55
    │
    ├── I²C
    ├── SPI
    └── GPIO
         │
         ▼
      MODULE
```

Exemples :

- capteur ToF ;
- capteur de température ;
- magnétomètre ;
- écran OLED ;
- LEDs.

---

## Type B — Module intelligent

Module possédant son propre microcontrôleur.

```text
STM32WB55
    │
    │ CAN
    ▼
MCU SECONDAIRE
    │
    ├── Capteurs
    └── Actionneurs
```

Exemples :

- bras robotique ;
- pince motorisée ;
- tourelle ;
- module comportant plusieurs moteurs.

---

## Type C — Module de communication ou de calcul

```text
STM32WB55
    │
    ├── UART
    ├── SPI
    └── CAN
         │
         ▼
   MODULE EXTERNE
         │
    ┌────┴────┐
    │         │
   ESP32   Raspberry Pi
    │         │
  Wi-Fi    Linux / ROS 2
             │
         Vision / IA
```

---

# Architecture générale retenue

```text
                              LE-GUILY
                                 │
                    ┌────────────┴────────────┐
                    │                         │
                    ▼                         ▼
                 ÉNERGIE                 STM32WB55
                    │                    ZEPHYR RTOS
                    │                         │
          ┌─────────┴─────────┐       ┌──────┴───────┐
          │                   │       │              │
          ▼                   ▼       ▼              ▼
      ÉLECTRONIQUE        MOTEURS   CONTRÔLE    COMMUNICATION
          │                   │       │              │
          │              ┌────┴────┐  │             BLE
          │              │         │  │              │
         IMU          moteur G  moteur D             │
          │              │         │                 │
      encodeurs         roue      roue               │
                                                    
                                 │
                    ───── EXTENSION BUS ─────
                                 │
              ┌──────────────────┼──────────────────┐
              │                  │                  │
              ▼                  ▼                  ▼
           CAPTEURS          ACTIONNEURS      COMMUNICATION
              │                  │                  │
          LiDAR / ToF          Bras              Wi-Fi
          Caméra               Pince              LoRa
          GNSS                 Servo              etc.
              │                  │                  │
              └──────────────────┼──────────────────┘
                                 │
                                 ▼
                           FUTURS MODULES
```

---


# Interface des modules d'extension

## Principe

Le robot est séparé en deux mondes :

- **La base** (STM32 + Zephyr RTOS, en C) : équilibre, moteurs, capteurs essentiels et sécurité. Ce code est maintenu par le responsable du repository et n'est pas modifié pour ajouter un module.
- **Les modules** (Arduino) : capteurs, actionneurs ou unités de calcul supplémentaires, développés indépendamment grâce à la librairie **LeGuily-Module**.

Les deux communiquent uniquement via un **protocole série documenté**.

```text
┌──────────────────────────────┐              ┌──────────────────────────┐
│        BASE LE-GUILY         │              │     MODULE ARDUINO       │
│     STM32 + ZEPHYR (C)       │              │  (Nano, ESP32, etc.)     │
│                              │              │                          │
│  CONTROL / SAFETY            │              │  Sketch étudiant         │
│        ▲                     │              │        │                 │
│        │ validation          │   UART /     │        ▼                 │
│  MODULE MANAGER  ◄───────────┼── RS-485 ───►┼─ Librairie LeGuily-Module│
│  (décodage des trames)       │              │  (encodage des trames)   │
└──────────────────────────────┘              └──────────────────────────┘
```

**Règle fondamentale : le module demande, la base décide.**

La base vérifie, borne ou refuse chaque commande reçue. Un module défaillant, déconnecté ou mal programmé ne doit jamais compromettre l'équilibre du robot.

---

## Communication

### Sens des échanges

```text
MODULE ──► BASE
│
├── données capteur (distance, température, etc.)
├── commandes de mouvement (module "cerveau" : suivi de ligne, évitement…)
└── heartbeat (le module signale qu'il est vivant)

BASE ──► MODULE
│
├── commandes actionneur (ouvrir la pince, orienter la tourelle…)
├── état du robot (angle, vitesse, batterie)
└── heartbeat
```

### Évolution de la couche physique

| Version | Liaison | Nombre de modules | Matériel supplémentaire |
|---------|---------|-------------------|-------------------------|
| v0.1    | UART    | 1                 | aucun                   |
| v1      | RS-485  | plusieurs (bus)   | transceiver MAX485 ou équivalent par carte |
| v2 (option) | CAN | plusieurs (bus)   | contrôleur MCP2515 + transceiver par carte |

L'UART est une liaison point à point : il ne permet de connecter qu'un seul module par port. Le passage au RS-485 permet de connecter plusieurs modules sur un même bus sans modifier le protocole, chaque trame contenant l'identifiant du module.

**L'API de la librairie reste identique quelle que soit la couche physique.**

---

## Format de trame (proposition)

```text
┌──────┬───────────┬──────┬────────┬─────────────┬──────┐
│ SOF  │ ID MODULE │ TYPE │ LENGTH │   PAYLOAD   │ CRC8 │
│ 0xAA │  1 octet  │ 1 o. │ 1 o.   │  0-32 o.    │ 1 o. │
└──────┴───────────┴──────┴────────┴─────────────┴──────┘
```

| Champ     | Description |
|-----------|-------------|
| SOF       | Début de trame, toujours `0xAA` |
| ID MODULE | Identifiant unique du module (`0x00` réservé à la base) |
| TYPE      | Type de message (voir ci-dessous) |
| LENGTH    | Nombre d'octets du payload |
| PAYLOAD   | Données du message |
| CRC8      | Contrôle d'intégrité ; toute trame invalide est ignorée |

### Types de messages

| Code | Nom           | Sens          | Description |
|------|---------------|---------------|-------------|
| 0x01 | HEARTBEAT     | ↔             | Signal de présence |
| 0x02 | SENSOR_VALUE  | module → base | Valeur d'un capteur (canal + valeur) |
| 0x03 | MOTION_CMD    | module → base | Consigne de mouvement (vitesse, rotation) |
| 0x04 | ACTUATOR_CMD  | base → module | Commande d'un actionneur |
| 0x05 | ROBOT_STATE   | base → module | État du robot (angle, vitesse, batterie) |
| 0x06 | ERROR         | ↔             | Signalement d'erreur |

---

## Règles de sécurité côté base

- Toute consigne de mouvement est **bornée** (vitesse et rotation maximales).
- Un module qui n'envoie plus de heartbeat pendant un délai défini est considéré **déconnecté** : ses consignes sont annulées et le robot s'arrête proprement.
- Les trames invalides (CRC faux, ID inconnu, longueur incohérente) sont **ignorées**.
- Le traitement des modules s'exécute dans un thread de priorité inférieure à CONTROL et SAFETY.

---

## Librairie Arduino LeGuily-Module

La librairie masque entièrement le protocole. L'étudiant manipule uniquement des fonctions simples.

### Structure

```text
LeGuilyModule/
├── library.properties
├── src/
│   ├── LeGuilyModule.h
│   └── LeGuilyModule.cpp
└── examples/
    ├── BasicSensor/
    └── BasicActuator/
```

### API

```cpp
void begin(uint8_t moduleId);                                  // initialisation
void sendValue(uint8_t channel, float value);                  // envoi d'une donnée capteur
void sendMotion(float speed, float rotation);                  // consigne de mouvement
void onCommand(void (*callback)(uint8_t cmd, float value));    // réception d'une commande
void update();                                                 // à appeler dans loop()
```

### Exemple

```cpp
#include <LeGuilyModule.h>

LeGuilyModule robot;

void setup() {
  robot.begin(0x21);
}

void loop() {
  robot.sendValue(0, analogRead(A0));
  robot.update();
}
```

### Installation

Arduino IDE → **Croquis → Inclure une bibliothèque → Ajouter la bibliothèque .ZIP**, puis sélectionner l'archive de la librairie. Les exemples sont ensuite disponibles dans **Fichier → Exemples → LeGuilyModule**.

---

## Feuille de route

1. **v0.1** : protocole en UART, un module, librairie avec `begin()`, `sendValue()`, `onCommand()`, `update()`.
2. **v1** : passage en RS-485, gestion multi-modules et heartbeat.
3. **v2** (optionnel) : passage en CAN si les besoins le justifient.

# Principe général

Le **STM32WB55 associé à Zephyr RTOS** constitue le noyau temps réel du robot.

Les fonctions nécessaires au fonctionnement du robot restent directement gérées par ce noyau :

- acquisition de l'IMU ;
- acquisition des encodeurs ;
- estimation de l'état du robot ;
- asservissement ;
- commande des moteurs ;
- surveillance de la batterie ;
- gestion des sécurités.

Les fonctionnalités supplémentaires sont considérées comme des **modules optionnels**.

L'objectif est de pouvoir ajouter ou retirer un module sans modifier profondément le fonctionnement du robot de base.

Cette architecture permet ainsi de conserver un robot :

- modulaire ;
- évolutif ;
- maintenable ;
- testable ;
- indépendant des modules optionnels.
