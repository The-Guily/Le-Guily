# Le-Guily

Robot auto-équilibré à deux roues, développé dans le cadre du projet **CESI A4 - SPI**.

L'architecture du robot est pensée pour être **modulaire et évolutive**. Le robot doit pouvoir fonctionner de manière autonome dans sa configuration minimale tout en permettant l'ajout ultérieur de capteurs, d'actionneurs ou de moyens de communication.

> Cette architecture est une proposition. Les choix matériels principaux sont détaillés et justifiés dans la [proposition de BOM](<HW/Proposition matériel HW/BOM_Le-Guily.xlsx>). Certains points restent à valider.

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
| Budget total | **150 €** |
| Fournisseurs | Mouser, RS Components, Amazon (vendeur français) ; AliExpress uniquement en cas fort, justifié dans la BOM |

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

### Architecture principale

```text
                          BATTERIE 3S Li-Ion
                       (10 V à 12,6 V, avec BMS)
                                  │
                             INTERRUPTEUR
                                  │
        ┌─────────────────────────┼───────────────────────────────┐
        │                         │                               │ alim. des
        │                         │                               │ actionneurs à définir
        ▼                         ▼                               ▼
 DRIVERS MOTEURS           RÉGULATEUR 3,3 V              MOSFET DE COUPURE
  2 × DRV8871              (+ pont diviseur                ▲             │
 (1 par moteur)              vers l'ADC)                   │             ▼
   │        │                     │                        │        ACTIONNEURS
   ▼        ▼                     │                        │        DES OPTIONS
MOTEUR G  MOTEUR D                │                        │    (tension à définir)
JGB37-520 JGB37-520               │                        │
                    ┌─────────────┴─────────────┐          │
                    │                           │          │
                    ▼                           ▼          │
            STM32WB55 (WeAct)           PASSERELLE ESP32   │
             + IMU, encodeurs                              │
                    │                                      │
                    └── GPIO PB0 (thread SAFETY) ──────────┘
```

Les interfaces I²C, timers, ADC, GPIO/PWM, etc. correspondent aux **interfaces internes de la carte principale**.

Elles sont utilisées pour les composants faisant partie intégrante du robot et sont distinctes du système d'extension destiné aux modules.

### Choix matériel

Le détail des besoins, des comparatifs et des justifications se trouve dans la [BOM](<HW/Proposition matériel HW/BOM_Le-Guily.xlsx>) (une feuille par composant).

