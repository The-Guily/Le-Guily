# Project_management – Gestion du projet Le-Guily

Ce dossier regroupe tout ce qui concerne le **pilotage du projet** : budget et composants (BOM), comptes rendus de réunion, planning, analyse fonctionnelle, organisation de l'équipe et présentations.

---

## Équipe

Axel Guilly, Lucas Olivet, Julien Ung, Joseph Griois.

---

## Contenu actuel

| Fichier / dossier | Contenu |
|-------------------|---------|
| [`BOM_Le-Guily.xlsx`](BOM_Le-Guily.xlsx) | Liste des composants (BOM) : références, fournisseurs, quantités, prix, simulation des commandes et suivi du budget |
| [`Fiche_de_validation.pdf`](Fiche_de_validation.pdf) | Fiche de validation du projet |
| [`Validation_tuteur.pptx`](Validation_tuteur.pptx) | Présentation du projet au tuteur pour validation |
| [`Compte_rendu/`](Compte_rendu/) | Comptes rendus des séances et réunions SPI |

> La BOM est aussi utilisée par le [README hardware](../HW/README.md) : si elle change de nom ou de place, mettre à jour ses liens.

---

## Documents de gestion de projet

| Document | À quoi il sert |
|----------|----------------|
| **BOM** (*Bill Of Materials*) | Liste de tous les composants à acheter, avec leur prix : sert à suivre le budget |
| **Compte rendu** | Trace écrite de chaque réunion : présents, décisions, actions à faire et responsables |
| **Diagramme de Gantt** | Planning du projet : les tâches sur une ligne de temps, avec leurs durées, leurs dépendances et les échéances |
| **Bête à cornes** | Exprime le besoin en trois questions : à qui le produit rend-il service ? sur quoi agit-il ? dans quel but ? |
| **Diagramme pieuvre** | Liste les éléments extérieurs avec lesquels le robot interagit (utilisateur, sol, batterie, modules…) et en déduit les fonctions principales et les fonctions contraintes |
| **Cahier des charges fonctionnel** | Tableau des fonctions du robot, avec pour chacune un critère, un niveau à atteindre et une tolérance (par exemple : masse ≤ 2 kg) |
| **Matrice RACI** | Pour chaque tâche, indique qui la **R**éalise, qui en est **A**pprobateur, qui est **C**onsulté et qui est **I**nformé |

---

## Organisation du dossier

```text
Project_management/
├── README.md
├── BOM_Le-Guily.xlsx
├── Fiche_de_validation.pdf
├── Compte_rendu/                 comptes rendus de réunion
├── Planning/                     diagrammes de Gantt                         (à créer)
├── Analyse_fonctionnelle/        bête à cornes, diagramme pieuvre,
│                                 cahier des charges fonctionnel             (à créer)
├── Organisation/                 matrices RACI, rôles de l'équipe            (à créer)
└── Presentations/                présentations (tuteur, anglais…)            (à créer)
```

`Validation_tuteur.pptx` pourra être déplacé dans `Presentations/` quand ce dossier sera créé.

---

## Règles du dossier

- **Noms de fichiers** : sans accents ni espaces, par exemple `Compte_rendu_2026-11-29.pdf` ou `Gantt_v2.xlsx`. La date au format `AAAA-MM-JJ` permet de trier les fichiers dans l'ordre chronologique.
- **Une version PDF** : pour chaque document Word, Excel ou PowerPoint, déposer aussi une version PDF, lisible directement sur GitHub sans logiciel.
- **Une seule personne à la fois** sur un même fichier Excel, Word ou PowerPoint : Git ne sait pas fusionner deux modifications de ces fichiers. Prévenir l'équipe avant de commencer.
- **Branche de travail** : les modifications de ce dossier se font sur une branche `dev_gestion_<tâche>` (voir la section « Git workflow » du [README principal](../README.md)).