<!--
Remplis chaque section ci-dessous avant de publier la PR.
Les textes en commentaire comme celui-ci sont des consignes :
ils n'apparaissent pas dans la PR une fois publiée.
Pour cocher une case, remplace [ ] par [x].
-->

## Résumé
<!-- En 1 à 3 phrases : qu'est-ce que cette PR ajoute ou corrige ? -->


## Domaine
- [ ] Software (firmware, code C)
- [ ] Hardware (schéma, PCB KiCad)
- [ ] Mécanique (Fusion 360, châssis)
- [ ] Gestion de projet (docs, planning)

## Sens de la fusion
<!--
Vérifie que ta PR respecte les règles du dépôt :
  - branche de tâche   → sa branche de domaine   (ex. dev_meca_julien → dev_meca)
  - branche de domaine → dev                     (ex. dev_meca → dev)
  - dev                → main
Une PR qui ne respecte pas ce sens sera refusée.
-->
`branche_source` → `branche_cible`

## Changements
<!-- Liste les modifications principales, une par ligne. -->
- 

## Comment vérifier
<!--
Explique au relecteur comment contrôler ton travail :
commande à lancer, fichier à ouvrir, test à faire sur le robot, capture d'écran...
-->


## Checklist
- [ ] J'ai relu mes modifications avant d'ouvrir la PR
- [ ] Seuls les fichiers liés à cette tâche sont modifiés
- [ ] **Software** : `make build` passe sans erreur, code formaté avec clang-format, fonctions documentées (Doxygen)
- [ ] **Hardware** : ERC et DRC KiCad sans erreur
- [ ] **Mécanique** : fichiers exportés (STEP/STL) à jour
<!-- Laisse décochées les lignes qui ne concernent pas ton domaine. -->

## Remarques
<!-- Issue liée (ex. #12), questions pour le relecteur, points à surveiller... -->
