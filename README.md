# Le-Guily

Robot auto-équilibré à deux roues, développé dans le cadre du projet **CESI A4 - SPI**.

L'architecture du robot est pensée pour être **modulaire et évolutive**. Le robot doit pouvoir fonctionner de manière autonome dans sa configuration minimale tout en permettant l'ajout ultérieur de capteurs, d'actionneurs ou de moyens de communication.

> Cette architecture est une proposition. Certains choix matériels et techniques restent à étudier et à valider.

---

## Projet

**CESI A4 - SPI**

Objectif : conception et réalisation d'un robot auto-équilibré à deux roues disposant d'une architecture modulaire permettant l'ajout futur de nouvelles fonctionnalités.

Le système est séparé en deux parties :

- **Fonctions essentielles** : équilibre, moteurs, IMU, encodeurs, sécurité et BLE.
- **Fonctions optionnelles** : capteurs supplémentaires, actionneurs, moyens de communication supplémentaires, unités de calcul, LiDAR, bras robotique, etc.

Le fonctionnement du robot ne doit pas dépendre des modules optionnels.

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

Les fonctionnalités supplémentaires sont considérées comme des **modules optionnels** et passent par le **système d'extension**.

L'objectif est de pouvoir ajouter ou retirer un module sans modifier profondément le fonctionnement du robot de base.

Une défaillance du système d'extension ne doit pas arrêter le robot. La boucle d'équilibrage reste active tant que le robot est sous tension.

Cette architecture permet ainsi de conserver un robot :

- modulaire ;
- évolutif ;
- maintenable ;
- testable ;
- indépendant des modules optionnels.

---

## Proposition d'architecture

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

### Architecture principale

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
                 │   à choisir         gauche/droit       monitoring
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

Les interfaces I²C, SPI, timers, ADC, GPIO/PWM, etc. correspondent aux **interfaces internes de la carte principale**.

Elles sont utilisées pour les composants faisant partie intégrante du robot et sont distinctes du système d'extension destiné aux modules.

### Proposition de choix matériel

```text
Moteurs :
<img width="1335" height="681" alt="image" src="https://github.com/user-attachments/assets/81507e0a-366b-4036-9a5d-a83b7e20ba1c" />

2 × JGA25-370
│
├── Alimentation : 12 V
├── Vitesse cible : ~100-150 RPM
├── Réducteur métallique
└── Encodeur quadrature intégré


IMU (gyroscope / accéléromètre) :

À choisir.

Le MPU6050 est une possibilité, mais une autre IMU
pourra être étudiée, notamment une solution IMC.


Driver moteur :

Double pont en H acceptant le PWM.

À choisir.


Batterie :

À choisir.


Système d'alimentation :

À choisir ou éventuellement prendre une batterie
avec un système de gestion intégré.

L'alimentation logique et l'alimentation de puissance
ne seront probablement pas identiques.


Connectique du système d'extension :

À choisir.


Roues :

À définir.


Châssis / modèle 3D :

À étudier, notamment la possibilité d'utiliser
ou d'adapter un modèle existant.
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

### Interfaces internes

Le STM32WB55 constitue le contrôleur principal du robot.

Plusieurs interfaces matérielles sont disponibles :

```text
                           STM32WB55
                               │
       ┌──────────┬────────────┼────────────┬──────────┐
       │          │            │            │          │
       ▼          ▼            ▼            ▼          ▼
      I²C        SPI          UART         CAN      GPIO/PWM
```

Ces interfaces sont utilisées pour les fonctions internes du robot.

Il faut distinguer :

- les **interfaces internes**, utilisées pour les composants essentiels du robot ;
- le **système d'extension**, utilisé pour connecter les modules optionnels.

Les modules optionnels ne sont pas directement ajoutés au firmware principal via I²C, SPI ou GPIO.

Toutes les extensions passent par la librairie **LeGuily-Module** et communiquent avec la base via un protocole documenté.

---

## Architecture Software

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

Le BLE fait partie intégrante du système de base. Il n'est donc pas considéré comme un module d'extension.

---

### Threads Zephyr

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
│   └── gestion des sécurités
│
├── MODULE MANAGER                      priorité MOYENNE
│   │
│   ├── système d'extension
│   ├── décodage des trames
│   └── modules optionnels
│
└── TELEMETRY                           priorité BASSE
    │
    ├── BLE
    ├── commandes smartphone
    ├── télémétrie
    └── logging / debug / mesures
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

```text
                         LE-GUILY
                            │
                  SYSTÈME D'EXTENSION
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

## Interface des modules d'extension

### Principe

Le robot est séparé en deux parties :

- **La base** : STM32WB55 + Zephyr RTOS, développée en C. Elle gère l'équilibre, les moteurs, les capteurs essentiels, la sécurité, le BLE et la télémétrie.
- **Les modules** : capteurs, actionneurs, communications ou unités de calcul supplémentaires, développés indépendamment grâce à la librairie **LeGuily-Module**.

Toutes les extensions passent par la librairie Arduino **LeGuily-Module**.

Les modules communiquent avec la base uniquement via un **protocole série documenté**.

