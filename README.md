# Le-Guily

Robot auto-équilibré à deux roues, développé dans le cadre du projet **CESI A4 - SPI**.

L'architecture du robot est pensée pour être **modulaire et évolutive**. Le robot doit pouvoir fonctionner de manière autonome dans sa configuration minimale tout en permettant l'ajout ultérieur de capteurs, d'actionneurs ou de moyens de communication.

> Le détail du matériel (carte, alimentation, brochage, choix des composants) se trouve dans le [README hardware](HW/README.md). La liste des composants et leur coût sont dans la [BOM](Project_management/BOM_Le-Guily.xlsx).

---

## Projet

**CESI A4 - SPI**

Objectif : conception et réalisation d'un robot auto-équilibré à deux roues disposant d'une architecture modulaire permettant l'ajout futur de nouvelles fonctionnalités.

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

Le firmware principal est développé avec **Zephyr RTOS** sur le STM32WB55 (carte Zephyr : `weact_stm32wb55_core`).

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

### Threads Zephyr

Le logiciel est organisé autour de plusieurs tâches ayant des niveaux de priorité différents.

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
│   └── coupure matérielle des actionneurs (MOSFET)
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

### Principe de fonctionnement temps réel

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

L'alimentation des actionneurs passe par le MOSFET de coupure commandé par PB0 : en dernier recours, le thread SAFETY la coupe, quel que soit le comportement de l'ESP32.

### Pourquoi une passerelle ESP32

- **Carte proposée** : ESP32-DevKitC-32E (environ 10 €).
- **Une seule UART côté base** : le STM32WB55 n'en a qu'une de disponible.
- **3 UART sur l'ESP32** : une vers la base, une pour le débogage USB, une de réserve (LiDAR, Raspberry Pi…).
- **Beaucoup plus de mémoire et de puissance** qu'une Arduino Nano, qui est trop limitée pour gérer plusieurs options.
- **Wi-Fi et Bluetooth intégrés.**
- **Programmable avec l'IDE Arduino.**

Une éventuelle Raspberry Pi dialogue avec l'ESP32, et non directement avec la base.

Si une seule passerelle ne suffit plus, la liaison pourra évoluer vers un bus **RS-485**, sans modifier l'API de la librairie.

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

---

## Interface des modules d'extension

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

---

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

---

### Couche physique

| Liaison | Statut | Justification |
|---------|--------|---------------|
| **UART** (LPUART1) | **Retenue** | Liaison point à point vers la passerelle ESP32, qui porte toutes les options |
| RS-485 | Évolution possible | Si plusieurs passerelles deviennent nécessaires ; transceiver RS-485 par carte |
| CAN | Écartée | Le STM32WB55 n'a pas de périphérique CAN ; il faudrait un contrôleur externe |

L'objectif est que l'API de la librairie **LeGuily-Module** reste identique quelle que soit la couche physique.

---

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

---

### Règles de sécurité côté base

- Toute consigne de mouvement est **bornée** (vitesse et rotation maximales).
- Chaque module est traité selon sa **classe d'impact**, jamais selon son identité.
- Les autorisations d'action sont **limitées dans le temps** et peuvent être révoquées à tout moment.
- Un module qui n'envoie plus de heartbeat pendant un délai défini est considéré comme **déconnecté**.
- Les consignes provenant d'un module déconnecté sont annulées.
- La déconnexion ou la défaillance d'un module **n'arrête pas la boucle d'équilibrage**.
- La boucle d'équilibrage reste active tant que le robot est sous tension.
- Les trames invalides (CRC faux, ID inconnu, longueur incohérente) sont **ignorées**.
- Le traitement des modules s'exécute dans un thread de priorité inférieure à CONTROL et SAFETY.
- Le système d'extension ne doit jamais pouvoir bloquer CONTROL ou SAFETY.
- En dernier recours, SAFETY **coupe l'alimentation des actionneurs** (MOSFET).

---

## Librairie Arduino LeGuily-Module

La librairie masque le protocole de communication. Elle s'exécute sur la passerelle ESP32.

L'étudiant manipule uniquement des fonctions simples sans avoir à modifier le firmware principal du STM32.

### Structure

```text
LeGuilyModule/
├── library.properties
├── src/
│   ├── LeGuilyModule.h
│   └── LeGuilyModule.cpp
└── examples/
    ├── BasicSensor/
    ├── BasicActuator/
    └── MovingMass/
```

### API proposée

```cpp
void begin(uint8_t moduleId, uint8_t impactClass);             // initialisation + présentation à la base
void sendValue(uint8_t channel, float value);                  // envoi d'une donnée capteur
void sendMotion(float speed, float rotation);                  // consigne de mouvement
bool requestAction();                                          // demande (ou renouvelle) l'autorisation d'agir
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

---

## Architecture générale proposée

```text
                              LE-GUILY
                                 │
                    ┌────────────┴────────────┐
                    │                         │
                    ▼                         ▼
                 ÉNERGIE                 STM32WB55
           Batterie 3S + BMS            ZEPHYR RTOS
           Interrupteur                       │
                    ┌─────────────────────────┼─────────────────────┐
                    │                         │                     │
                    ▼                         ▼                     ▼
               ÉQUILIBRAGE                SAFETY              TELEMETRY
                    │                         │                     │
          ┌─────────┼─────────┐        MOSFET actionneurs          BLE
          │         │         │
          ▼         ▼         ▼
     ICM-42688-P  MOTEURS   ENCODEURS
                    │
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
              │         (via MOSFET)          │
              │               │               │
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

La branche `main` représente la version stable du projet.

- Aucun développement directement sur `main`.
- Chaque modification doit être réalisée sur une branche dédiée.
- Toute intégration dans `main` doit passer par une Pull Request.
- Toute Pull Request doit être relue et approuvée par le responsable du repository avant fusion.
- Les force-push sur `main` sont interdits.