| Fonction | Composant retenu | Pourquoi |
|----------|------------------|----------|
| Moteurs | **JGB37-520, 12 V, 530 tr/min (réduction 1:19)**, encodeur Hall 11 impulsions/tour, kit roue 65 mm | Couple nominal 2,2 kg·cm pour un besoin de 1,05 kg·cm ; 407 tr/min en charge pour un besoin de 250 tr/min, même batterie basse |
| Drivers moteurs | **DRV8871**, un module par moteur | 45 V max, 3,6 A en pointe, limitation de courant intégrée, logique 3,3 V, pilotage en anti-phase verrouillée |
| Microcontrôleur | **STM32WB55CGU6** sur carte **WeAct STM32WB55 Core Board** | BLE intégré, supportée par Zephyr (`weact_stm32wb55_core`), 30 GPIO pour 23 utilisées et 2 réservées, prix |
| IMU | **ICM-42688-P** (module GY-601N1) | Faible bruit, pilote Zephyr, remplace le MPU6050 qui n'est plus recommandé |
| Débogage | Sonde **ST-LINK** | Programmation de la pile BLE, débogage (la carte WeAct n'a pas de débogueur intégré) |
| Batterie | **3S Li-Ion** avec carte de protection (BMS) | Tension adaptée aux moteurs 12 V — référence à choisir |
| Coupure des actionneurs | **MOSFET** commandé par PB0, avec résistance de tirage vers la masse | Sécurité matérielle de dernier recours pilotée par le thread SAFETY — référence à choisir |
| Passerelle d'extension | **ESP32-DevKitC-32E** (environ 10 €) | 3 UART, Wi-Fi et Bluetooth intégrés, programmable avec l'IDE Arduino |
| Châssis / modèle 3D | À étudier | Possibilité d'utiliser ou d'adapter un modèle existant |

### Dimensionnement des moteurs

Hypothèses : robot de **2 kg**, roues de **65 mm**, rattrapage continu jusqu'à **15°** d'inclinaison, **20 %** de marge.

```text
Accélération nécessaire   a = g × tan(15°)            ≈ 2,6 m/s²
Force totale au sol       F = m × a                   ≈ 5,3 N
Couple par moteur         C = (F / 2) × rayon roue    ≈ 0,87 kg·cm
Avec 20 % de marge                                    ≈ 1,05 kg·cm   ← besoin couple
Vitesse pour 0,85 m/s     n = v × 60 / (π × D)        ≈ 250 tr/min   ← besoin vitesse
```

Le calcul complet (modifiable) se trouve en annexe de la feuille **Moteurs** de la BOM.

### Intégration : carte de base commune (proposition)

Les différents modules (carte MCU, drivers, IMU) seraient assemblés sur une **carte de base commune personnalisée**, qui apporterait :

- un **plan de masse commun**, pour limiter le bruit électrique des moteurs (ou une plaque fine de cuivre) ;
- le **pont diviseur** de mesure de la batterie ;
- l'**interrupteur** de coupure ;
- le **MOSFET de coupure** des actionneurs et sa résistance de tirage vers la masse ;
- d'éventuels **condensateurs de réservoir** au plus près des drivers ;
- les **connecteurs** pour la passerelle d'extension, le débogage (SWD) et les options.

> À valider : coût de fabrication du circuit imprimé dans le budget, et fournisseur accepté pour la fabrication.

---

### Interfaces internes

Le STM32WB55 constitue le contrôleur principal du robot.

> Le STM32WB55 **ne dispose pas de périphérique CAN**. Il possède **deux UART** (USART1 et LPUART1), dont une seule reste utilisable avec le brochage retenu.

```text
                           STM32WB55
                               │
   ┌──────────┬──────────┬─────┴─────┬──────────┬──────────┬──────────┐
   │          │          │           │          │          │          │
   ▼          ▼          ▼           ▼          ▼          ▼          ▼
  I²C       TIMERS      PWM         ADC       LPUART1     USB       GPIO
  IMU     encodeurs   moteurs    batterie    passerelle  console   MOSFET (PB0)
                                                                 interr. IMU (PB1)
```

#### Attribution des périphériques et des broches

| Fonction | Périphérique | Broches |
|----------|--------------|---------|
| Moteur gauche IN1 / IN2 | TIM16_CH1 / TIM16_CH1N | PA6 / PB6 |
| Moteur droit IN1 / IN2 | TIM17_CH1 / TIM17_CH1N | PA7 / PB7 |
| Encodeur gauche A / B | TIM1 (mode encodeur) | PA8 / PA9 |
| Encodeur droit A / B | TIM2 (mode encodeur) | PA0 / PA1 |
| IMU SCL / SDA | I2C1 | PB8 / PB9 |
| Interruption IMU | GPIO (EXTI1) | PB1 |
| Passerelle ESP32 TX / RX | LPUART1 | PA2 / PA3 |
| Mesure de la batterie | ADC1 (canal IN9) | PA4 |
| Coupure des actionneurs (MOSFET) | GPIO (sortie) | PB0 |
| LED d'état / bouton | GPIO (présents sur la carte) | PB2 / PE4 |
| Console de débogage | USB | PA11 / PA12 |
| Programmation / débogage | SWD | PA13 / PA14 |
| Quartz 32,768 kHz | LSE (sur la carte) | PC14 / PC15 |

**Broches réservées (ne pas utiliser) :**

| Broche | Raison |
|--------|--------|
| PB3 | SWO (trace de débogage via le connecteur SWD) |
| PH3 | BOOT0 : choix du mode de démarrage, géré par la carte WeAct. Ne rien y raccorder |

**23 broches utilisées et 2 réservées sur 30.** Broches libres pour les évolutions : PA5, PA10, PA15, PB4, PB5.

Le brochage a été validé dans **STM32CubeMX** (STM32WB55CGU6, boîtier UFQFPN48) : aucun conflit entre les fonctions. Le projet CubeMX et son rapport sont disponibles dans [`Le_Guily_brochage`](<HW/Proposition matériel HW/Le_Guily_brochage/>) ([rapport PDF](<HW/Proposition matériel HW/Le_Guily_brochage/Le_Guily_brochage.pdf>)).

**Coupure des actionneurs :** PB0 commande un MOSFET placé sur l'alimentation des actionneurs (tension à définir) des options (servos, bras…). En dernier recours, le thread SAFETY coupe cette alimentation, quel que soit le comportement de la passerelle. La passerelle ESP32 reste alimentée en amont du MOSFET pour garder la communication avec la base. Une résistance de tirage vers la masse (pull-down) garantit que les actionneurs restent coupés pendant le démarrage du STM32. Le choix du composant reste à faire (voir la BOM).

Les moteurs sont pilotés en **anti-phase verrouillée** : IN1 reçoit la voie PWM du timer et IN2 sa sortie complémentaire. Un rapport cyclique de 50 % correspond à l'arrêt, 100 % à la pleine puissance en avant et 0 % à la pleine puissance en arrière. Cette commande est symétrique dans les deux sens et n'utilise qu'une voie de timer par moteur.

Il faut distinguer :

- les **interfaces internes**, utilisées pour les composants essentiels du robot ;
- le **système d'extension**, utilisé pour connecter les modules optionnels.

Les modules optionnels ne sont pas directement ajoutés au firmware principal via I²C, SPI ou GPIO.

Toutes les extensions passent par la passerelle ESP32 et la librairie **LeGuily-Module**, et communiquent avec la base via un protocole documenté.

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