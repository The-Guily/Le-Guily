# Impression 3D

Les fichiers de `3MF/` et de `STL/` sont **déjà posés dans le bon sens** : ne pas les tourner dans le trancheur (le logiciel qui prépare l'impression).

## Réglages de départ

| Réglage | PETG (01 à 06, 08, 10, 11) | TPU 95A (07, 12, 13) |
|---|---|---|
| Buse / couche | 0,4 mm / 0,2 mm | 0,4 mm / 0,2 mm |
| Parois | 4 | 4 |
| Couches dessus / dessous | 5 / 5 | 5 / 5 |
| Remplissage | 30 % gyroïde | 25 % gyroïde |
| Vitesse | normale | lente, 25 à 30 mm/s |

Températures : suivre l'étiquette de la bobine. Toutes les pièces tiennent sur un plateau de 180 × 180 mm.

## Pièce par pièce

| Rep. | Face posée sur le plateau | Supports |
|:---:|---|---|
| 01, 02 | face extérieure de la joue | non |
| 03, 04, 05 | dessous du plateau | non |
| 06 | dessous du toit | non |
| 07 | sur le côté | non |
| 08 | face visible | oui, seulement sous les deux crochets |
| 10 | face visible | oui, sous les deux crochets et sous les deux portées des aimants |
| 11 | face visible | non |
| 12, 13 | debout, chant du bas | oui sous les deux oreilles, avec une bordure de 5 mm |

## Faire un essai avant de tout lancer

1. **Trappe 11** en premier : elle est petite et valide l'ajustement des aimants (logement Ø6,2 × 3,1 pour un aimant Ø6 × 3).
2. **Plateau 1 (03)** : il valide les inserts M2,5 et l'alignement avec les trous de la carte.
3. **Une joue**, puis tout le reste.

Si les inserts entrent trop librement ou ne rentrent pas, modifier `D_INS` dans le script. Les trous font Ø4,0 × 6,5 mm : vérifier que c'est bien la valeur conseillée pour les inserts achetés.

## Vitre 09

À découper dans du **polycarbonate de 2 mm** avec `DXF/09_Vitre_polycarbonate_2_mm.dxf` (échelle 1, en mm), à la fraiseuse ou à la scie à chantourner.

> ⚠️ Ne pas découper le polycarbonate au laser CO₂ : il brûle et dégage des fumées nocives. Pour une découpe laser, prendre du PMMA (plexiglas) de 2 mm. Il est plus cassant en cas de chute.
