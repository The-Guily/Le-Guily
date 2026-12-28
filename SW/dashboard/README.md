# Tableau de bord Le-Guily

**Le robot se pilote uniquement depuis un PC, avec cette appli Python.** Elle s'ouvre dans sa propre fenêtre :

- **Direct** : robot en 3D, pilotage, batterie, trajectoire et courbes, par Bluetooth ;
- **Essais** : récupère le datalog par le câble USB, l'analyse et le garde dans une base de données ;
- **Comparer** : superpose jusqu'à 6 essais, avec leurs gains et leurs résultats ;
- **Logs** : les logs Zephyr du robot, en direct, avec des filtres.

## Installer (une seule fois)

Il faut Python 3.10 ou plus récent (`python3 --version`). Depuis `SW/dashboard/` :

```sh
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
```

`.venv` est un dossier qui contient les bibliothèques de cette appli, sans toucher au reste de l'ordinateur.
Sous Windows, remplace `.venv/bin/` par `.venv\Scripts\`.

## Lancer

```sh
.venv/bin/python main.py
```

Si la fenêtre ne s'ouvre pas : `.venv/bin/python main.py --navigateur`.

Le premier lancement a besoin d'Internet, pour télécharger la bibliothèque 3D (Three.js). Elle est ensuite gardée.

**Sur Mac**, le système demande d'autoriser le Bluetooth pour le Terminal. Si tu as refusé :
Réglages Système > Confidentialité et sécurité > Bluetooth.

## Récupérer un essai

1. Fais un essai de plus d'une seconde, puis couche le robot : il copie l'essai dans sa mémoire flash.
2. Branche le câble USB **de la carte WeAct** (pas celui du ST-Link) et clique sur « Câble USB ».
3. Onglet Essais, « Récupérer l'essai du robot ».

Un seul programme peut utiliser le port USB : ferme `screen` avant.
Un essai déjà récupéré n'est jamais enregistré deux fois.

## Où sont les données

| Quoi | Où |
|---|---|
| Base de données (essais, logs, sessions) | `data/leguily.db` |
| Exports (CSV, images, sauvegardes) | `data/exports/` |

Le dossier `data/` est **ignoré par Git** : il n'existe que sur ton ordinateur. Pense au bouton
« Sauvegarder la base ». Le fichier s'ouvre avec [DB Browser for SQLite](https://sqlitebrowser.org).
Exemple de requête, les meilleurs essais d'abord :

```sql
SELECT id, label, json_extract(gains, '$.angle_kp') AS kp,
       json_extract(metrics, '$.rms_error_deg') AS ecart
FROM trials WHERE source != 'demo' ORDER BY ecart;
```

## Lire les résultats

| Résultat | Ce que ça veut dire |
|---|---|
| Écart moyen à la consigne | moyenne quadratique de (angle − angle voulu). Plus c'est petit, mieux il tient |
| Penchant moyen | il reste penché du même côté : centre de gravité, IMU, ou `ANGLE_KI` |
| Dépassement au départ | de combien il passe de l'autre côté, par rapport à l'écart de départ (2 premières secondes) |
| Temps de stabilisation | premier moment où l'écart reste sous 1° pendant 1 s |
| Fréquence dominante | la vitesse à laquelle il balance le plus, si l'oscillation est nette |
| Temps moteurs à fond | part du temps où la commande atteint `MAX_CMD` |

Après une chute, la dernière seconde est ignorée : on y voit la chute (ou la main qui couche le robot), pas le
réglage. Pour choisir une autre partie, zoome sur une courbe : les résultats se recalculent.

Les conseils affichés sont des **pistes**, pas des certitudes. Et les essais simulés viennent d'un modèle très
simplifié : leurs gains ne conviennent pas au vrai robot.

## Organisation

| Fichier | Rôle |
|---|---|
| `main.py` | lance le serveur local et la fenêtre |
| `leguily/protocol.py` | formats du robot : trames, logs, datalog |
| `leguily/links.py` | câble USB et Bluetooth |
| `leguily/database.py` | base de données SQLite |
| `leguily/analysis.py` | calculs sur un essai |
| `leguily/demo.py` | essais simulés |
| `leguily/hub.py` | relie tout le reste |
| `leguily/server.py` | répond à la page, sur cette machine uniquement |
| `web/` | la page : `live.js` (Direct), `trials.js` (Essais, Comparer), `logs.js`, `plots.js` (courbes) |

Si le format change dans `recorder.c`, il faut changer `protocol.py` aussi.

## Tester sans robot

```sh
.venv/bin/python -m unittest discover tests
```