```text
┌──────────────────────────────┐              ┌──────────────────────────┐
│        BASE LE-GUILY         │              │     MODULE ARDUINO       │
│     STM32 + ZEPHYR (C)       │              │  (Nano, ESP32, etc.)     │
│                              │              │                          │
│  CONTROL / SAFETY            │              │  Sketch étudiant         │
│        ▲                     │              │        │                 │
│        │ validation          │   liaison    │        ▼                 │
│  MODULE MANAGER  ◄───────────┼─────────────►┼─ Librairie LeGuily-Module│
│  (décodage des trames)       │   série      │  (encodage des trames)   │
└──────────────────────────────┘              └──────────────────────────┘
```

**Règle fondamentale : le module demande, la base décide.**

La base vérifie, borne ou refuse chaque commande reçue.

Un module défaillant, déconnecté ou mal programmé ne doit jamais compromettre l'équilibre du robot.

---

### Communication

#### Sens des échanges

```text
MODULE ──► BASE
│
├── données capteur (distance, température, etc.)
├── commandes de mouvement
│   (module "cerveau" : suivi de ligne, évitement…)
└── heartbeat (le module signale qu'il est vivant)

BASE ──► MODULE
│
├── commandes actionneur
│   (ouvrir la pince, orienter la tourelle…)
├── état du robot (angle, vitesse, batterie)
└── heartbeat
```

---

### Couche physique à étudier

Plusieurs solutions sont envisagées pour assurer la communication entre la base et les modules.

| Liaison | Principe | Nombre de modules | Matériel supplémentaire |
|---------|----------|-------------------|-------------------------|
| UART | Liaison série point à point | généralement 1 par liaison | aucun ou faible |
| RS-485 | Liaison série différentielle permettant un bus | plusieurs | transceiver RS-485 par carte |
| CAN | Bus différentiel | plusieurs | contrôleur / transceiver selon le matériel |

Les solutions **UART, RS-485 et CAN sont des possibilités à étudier**.

Le choix devra notamment prendre en compte :

- le nombre de modules souhaité ;
- la simplicité d'utilisation ;
- la robustesse de la communication ;
- le coût ;
- le matériel nécessaire ;
- la complexité d'intégration ;
- les besoins futurs du robot.

L'objectif est que l'API de la librairie **LeGuily-Module** reste identique ou aussi indépendante que possible de la couche physique retenue.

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

---

### Règles de sécurité côté base

- Toute consigne de mouvement est **bornée** (vitesse et rotation maximales).
- Un module qui n'envoie plus de heartbeat pendant un délai défini est considéré comme **déconnecté**.
- Les consignes provenant d'un module déconnecté sont annulées.
- La déconnexion ou la défaillance d'un module **n'arrête pas la boucle d'équilibrage**.
- La boucle d'équilibrage reste active tant que le robot est sous tension.
- Les trames invalides (CRC faux, ID inconnu, longueur incohérente) sont **ignorées**.
- Le traitement des modules s'exécute dans un thread de priorité inférieure à CONTROL et SAFETY.
- Le système d'extension ne doit jamais pouvoir bloquer CONTROL ou SAFETY.

---

## Librairie Arduino LeGuily-Module

La librairie masque le protocole de communication.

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
    └── BasicActuator/
```

### API proposée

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
                                         ZEPHYR RTOS
                                              │
                    ┌─────────────────────────┼─────────────────────┐
                    │                         │                     │
                    ▼                         ▼                     ▼
               ÉQUILIBRAGE                SAFETY              TELEMETRY
                    │                                             │
          ┌─────────┼─────────┐                                  BLE
          │         │         │
          ▼         ▼         ▼
         IMU     MOTEURS   ENCODEURS
                    │
               ┌────┴────┐
               │         │
               ▼         ▼
           MOTEUR G   MOTEUR D
               │         │
               ▼         ▼
             ROUE G    ROUE D

                              │
                              ▼
                    SYSTÈME D'EXTENSION
                              │
                   protocole série documenté
                              │
                 UART / RS-485 / CAN
                       à étudier
                              │
              ┌───────────────┼───────────────┐
              │               │               │
              ▼               ▼               ▼
           CAPTEURS       ACTIONNEURS     COMMUNICATION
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

## Feuille de route

1. Définir et tester le protocole de communication.
2. Étudier et comparer **UART, RS-485 et CAN**.
3. Choisir la couche physique adaptée au système d'extension.
4. Développer une première version de la librairie **LeGuily-Module** avec :
   - `begin()` ;
   - `sendValue()` ;
   - `onCommand()` ;
   - `update()`.
5. Tester la communication avec un premier module.
6. Ajouter la gestion du heartbeat et des erreurs.
7. Tester plusieurs types de modules.
8. Vérifier qu'une défaillance du système d'extension n'affecte jamais la boucle d'équilibrage.

---

## Git workflow

La branche `main` représente la version stable du projet.

- Aucun développement directement sur `main`.
- Chaque modification doit être réalisée sur une branche dédiée.
- Toute intégration dans `main` doit passer par une Pull Request.
- Toute Pull Request doit être relue et approuvée par le responsable du repository avant fusion.
- Les force-push sur `main` sont interdits.
