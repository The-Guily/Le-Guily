# Production mécanique du robot Le-Guily

Tout ce qu'il faut pour fabriquer et monter le robot. Le modèle complet est [`../Le-Guily_robot.f3d`](../Le-Guily_robot.f3d), à ouvrir dans Fusion 360.

![Le robot](images/01_avant_gauche.png)

| Encombrement | Masse estimée | Pièces à fabriquer |
|---|---|---|
| 193,2 × 92 × 198,5 mm | 1,2 kg | 12 imprimées et 1 vitre découpée |

## Par où commencer

1. Acheter ce qui manque : [Nomenclature.md](Nomenclature.md)
2. Imprimer les pièces : [Impression_3D.md](Impression_3D.md)
3. Monter le robot : [Notice_de_montage.md](Notice_de_montage.md)
4. Câbler : [Cablage.md](Cablage.md)
5. Régler l'équilibre : [Masse_et_centre_de_gravite.md](Masse_et_centre_de_gravite.md)

## Contenu

| Dossier | Contenu |
|---|---|
| `plans/` | Plans cotés en PDF (A3) : ensemble, éclaté avec nomenclature, une feuille par pièce, et `Le-Guily_plans_complets.pdf` qui réunit tout. `Plans_generes_par_Fusion.pdf` contient les plans automatiques de Fusion, moins détaillés |
| `3MF/`, `STL/` | Pièces à imprimer, déjà dans le bon sens |
| `STEP/` | Pièces au format d'échange, et robot complet compressé en `.zip` |
| `DXF/` | Contour de découpe de la vitre |
| `images/` | Vues du robot et vues éclatées |
| `script/` | Script Fusion qui reconstruit le robot |

## À vérifier avant de tout imprimer

Ces points reposent sur des modèles 3D ou des annonces, pas sur des pièces mesurées :

- [ ] Roue : position sur le moyeu. Elle fixe la largeur totale.
- [ ] Moyeu : longueur réelle.
- [ ] Support moteur : position des 4 trous de fixation.
- [ ] Ultrason : entraxe des 4 trous.
- [ ] Inserts : diamètre de perçage conseillé (Ø4,0 dans le modèle).
- [ ] Crochets des coques et aimants : à essayer sur une première impression.

Aucun bras n'est modélisé. Les joues et le toit ont une grille de trous M3 au pas de 10 mm pour en fixer un plus tard.
