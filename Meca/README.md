# Meca – Mécanique du robot Le-Guily

Ce dossier regroupe toute la partie **mécanique** du robot : les modèles 3D des composants et du robot, les fichiers d'impression 3D et les éventuelles simulations (efforts, roulement…).

---

## Contraintes mécaniques

| Contrainte | Valeur |
|------------|--------|
| Masse maximale du robot | **2 kg**, options comprises |
| Roues | **65 mm** de diamètre |
| Moteurs | 2 × motoréducteur **JGB37-520** |
| Châssis | Impression 3D |

Le dimensionnement des moteurs est détaillé dans le [README hardware](../HW/README.md).

---

## Contenu actuel

Modèles 3D des composants achetés, dans [`3D/`](3D/) :

| Fichier | Composant |
|---------|-----------|
| `WeAct-STM32WB55CoreBoard_V10 3D.step` | Carte microcontrôleur WeAct STM32WB55 |
| `3190 DRV8871 Breakout.step` | Module driver moteur Adafruit DRV8871 (réf. 3190) |
| `IMU_LSM6DSOX_4438.step` | Module IMU Adafruit LSM6DSOX (réf. 4438). Modèle officiel, rangé sous la réf. 4502 chez Adafruit |
| [`PCB_le_guily.step`](../HW/Le_Guily_kicad/production/PCB_le_guily.step) | PCB complet avec ses modules, rangé dans `HW/` |
| `roue_65mm.step` | Roue de 65 mm |
| `moteur_JGB37-520_encodeur.step` | Motoréducteur JGB37-520 avec encodeur, réducteur de 22 mm (1:19). Modèle de PENNEL Patrice, [GrabCAD](https://grabcad.com/library/motor-jgb37-520-with-quadrature-encoder-1) |
| `support_moteur_37mm.step` | Support en L du moteur. Modèle de Hasanain Shuja, [GrabCAD](https://grabcad.com/library/37-mm-dc-geared-motor-mounting-bracket-1) |
| `moyeu_hex_6mm.step` | Moyeu hexagonal 12 mm pour axe de 6 mm. Modèle de Guilherme Canteiro, [GrabCAD](https://grabcad.com/library/brass-rc-wheel-hex-shaft-coupler-3-8mm-1) |
| `batterie_LiPo_3S_1000mAh.step` | Batterie Reely RE-7845957 : bloc de 75 × 31 × 22 mm, sans les câbles |
| `ESP32-S3_Freenove_camera.step` | ESP32-S3 Freenove avec caméra OV2640 et broches. Modèle de SKR Electronics Lab, [GrabCAD](https://grabcad.com/library/freenove-esp32-s3-wroom-cam-ov2640-camera-assembled-headers-no-headers-step-1) |
| `breadboard_400.step` | Breadboard 400 points. Modèle de STEAM BINH LONG, [GrabCAD](https://grabcad.com/library/breadboard-400-pin-1) |
| `ultrason_HC-SR04.step` | Capteur à ultrasons HC-SR04. Modèle de Nicola Stelian Stefan, [GrabCAD](https://grabcad.com/library/hc-sr04-ultrasonic-sensor-15) |

---

## Organisation du dossier

```text
Meca/
├── README.md
├── 3D/
│   ├── (modèles des composants achetés : cartes, moteur, roue…)
│   └── Robot/            pièces conçues pour le robot (châssis, caisse)
│                         et assemblage complet                    (à créer)
├── Impression_3D/        fichiers prêts à imprimer (.stl, .3mf)   (à créer)
├── Simulations/          simulations d'efforts, de roulement…     (à créer)
└── Plans/                mises en plan, cotes                     (à créer)
```

---

## Formats de fichiers

| Format | Utilisation |
|--------|-------------|
| `.step` | Format d'échange 3D : s'ouvre dans la plupart des logiciels de CAO (Fusion 360, SolidWorks, FreeCAD…). À fournir pour chaque pièce conçue |
| Fichier natif (`.f3d`, `.SLDPRT`…) | Fichier de travail du logiciel de CAO, pour pouvoir modifier la pièce |
| `.stl` / `.3mf` | Fichier pour l'impression 3D |
| `.pdf` | Mise en plan ou résultat de simulation, lisible directement sur GitHub |

---

## Règles du dossier

- **Noms de fichiers** : sans accents ni espaces dans les nouveaux fichiers, par exemple `chassis_v2.step`.
- **Une seule personne à la fois** sur un même fichier 3D : Git ne sait pas fusionner deux modifications d'un fichier de CAO. Prévenir l'équipe avant de commencer.
- **Branche de travail** : les modifications de ce dossier se font sur une branche `dev_meca_<tâche>` (voir la section « Git workflow » du [README principal](../README.md)).