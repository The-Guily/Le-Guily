# Le-Guily

Robot auto-équilibré à deux roues.

## Git workflow

La branche `main` représente la version stable du projet.

- Aucun développement directement sur `main`.
- Chaque modification doit être réalisée sur une branche dédiée.
- Toute intégration dans `main` doit passer par une Pull Request.
- Toute Pull Request doit être relue et approuvée par le responsable du repository avant fusion.
- Les force-push sur `main` sont interdits.

## Projet

CESI A4 - SPI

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
                    BUS D'EXTENSION
                            │
           ┌────────────────┼────────────────┐
           │                │                │
           ▼                ▼                ▼
        CAPTEURS        ACTIONNEURS     COMMUNICATION
           │                │                │
       LiDAR / ToF      Bras / Servo      Wi-Fi / LoRa
       GPS / etc.       Tourelle / etc.    etc.
```

## Architecture HW

```text
                           BATTERIE
                           Li-Ion/Po
                              │
                 ┌────────────┴────────────┐
                 │                         │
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

Proposition choix moteur : 

|–– 2 × JGA25-370
├── 12 V
├── ~100-150 RPM
├── réducteur métallique
└── encodeur quadrature intégré

# Architecture HW avec modularité comme demandé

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


Avec différents ports : 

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


## Architecture SW


                    APPLICATION LE-GUILY
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
        ▼                  ▼                  ▼
     CONTROL            SAFETY          MODULE MANAGER
        │                  │                  │
        │                  │                  │
     PID/LQR          protections         extensions
        │                                     │
        └──────────────────┬──────────────────┘
                           │
                           ▼
                       SERVICES
                           │
        ┌──────────────────┼──────────────────┐
        │                  │                  │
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
     │         │           │           │           │
     └─────────┴───────────┼───────────┴───────────┘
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

# Threads Zephyr 

ZEPHYR
│
├── CONTROL THREAD                     priorité TRÈS HAUTE
│   │
│   ├── périodique ~200-500 Hz
│   ├── lecture IMU
│   ├── lecture encodeurs
│   ├── estimation état
│   ├── PID/LQR
│   └── commande moteurs
│
├── SAFETY                              priorité HAUTE
│   │
│   ├── angle maximum
│   ├── batterie
│   ├── watchdog
│   ├── erreurs capteurs
│   └── emergency stop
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



Règle : 

          CONTROL LOOP
              500 Hz
                │
                ▼
        ÉQUILIBRE DU ROBOT
                │
                │
       NE DÉPEND JAMAIS DE
                │
    ┌───────────┼───────────┐
    ▼           ▼           ▼
   BLE         Wi-Fi       Bras



## Architecture des modules 

                            LE-GUILY
                            │
                     EXTENSION BUS
                            │
        ┌───────────────────┼───────────────────┐
        │                   │                   │
        ▼                   ▼                   ▼
    MOBILITÉ            CAPTEURS          COMMUNICATION
        │                   │                   │
        ├─ Bras              ├─ LiDAR            ├─ Wi-Fi
        ├─ Pince             ├─ ToF              ├─ LoRa
        ├─ Tourelle          ├─ Ultrasons        ├─ GNSS
        └─ Servo             ├─ Température      └─ autre radio
                            ├─ Humidité
                            └─ Gaz


Proposition de modules : 

OPTIONS
│
├── ACTIONNEURS
│   ├── Bras robotique
│   ├── Pince
│   ├── Tourelle
│   ├── Servo
│   └── mécanisme de transport
│
├── PERCEPTION
│   ├── LiDAR
│   ├── capteurs ToF
│   ├── ultrasons
│   ├── caméra
│   └── microphone
│
├── NAVIGATION
│   ├── GNSS
│   ├── magnétomètre
│   ├── odométrie
│   └── balises
│
├── COMMUNICATION
│   ├── BLE                  ← intégré
│   ├── Wi-Fi                ← module
│   ├── LoRa                 ← module
│   └── autre radio
│
├── INTERFACE
│   ├── écran OLED
│   ├── LEDs RGB
│   ├── buzzer
│   └── boutons
│
├── ENVIRONNEMENT
│   ├── température
│   ├── humidité
│   ├── pression
│   ├── CO₂
│   └── qualité air
│
├── ÉNERGIE
│   ├── batterie secondaire
│   ├── monitoring énergétique
│   └── station de recharge
│
└── COMPUTE
    └── Raspberry Pi
        ├── Linux
        ├── ROS 2
        ├── caméra
        ├── vision
        └── IA








        

