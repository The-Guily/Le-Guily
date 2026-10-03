# Proposition de choix du matériel

Ce dossier regroupe la proposition de matériel pour la base du robot Le-Guily : le choix des composants, leur justification et la documentation associée.

Le détail des besoins, des comparatifs et des justifications se trouve dans la **[BOM](BOM_Le-Guily.xlsx)**, qui contient une feuille par composant : **Moteurs**, **MCU**, **Driver** et **IMU**.

> Cette proposition est dimensionnée pour un robot de **2 kg maximum, options comprises**, avec un budget total de **150 €**.

---

## Résumé des choix

| Fonction | Composant retenu | Fournisseur | Quantité |
|----------|------------------|-------------|----------|
| Moteurs | JGB37-520, 12 V, 530 tr/min (réduction 1:19), encodeur Hall, kit roue 65 mm + support + coupleur | AliExpress (cas fort) | 3 (2 + 1 de rechange) |
| Drivers moteurs | Module DRV8871 (GERUI), un par moteur | Amazon (vendeur français à vérifier) | 2 lots de 2 (2 + 2 de rechange) |
| Carte microcontrôleur | WeAct STM32WB55 Core Board (STM32WB55CGU6) | AliExpress (cas fort) | 2 (1 + 1 de rechange) |
| Sonde de programmation | ST-LINK (STLINK-V3MINIE), si l'école n'en prête pas | Mouser / RS | 1 |
| IMU | Module GY-601N1, **variante ICM-42688** | AliExpress (cas fort) | 2 (1 + 1 de rechange) |

### Pourquoi ces choix, en bref

- **Moteurs** : couple nominal de 2,2 kg·cm pour un besoin de 1,05 kg·cm, et 407 tr/min en charge pour un besoin de 250 tr/min, même batterie en fin de décharge.
- **Drivers** : 45 V max, 1,5 A en continu, 3,6 A en pointe, limitation de courant intégrée, entrées compatibles 3,3 V. Pilotage en anti-phase verrouillée (une voie PWM + sa sortie complémentaire par moteur).
- **Carte MCU** : même puce que la carte officielle ST (≈ 85 € TTC chez RS), BLE intégré, supportée par Zephyr (`weact_stm32wb55_core`), 30 GPIO pour 23 utilisées et deux réservé.
- **IMU** : environ 5 fois moins de bruit que le MPU6050, pilote Zephyr disponible, fonctionne en I²C avec broches d'interruption.

### Justification des achats AliExpress (cas forts)

| Composant | Équivalent chez Mouser / RS | Prix de l'équivalent |
|-----------|-----------------------------|----------------------|
| Moteurs JGB37-520 avec encodeur | Motoréducteurs avec encodeur de qualité équivalente | Plusieurs dizaines d'euros pièce |
| Carte WeAct STM32WB55 | P-NUCLEO-WB55 (ST) | ≈ 85 € TTC |
| Module ICM-42688-P | TDK QCIOT-ICM42688P / Mikroe 6DOF IMU 14 Click | 47,53 $ / ≈ 30 $ |

### Budget partiel

| Poste | Total estimé |
|-------|--------------|
| Moteurs (3 × 8,79 €) | 26,37 € + port |
| Carte MCU + sonde ST-LINK | ≈ 23 € |
| Drivers (2 lots) | 27,98 € |
| IMU (2 modules + port) | 14,68 € |
| **Total partiel** | **≈ 92 €** |

Reste à ajouter : (régulateur de tension 12V - 3V3 || pont diviseur) batterie 3S et BMS, interrupteur, MOSFET de coupure des actionneurs avec resistance de tirage vers la masse, passerelle ESP32-DevKitC-32E, connectique, châssis et éventuelle carte de base ou une fine plaque de cuivre.

---

## Architecture matérielle : carte de base commune (proposition)

Les différents modules (carte MCU, drivers, IMU) seraient assemblés sur une **carte de base commune personnalisée**, qui apporterait :

- un **plan de masse commun**, pour limiter le bruit électrique créé par les moteurs ;
- le **pont diviseur** de mesure de la tension batterie (vers l'entrée ADC PA4) ;
- L'**interrupteur** et le **MOSFET** de coupure de l'alimentation des actionneurs ;
- les **condensateurs de réservoir** au plus près des drivers ;
- les **connecteurs** pour la passerelle d'extension (ESP32), le débogage (SWD) et les options.

> À valider : coût de fabrication du circuit imprimé dans le budget, et fournisseur accepté pour la fabrication.

---

## Documentation des composants

### Datasheets (dossier [`datasheets/`](datasheets/))

| Fichier | Contenu |
|---------|---------|
| `drv8871.pdf` | Datasheet de la puce DRV8871 (Texas Instruments) : tensions, courants, table IN1/IN2, limitation de courant |
| `adafruit-drv8871-brushed-dc-motor-driver-breakout.pdf` | Guide de la carte Adafruit DRV8871 : référence de câblage pour le module driver |
