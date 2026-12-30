# Masse et centre de gravité

Valeurs utiles au réglage de l'équilibre. Ce sont des **estimations** : les remplacer par des pesées dès que le robot est monté.

## Résultat

| Grandeur | Valeur |
|---|---|
| Masse totale | **≈ 1,2 kg** (limite du cahier des charges : 2 kg) |
| Masse de la caisse, sans roues ni moyeux | ≈ 1,07 kg |
| Hauteur du centre de gravité de la caisse | ≈ 91 mm au-dessus du sol |
| Distance entre l'axe des roues et ce centre de gravité | **≈ 59 mm** |
| Rayon des roues | 32,5 mm, à mesurer (34 mm sur le modèle détaillé) |
| Voie (distance entre les milieux des roues) | ≈ 166,6 mm, à mesurer |
| Inertie de la caisse autour de l'axe des roues | ≈ 0,006 kg·m² (pièces assimilées à des points) |
| Angle où le pare-chocs touche le sol | ≈ 30° |

La V2 change très peu ces valeurs : la vitre et la trappe sont retirées, le servo est ajouté.

Plus le centre de gravité est haut, plus le robot tombe lentement, mais plus il faut de couple pour le redresser. L'arrêt de sécurité du firmware doit couper les moteurs **avant 30°**.

## Détail

Origine : **C** = calculé (volume Fusion × densité, avec 95 % de matière), **V** = donnée d'un vendeur, **E** = estimé.

| Élément | Masse (g) | Hauteur (mm) | Origine |
|---|---:|---:|:---:|
| Moteurs (2) | 300 | 39,5 | V, 144 à 170 g chacun selon le rapport |
| Batterie | 104 | 154,5 | V |
| Joues (2) | 144 | 106,5 | C |
| Toit | 49 | 174,5 | C |
| Coque arrière | 29 | 108,8 | C |
| Coque avant | 27 | 121 | C |
| Plateaux 1, 2 et 3 | 93 | 106,4 | C |
| Pare-chocs (2) | 46 | 38,2 | C |
| Poignée | 16 | 189,9 | C |
| Roues et moyeux | 120 | 32,5 | E |
| Carte et ses modules | 60 | 79 | E |
| Breadboard et ESP32 | 57 | 115 | E |
| Supports moteurs (2) | 34 | 50 | E |
| Visserie, câbles, sangle | 95 | 98 | E |
| Ultrason | 9 | 157,5 | E |
| Servo SG90 | 9 | 123 | V |

Densités : PETG 1,27 ; TPU 1,21 g/cm³.

Le futur bras n'est pas compté. Monté d'un seul côté et en mouvement, il décalera le centre de gravité.

## Mesurer sur le vrai robot

1. Peser le robot complet, puis une roue avec son moyeu.
2. Coucher le robot sur une règle posée de chant, parallèle à l'axe des roues, et chercher le point où il tient en équilibre.
3. Mesurer la distance entre ce point et l'axe des roues.

Sources des masses : [moteur JGB37-520](https://rcdrone.top/products/jgb37-520-dc-gear-motor-with-encoder), [batterie Reely RE-7845957](https://www.galaxus.de/en/s5/product/reely-model-battery-pack-lipo-111-v-1000-mah-cell-count-3-25-c-softcase-bec-1110-v-1000-mah-rc-batte-37065440).
