# HW – Électronique du robot Le-Guily

Ce dossier contient toute la partie électronique du robot : la carte porteuse, le brochage du microcontrôleur et la documentation des composants.

La liste complète des composants, leurs références et leur coût se trouvent dans la [BOM](../Project_management/BOM/BOM_Le-Guily.xlsx).

Le suivie de la commande du matériel est assuré par ce lien [Commande](https://commandes.cesi-tools.workers.dev/dashboard/commandes).

---

## Contenu du dossier

| Dossier | Contenu |
|---------|---------|
| [`Le_Guily_kicad/`](Le_Guily_kicad/) | Projet KiCad de la carte porteuse : schéma, PCB, fichiers de fabrication (`production/`), BOM interactive (`bom/ibom.html`) |
| [`Le_Guily_cube_mx/`](Le_Guily_cube_mx/) | Projet STM32CubeMX du brochage (`.ioc`) et son rapport ([PDF](Le_Guily_cube_mx/Le_Guily_brochage.pdf)) |
| [`datasheets/`](datasheets/) | Documentation technique des composants |

---

## Architecture principale

```text
                 BATTERIE LiPo 3S 11,1 V (12,6 V chargée)
                        câble XT60 → bornier J1
                                   │
                      F1 : FUSIBLE 6,3 A temporisé
                                   │
                            VCC_12V (12 V)
      ┌────────────────────────────┼───────────────────────────────┐
      │                            │                               │
      ▼                            ▼                               ▼
DRIVERS MOTEURS             U10 : BUCK AP63205              PONT DIVISEUR
2 × Adafruit DRV8871           12 V → 5 V                R24 100 kΩ / R25 27 kΩ
  (J6 / J8)                        │                               │
   │        │                      │                               ▼
   ▼        ▼                 VCC_5V (5 V)                   PA4 (ADC) du STM32
MOTEUR G  MOTEUR D                 │
  (J7)      (J9)                   ├──► Q2 ──► 5 V commuté (J5.1)
                                   │
                                   ▼
                            U12 : LDO AP7361C
                              5 V → 3,3 V
                                   │
                            VCC_3V3 (3,3 V)
     ┌──────────────┬──────────────┼──────────────┬──────────────┐
     │              │              │              │              │
     ▼              ▼              ▼              ▼              ▼
 STM32WB55     IMU LSM6DSOX    ENCODEURS      Q1 ──► 3,3 V     3,3 V permanent
(WeAct, J10)  (Adafruit, J2)   (J7 / J9)      commuté (J5.2)   passerelle (J5.3)

 PB0 ──► Q8 (2N7002) ──► grilles de Q1 et Q2 : coupure des extensions (thread SAFETY)
```

---

## Carte porteuse (PCB)

| Caractéristique | Valeur |
|-----------------|--------|
| Type | Carte porteuse : les modules du commerce s'y enfichent |
| Couches | 2 (F.Cu et B.Cu) |
| Dimensions | 96 × 59,4 mm |
| Plan de masse | Zone GND commune sur les deux faces |
| Fixation | 4 trous de 1,6 mm (vis M1,6) |
| Fabrication | JLCPCB (fichiers dans `Le_Guily_kicad/production/`) |

Modules enfichés sur la carte :

- carte **WeAct STM32WB55 Core Board** (J10) ;
- module IMU **Adafruit LSM6DSOX** (J2) ;
- deux modules **Adafruit DRV8871** (J6 et J8).

La **passerelle ESP32-DevKitC-32E n'est pas soudée sur la carte** : elle est reliée par le connecteur d'extension J5.

**Pas d'interrupteur** : le robot s'allume en branchant la batterie et s'éteint en la débranchant.

### Organisation du schéma KiCad

```text
Le_Guily.kicad_sch              batterie, fusible, coupure des extensions
├── controle
│   ├── weact stm32wb55gcu6     (mcu.kicad_sch)
│   ├── adc                     pont diviseur de mesure batterie
│   ├── drv8871                 drivers et connecteurs moteurs
│   └── Adafruit 4438           module IMU LSM6DSOX
├── extension                   connecteur J5
│   └── ESP32-DevKitC-32E       (esp32.kicad_sch)
└── Alimentation                régulateurs 5 V et 3,3 V
```

Les feuilles `mcu`, `drv8871`, `Adafruit 4438` et `esp32` décrivent le **contenu interne des modules achetés** : leurs composants ne sont pas soudés sur le PCB, elles servent uniquement de documentation.

---

## Alimentation

| Rail | Source | Composant | Alimente |
|------|--------|-----------|----------|
| **VCC_12V** | Batterie, après le fusible F1 | — | Drivers DRV8871 (J6, J8), régulateur U10, pont diviseur |
| **VCC_5V** | Régulateur à découpage | **U10 AP63205WU** + bobine L5 4,7 µH | Régulateur U12, MOSFET Q2 (5 V des extensions) |
| **VCC_3V3** | Régulateur linéaire (LDO) | **U12 AP7361C-33ER** | WeAct (J10), IMU (J2), encodeurs (J7, J9), passerelle ESP32 (J5.3), MOSFET Q1 (3,3 V des extensions) |

Condensateurs :

- entrée du buck : C40 (10 µF / 25 V) et C47 (220 µF / 25 V, électrolytique) ;
- sortie du buck : C43 et C44 (22 µF) ;
- entrée et sortie du LDO : C45 et C46 (10 µF).

La carte WeAct est alimentée par ses broches 3,3 V. Ses broches 5 V ne sont pas reliées.

### Coupure des alimentations des extensions

Les alimentations 5 V et 3,3 V des extensions passent chacune par un **MOSFET canal P** (Q1 pour le 3,3 V, Q2 pour le 5 V), commandés ensemble par **PB0** à travers un **MOSFET canal N** (Q8, 2N7002) :

- **PB0 à 1** : Q8 conduit, les grilles de Q1 et Q2 passent à la masse, les extensions sont alimentées ;
- **PB0 à 0** : Q8 est bloqué, R1 (100 kΩ) ramène les grilles au 5 V, les extensions sont coupées.

R37 (100 kΩ, vers la masse) maintient Q8 bloqué tant que le STM32 n'a pas démarré : **les extensions restent coupées pendant le démarrage**. R38 (1 kΩ) est en série sur la grille de Q8.

En dernier recours, le thread SAFETY coupe ces alimentations, quel que soit le comportement de la passerelle. La passerelle ESP32 est alimentée par le 3,3 V **permanent** (J5.3) pour garder la communication avec la base.

### Mesure de la batterie

Le pont diviseur R24 (100 kΩ) / R25 (27 kΩ), filtré par C30 (100 nF), est relié à **PA4** (ADC1, canal IN9) :

```text
V_adc = V_batterie × 27 / (100 + 27) ≈ 0,213 × V_batterie

Batterie chargée 12,6 V  →  V_adc ≈ 2,68 V
Pleine échelle de l'ADC 3,3 V  ↔  V_batterie ≈ 15,5 V
```

---

## Connecteurs

| Repère | Rôle |
|--------|------|
| J1 | Bornier à vis 2 points : arrivée batterie (câble XT60) |
| J2 | Module IMU Adafruit LSM6DSOX |
| J5 | Connecteur d'extension, vers la passerelle ESP32 |
| J6, J8 | Modules Adafruit DRV8871 (moteur gauche, moteur droit) |
| J7, J9 | Moteur + encodeur (gauche, droit) |
| J10 | Carte WeAct STM32WB55 |

**J1 – batterie**

| Broche | Signal |
|--------|--------|
| 1 | GND |
| 2 | + batterie (vers le fusible F1) |

**J5 – connecteur d'extension**

| Broche | Signal |
|--------|--------|
| 1 | 5 V commuté (Q2) |
| 2 | 3,3 V commuté (Q1) |
| 3 | 3,3 V permanent (alimentation de la passerelle) |
| 4 | GND |
| 5 | TX de la passerelle (ESP32 IO17) → PA3 (LPUART1_RX), via R2 1 kΩ |
| 6 | RX de la passerelle (ESP32 IO16) ← PA2 (LPUART1_TX), via R3 1 kΩ |

**J7 / J9 – moteur et encodeur**

| Broche | Signal |
|--------|--------|
| 1 | 3,3 V (alimentation de l'encodeur) |
| 2 | GND |
| 3 | Sortie OUT1 du driver |
| 4 | Sortie OUT2 du driver |
| 5 | Encodeur voie A (TIM1_CH1 / TIM2_CH1) |
| 6 | Encodeur voie B (TIM1_CH2 / TIM2_CH2) |

---

## Choix matériel

Le détail des références, fournisseurs et prix se trouve dans la [BOM](../Project_management/BOM/BOM_Le-Guily.xlsx).

| Fonction | Composant retenu | Fournisseur | Remarque |
|----------|------------------|-------------|----------|
| Moteurs | **JGB37-520, 12 V, 530 tr/min (réduction 1:19)**, encodeur Hall 11 impulsions/tour, kit roue 65 mm | AliExpress | Couple nominal 2,2 kg·cm pour un besoin de 1,05 kg·cm ; 407 tr/min en charge pour un besoin de 250 tr/min |
| Drivers moteurs | **Adafruit DRV8871** (×2, un par moteur) | Mouser | Pilotage en anti-phase verrouillée |
| Microcontrôleur | **STM32WB55CGU6** sur carte **WeAct STM32WB55 Core Board** | AliExpress | BLE intégré, supportée par Zephyr (`weact_stm32wb55_core`) |
| IMU | **Adafruit LSM6DSOX** (réf. 4438) | Mouser | Reliée en SPI |
| Débogage | Sonde **ST-LINK** | — | Programmation de la pile BLE et débogage (la carte WeAct n'a pas de débogueur intégré) |
| Batterie | **LiPo 3S 11,1 V, 1800 mAh, 25C**, prise XT60 (Reely RE-7851456) | Conrad | Raccordée au bornier J1 par un câble XT60 |
| Protection | **Fusible TR5 6,3 A temporisé** + porte-fusible Littelfuse 560 | Mouser | Remplace l'interrupteur |
| Régulateur 5 V | **AP63205WU** (à découpage) | Mouser | 12 V → 5 V |
| Régulateur 3,3 V | **AP7361C-33ER** (linéaire) | Mouser | 5 V → 3,3 V |
| Coupure des extensions | MOSFET canal P **Q1, Q2** + MOSFET canal N **2N7002 (Q8)** | Mouser | Coupe le 5 V et le 3,3 V des extensions, commandés par PB0 |
| Passerelle d'extension | **ESP32-DevKitC-32E** | Conrad | Reliée par le connecteur J5 |
| Circuit imprimé | Carte porteuse 2 couches | JLCPCB | — |
| Châssis | Impression 3D | — | Voir le dossier [`Meca/`](../Meca/) |

### Dimensionnement des moteurs

Hypothèses : robot de **2 kg**, roues de **65 mm**, rattrapage continu jusqu'à **15°** d'inclinaison, **20 %** de marge.

```text
Accélération nécessaire   a = g × tan(15°)            ≈ 2,6 m/s²
Force totale au sol       F = m × a                   ≈ 5,3 N
Couple par moteur         C = (F / 2) × rayon roue    ≈ 0,87 kg·cm
Avec 20 % de marge                                    ≈ 1,05 kg·cm   ← besoin couple
Vitesse pour 0,85 m/s     n = v × 60 / (π × D)        ≈ 250 tr/min   ← besoin vitesse
```

---

## Interfaces internes

Le STM32WB55 constitue le contrôleur principal du robot.

> Le STM32WB55 **ne dispose pas de périphérique CAN**. Il possède **deux UART** (USART1 et LPUART1), dont une seule reste utilisable avec le brochage retenu.

```text
                              STM32WB55
                                  │
   ┌──────────┬──────────┬────────┴──┬──────────┬──────────┬──────────┐
   │          │          │           │          │          │          │
   ▼          ▼          ▼           ▼          ▼          ▼          ▼
  SPI1      TIMERS      PWM         ADC       LPUART1     USB       GPIO
  IMU     encodeurs   moteurs    batterie    passerelle  console   coupure ext. (PB0)
                                                                   interr. IMU (PB1)
```

### Attribution des périphériques et des broches

| Fonction | Périphérique | Broches |
|----------|--------------|---------|
| Moteur gauche IN1 / IN2 | TIM16_CH1 / TIM16_CH1N | PA6 / PB6 |
| Moteur droit IN1 / IN2 | TIM17_CH1 / TIM17_CH1N | PA7 / PB7 |
| Encodeur gauche A / B | TIM1 (mode encodeur) | PA8 / PA9 |
| Encodeur droit A / B | TIM2 (mode encodeur) | PA0 / PA1 |
| IMU SCK / MISO / MOSI | SPI1 | PA5 / PB4 / PB5 |
| IMU CS | GPIO (sortie), tirage 10 kΩ vers le 3,3 V (R14) | PA15 |
| Interruption IMU (INT1) | GPIO (EXTI1) | PB1 |
| Passerelle ESP32 TX / RX | LPUART1 | PA2 / PA3 |
| Mesure de la batterie | ADC1 (canal IN9) | PA4 |
| Coupure des extensions | GPIO (sortie) | PB0 |
| LED de mise sous tension / bouton BOOT | GPIO (présents sur la carte WeAct) | PE4 / PH3 |
| Console de débogage | USB | PA11 / PA12 |
| Programmation / débogage | SWD | PA13 / PA14 |
| Quartz 32,768 kHz | LSE (sur la carte WeAct) | PC14 / PC15 |

**Broches réservées (ne pas utiliser) :**

| Broche | Raison |
|--------|--------|
| PB3 | SWO (trace de débogage via le connecteur SWD) |
| PH3 | BOOT0 : choix du mode de démarrage, géré par la carte WeAct. Ne rien y raccorder |

**25 broches utilisées et 2 réservées sur 30.** Broches libres pour les évolutions : **PA10, PB8, PB9**.

Le brochage a été validé dans **STM32CubeMX** (STM32WB55CGU6, boîtier UFQFPN48) : aucun conflit entre les fonctions. Voir le projet [`Le_Guily_cube_mx`](Le_Guily_cube_mx/) et son [rapport PDF](Le_Guily_cube_mx/Le_Guily_brochage.pdf).

### Pilotage des moteurs

Les moteurs sont pilotés en **anti-phase verrouillée** : IN1 reçoit la voie PWM du timer et IN2 sa sortie complémentaire. Un rapport cyclique de 50 % correspond à l'arrêt, 100 % à la pleine puissance en avant et 0 % à la pleine puissance en arrière. Cette commande est symétrique dans les deux sens et n'utilise qu'une voie de timer par moteur.

### Interfaces internes et système d'extension

Il faut distinguer :

- les **interfaces internes**, utilisées pour les composants essentiels du robot ;
- le **système d'extension**, utilisé pour connecter les modules optionnels.

Les modules optionnels ne sont pas directement ajoutés au firmware principal via I²C, SPI ou GPIO.

Toutes les extensions passent par la passerelle ESP32 et la librairie **LeGuily-Module**, et communiquent avec la base via un protocole documenté.