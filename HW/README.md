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
- **Carte MCU** : même puce que la carte officielle ST (≈ 85 € TTC chez RS), BLE intégré, supportée par Zephyr (`weact_stm32wb55_core`), 30 GPIO pour 23 utilisées.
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

Reste à ajouter : batterie 3S et BMS, fusible, interrupteur, MOSFET de coupure des actionneurs, passerelle ESP32, connectique, châssis et éventuelle carte de base.

---

## Architecture matérielle : carte de base commune (proposition)

Les différents modules (carte MCU, drivers, IMU) seraient assemblés sur une **carte de base commune personnalisée**, qui apporterait :

- un **plan de masse commun**, pour limiter le bruit électrique créé par les moteurs ;
- le **pont diviseur** de mesure de la tension batterie (vers l'entrée ADC PA4) ;
- le **fusible**, l'**interrupteur** et le **MOSFET** de coupure de l'alimentation des actionneurs ;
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
| `ds-000347-icm-42688-p-v1.6.pdf` | Datasheet de l'IMU ICM-42688-P (TDK InvenSense) : caractéristiques, brochage, registres |
| `DS_stm32wb55cg.pdf` | Datasheet du STM32WB55 : boîtiers, broches, fonctions alternatives, caractéristiques électriques |
| `rm0434-...pdf` | Manuel de référence du STM32WB55 (RM0434) : fonctionnement détaillé de chaque périphérique |
| `dm00642959-...pdf` | Procédure de mise en route des STM32WB, dont l'installation de la pile radio BLE |

### Composants sans datasheet officielle

Les modules génériques n'ont pas de datasheet. Les documents de référence sont :

- **Moteurs JGB37-520** : les tableaux du vendeur (tableau 12 V, plan coté, câblage de l'encodeur), sur [l'annonce AliExpress](https://fr.aliexpress.com/item/1005008751862092.html). Les valeurs retenues sont reportées dans la feuille **Moteurs** de la BOM. Elles seront complétées par des mesures à réception.
- **Carte WeAct STM32WB55** :
  - schéma et documentation : [dépôt GitHub WeAct](https://github.com/WeActStudio/WeActStudio.STM32WB55CoreBoard/) ;
  - support Zephyr (quartz, LED PB2, bouton PE4, brochage par défaut, programmation) : [documentation Zephyr](https://docs.zephyrproject.org/latest/boards/weact/stm32wb55_core/doc/index.html).
- **Module IMU GY-601N1** : [annonce AliExpress](https://fr.aliexpress.com/item/1005009439043165.html). ⚠️ Sélectionner la variante **601N1-ICM42688**. Pas de schéma publié : il peut être demandé au vendeur, ou reconstitué à réception (au multimètre).
- **Module driver DRV8871 (GERUI)** : annonce Amazon (lot de 2). Pas de schéma publié. Plan B si le vendeur n'est pas français : [Adafruit DRV8871 (réf. 3190) chez Mouser](https://www.mouser.com/ProductDetail/Adafruit/3190?qs=A50fv7uxK7Wjvjs4NIsDTQ%3D%3D).

### Modèle 3D du moteur

`jgb37-520-1.snapshot.4.zip` contient un modèle 3D (CAO SolidWorks et STEP) du moteur JGB37-520, issu de [GrabCAD](https://grabcad.com/library/jgb37-520-1), utile pour la conception du châssis.

> Le fichier `Description.txt` de l'archive cite les caractéristiques d'une **autre version** du moteur (24 V, 7 tr/min). Les caractéristiques de **notre** version sont dans la feuille **Moteurs** de la BOM.

---

## Points à valider avant commande

1. **Vendeur Amazon du module driver** : vérifier qu'il s'agit d'une entreprise française (sinon, plan B Adafruit chez Mouser).
2. **Brochage** : valider dans STM32CubeMX (puce STM32WB55CGU6) que toutes les broches prévues existent et sont sans conflit. Le brochage est détaillé dans la feuille **MCU** de la BOM.
3. **Carte WeAct** : vérifier sur son schéma qu'aucune broche prévue n'est déjà utilisée par un composant de la carte (autres que la LED PB2 et le bouton PE4).
4. **Sonde ST-LINK** : demander si l'école en prête une ; sinon, prévoir un adaptateur STDC14 (pas 1,27 mm) vers le connecteur SWD 2,54 mm de la carte.
5. **Prix et frais de port** : relever les prix actuels des annonces AliExpress.

## Vérifications à réception

1. **Moteurs** : mesurer la vitesse et le courant à vide sous 12 V, puis le courant de blocage (axe bloqué une seconde maximum). Peser le moteur avec sa roue.
2. **Drivers** : lire le code de la résistance de limitation de courant près de la puce (seuil ≈ 64 ÷ valeur en kΩ, par exemple « 303 » = 30 kΩ ≈ 2,1 A).
3. **IMU** : repérer le régulateur de tension et les résistances de tirage I²C, puis lire l'identifiant de la puce (registre WHO_AM_I).
4. **Premier test sur banc** : un module driver + un moteur, alimentés par une alimentation de laboratoire limitée en courant, avant tout montage sur le robot.
