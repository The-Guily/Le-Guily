# Production mécanique du robot Le-Guily V2

Tout ce qu'il faut pour fabriquer et monter le robot. Le modèle complet est [`../Le-Guily_robot_V2.f3d`](../Le-Guily_robot_V2.f3d), à ouvrir dans Fusion 360.

![Le robot](images/01_avant_gauche.png)

| Encombrement | Masse estimée | Pièces à fabriquer |
|---|---|---|
| 193,2 × 90 × 198,5 mm | 1,2 kg | 11, toutes imprimées en 3D |

## Par où commencer

1. Vérifier les pièces et la visserie : [Nomenclature.md](Nomenclature.md)
2. Imprimer les pièces : [Impression_3D.md](Impression_3D.md)
3. Monter le robot : [Notice_de_montage.md](Notice_de_montage.md)
4. Câbler : [Cablage.md](Cablage.md)
5. Régler l'équilibre : [Masse_et_centre_de_gravite.md](Masse_et_centre_de_gravite.md)

## Ce qui change par rapport à la V1

| Élément | V1 | V2 |
|---|---|---|
| Joue droite | ouverture 28 × 19 mm | découpe pour un micro-servo SG90 (épaule d'un futur bras) et passage de son câble |
| Fenêtre avant | vitre en polycarbonate | ouverte |
| Accès à la batterie | trappe et aimants | ouverture arrière libre |
| Coques | 4 molettes | 4 vis M3 × 6 |
| Vis | tête bombée, clé Allen | **fente**, tournevis plat |
| Fixation de la carte | 4 inserts M2,5 | vis M2,5 × 6 dans le plastique, trous Ø2,1 |
| Breadboard | collée sur le plateau 2 | calée par un rebord de 4 mm |
| Bas des joues | coins coupés | coins à angle droit |

Les pièces 05, 06, 07, 12 et 13 sont identiques à celles de la V1. Les numéros 09 et 11 (vitre et trappe) ne sont plus utilisés.

![Servo d'épaule sur la joue droite](images/12_cote_droit_servo.png)

## Contenu

| Dossier | Contenu |
|---|---|
| `plans/` | Plans cotés en PDF (A3) : ensemble, éclaté avec nomenclature, une feuille par pièce, et `Le-Guily_plans_complets.pdf` qui réunit tout |
| `3MF/`, `STL/` | Pièces à imprimer, déjà dans le bon sens |
| `STEP/` | Pièces au format d'échange, et robot complet compressé en `.zip` |
| `images/` | Vues du robot et vues éclatées |
| `script/` | Script Fusion qui refait les exports et les images après une modification du modèle. Il ne refait pas les plans PDF |

## À vérifier avant de tout imprimer

Ces points reposent sur des modèles 3D ou des annonces, pas sur des pièces mesurées :

- [ ] Servo SG90 : corps, écart des trous et longueur des vis. Les copies varient un peu.
- [ ] Roue : diamètre et position sur le moyeu. Le modèle détaillé mesure 68 mm au lieu de 65.
- [ ] Moyeu : longueur réelle.
- [ ] Support moteur : position des 4 trous de fixation.
- [ ] Ultrason : entraxe des 4 trous.
- [ ] Inserts M3 : diamètre de perçage conseillé (Ø4,0 dans le modèle).
- [ ] Crochets des coques : à essayer sur une première impression.

Le bras n'est pas encore modélisé. Il sera dans un fichier à part, en option.
