# Nomenclature mécanique V2

![Vue éclatée repérée](images/11_eclate_repere.png)

Les repères sont les mêmes dans Fusion, sur l'éclaté et sur les plans. Dans Fusion, A4 s'appelle `roue_65mm_detaillee` et A10 `SG90`.

## Pièces à fabriquer

| Rep. | Pièce | Qté | Matière | Dimensions (mm) | Masse (g) |
|:---:|---|:---:|---|---|---:|
| 01 | Joue gauche (ouverture USB) | 1 | PETG blanc | 152,5 × 79 × 12,5 | 72 |
| 02 | Joue droite (servo) | 1 | PETG blanc | 152,5 × 79 × 12,5 | 72 |
| 03 | Plateau 1, carte | 1 | PETG gris foncé | 116,4 × 78,4 × 9 | 31 |
| 04 | Plateau 2, breadboard | 1 | PETG gris foncé | 116,4 × 73,6 × 7 | 31 |
| 05 | Plateau 3, batterie | 1 | PETG gris foncé | 116,4 × 73,6 × 11 | 31 |
| 06 | Toit porte-modules | 1 | PETG blanc | 125 × 84 × 4 | 49 |
| 07 | Poignée | 1 | TPU 95A bleu | 112 × 22 × 18 | 16 |
| 08 | Coque avant | 1 | PETG blanc | 125 × 110,2 × 11,1 | 27 |
| 10 | Coque arrière | 1 | PETG blanc | 125 × 110,2 × 7,7 | 29 |
| 12 | Pare-chocs avant | 1 | TPU 95A noir | 125 × 41,5 × 17,5 | 23 |
| 13 | Pare-chocs arrière | 1 | TPU 95A noir | 125 × 41,5 × 17,5 | 23 |

Les couleurs sont libres. Total : environ **340 g de PETG** et **62 g de TPU**, sans les supports ni les pertes. Les numéros 09 et 11 étaient la vitre et la trappe de la V1.

## Composants

| Rep. | Composant | Qté |
|:---:|---|:---:|
| A1 | Motoréducteur JGB37-520, 12 V, 1:19, avec encodeur | 2 |
| A2 | Support moteur en aluminium (kit moteur) | 2 |
| A3 | Moyeu hexagonal 12 mm pour axe de 6 mm (kit moteur) | 2 |
| A4 | Roue de 65 mm (kit moteur) | 2 |
| A5 | Carte Le-Guily et ses modules | 1 |
| A6 | Breadboard 400 points | 1 |
| A7 | ESP32-S3 Freenove avec caméra | 1 |
| A8 | Batterie LiPo 3S 1000 mAh | 1 |
| A9 | Ultrason HC-SR04 | 1 |
| A10 | Micro-servo SG90 | 1 |

## Visserie

| Rep. | Élément | Qté | Où |
|:---:|---|:---:|---|
| V1 | Vis M3 × 6 à fente | 20 | plateaux 12, toit 4, coques 4 |
| V2 | Vis M3 × 10 à fente | 14 | supports moteurs 8, pare-chocs 4, poignée 2 |
| V4 | Vis M2,5 × 6 à fente | 4 | carte, directement dans le plastique |
| V5 | Vis M2 × 5 à fente | 4 | ultrason, directement dans le plastique |
| V6 | Vis M3 × 5 du kit moteur | 12 | moteurs sur leurs supports |
| V7 | Insert laiton M3 × 5,7 à chaud | 24 | joues |
| V9 | Écrou M3 | 10 | supports moteurs 8, poignée 2 |
| V11 | Rondelle plate M3 | 8 | sous la tête des vis des supports moteurs |
| V12 | Vis Ø2 × 8 fournie avec le servo | 2 | servo, directement dans la joue droite |
| – | Sangle auto-agrippante, 20 mm de large | 1 | batterie |

Les inserts, les vis V1, V2, V4 et V5, les écrous, les rondelles et la sangle sont dans la [BOM du projet](../../../Project_management/BOM/BOM_Le-Guily.xlsx), avec des rechanges.
