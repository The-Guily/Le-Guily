# Câblage du robot Le-Guily

> ⚠️ **Le robot n'a pas d'interrupteur.** Débrancher la LiPo avant de toucher à un fil et avant de brancher un câble USB.

## Vue d'ensemble

```mermaid
flowchart TB
    BAT["Batterie LiPo 3S<br/>plateau 3"] -->|"câble BEC, pastilles J2"| PCB["Carte Le-Guily<br/>plateau 1"]
    PCB -->|"J8, 6 fils"| MG["Moteur gauche + encodeur"]
    PCB -->|"J10, 6 fils"| MD["Moteur droit + encodeur"]
    PCB <-->|"J6 : 3,3 V, GND, TX, RX"| ESP["ESP32-S3 Freenove<br/>sur breadboard, plateau 2"]
    PCB -->|"J6.1 : 5 V commuté"| US["Ultrason HC-SR04<br/>coque avant"]
    US <-->|"TRIG direct, ECHO par diviseur"| ESP
```

Gauche et droite sont celles **du robot** : on se place derrière lui et on regarde vers l'avant (côté fenêtre).

## Moteurs : J8 (gauche) et J10 (droit)

Le câble du moteur arrive avec six fils nus. Les couleurs viennent de l'annonce du vendeur : **les comparer au câble reçu avant de souder**.

| Broche | Fil | Rôle |
|:---:|---|---|
| 1 | bleu | + encodeur, **3,3 V** |
| 2 | noir | GND encodeur |
| 3 | rouge | moteur + (OUT1) |
| 4 | blanc | moteur − (OUT2) |
| 5 | jaune | encodeur voie A |
| 6 | vert | encodeur voie B |

> ⚠️ Ne jamais inverser **bleu** et **rouge** : le 12 V du moteur arriverait sur le 3,3 V de la carte.

Les deux moteurs sont montés en miroir. Pour la même commande, ils font donc tourner les roues en sens opposés. Le sens se règle au premier essai, **roues en l'air** : sur un seul moteur, échanger rouge et blanc, puis jaune et vert.

## Passerelle ESP32 : J6

| Broche J6 | Signal | Vers |
|:---:|---|---|
| 1 | 5 V commuté | VCC du HC-SR04 |
| 2 | 3,3 V commuté | extensions |
| 3 | 3,3 V permanent | broche 3V3 de l'ESP32 |
| 4 | GND | GND de l'ESP32 et du HC-SR04 |
| 5 | reçoit le TX de l'ESP32 | sortie série de l'ESP32 |
| 6 | envoie vers le RX de l'ESP32 | entrée série de l'ESP32 |

> **À trancher par le logiciel :** le firmware de la passerelle utilise IO16 et IO17. Sur l'ESP32-S3 Freenove, ces broches servent à la caméra. Il faudra en choisir deux autres (par exemple 21 et 47) si la caméra est utilisée.

## Ultrason HC-SR04

| Broche | Vers |
|---|---|
| VCC | J6.1 (5 V commuté) |
| TRIG | une broche libre de l'ESP32 |
| ECHO | **diviseur 1 kΩ / 2 kΩ**, puis une broche libre de l'ESP32 |
| GND | GND |

ECHO sort en 5 V et l'ESP32 n'accepte que 3,3 V. Le diviseur (deux résistances qui abaissent la tension) donne 5 × 2 / (1 + 2) = 3,3 V.

## Passage des fils

| Fils | Chemin |
|---|---|
| Moteurs → J8, J10 | fentes avant et arrière du plateau 1 |
| Batterie → J2 | fentes latérales des plateaux 3 et 2 |
| J6 → breadboard | fente latérale du plateau 2 |
| Ultrason → breadboard | encoche avant du plateau 3 |

Éloigner les fils des moteurs du module IMU : leur courant découpé peut perturber la mesure.
