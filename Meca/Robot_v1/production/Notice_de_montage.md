# Notice de montage

![Vue éclatée repérée](images/11_eclate_repere.png)

**Outils** : clés Allen coudées de 2 mm et 1,5 mm (bras court), petit tournevis, fer à souder pour les inserts, colle cyanoacrylate pour les aimants.

> ⚠️ La batterie reste **hors du robot** jusqu'à la dernière étape. Il n'y a pas d'interrupteur.

Gauche et droite sont celles du robot, vu de derrière et tourné vers l'avant.

## 1. Inserts et aimants

1. Poser les 24 inserts M3 (V7) dans les joues, au fer à 230 °C environ : 8 sur les appuis, 2 pour les molettes et 2 pour les pare-chocs sur chaque joue.
2. Poser les 4 inserts M2,5 (V8) dans les entretoises du plateau 1.
3. Coller les 8 aimants (V10). **Vérifier le sens avant de coller** : la trappe et la coque doivent s'attirer.

## 2. Moteurs sur le plateau 1

1. Visser chaque moteur (A1) sur son support (A2) avec 6 vis V6. L'axe du moteur est décentré : il doit être **en bas**, à 32,5 mm du sol.
2. Les vis ne doivent pas entrer de plus de 3,5 mm dans le réducteur. Plus longues, elles bloquent les engrenages.
3. Fixer les supports sous le plateau 1 (03) avec 8 vis V1 et 8 écrous V9.
4. Faire remonter les câbles des moteurs par les fentes du plateau.

## 3. Carte et breadboard

1. Visser la carte (A5) sur le plateau 1 avec 4 vis V4, port USB de la WeAct vers l'avant.
2. Brancher le moteur gauche sur J8 et le droit sur J10 : voir [Cablage.md](Cablage.md).
3. Coller la breadboard (A6) sur le plateau 2 (04) et y enficher l'ESP32 (A7), ports USB vers la gauche.

![Intérieur](images/07_interieur.png)

## 4. Structure

Les trois plateaux se montent **en même temps**, entre les deux joues. Ils ne rentrent plus une fois les deux joues fixées.

1. Coucher la joue droite (02) sur la table, face extérieure en bas.
2. Placer les plateaux 1, 2 et 3 sur leurs appuis et mettre leurs 6 vis V1 sans serrer.
3. Présenter la joue gauche (01) et mettre les 6 autres vis V1.
4. Redresser le robot, vérifier qu'il est d'équerre, puis serrer. Il y a environ 2 cm au-dessus des vis : utiliser le bras court de la clé.

## 5. Roues et pare-chocs

1. Fixer les moyeux (A3) sur les axes, vis de serrage sur le méplat, puis les roues (A4).
2. Vérifier que les roues tournent sans frotter sur les joues.
3. Visser les pare-chocs (12 et 13) par l'intérieur avec 4 vis V1.

## 6. Coques et toit

1. Visser l'ultrason (A9) derrière la coque avant (08) avec 4 vis V5, sans forcer.
2. Fixer la vitre (09) derrière la coque avec 4 vis V1 et 4 écrous V9.
3. Fixer la poignée (07) sur le toit (06) avec 2 vis V2 et 2 écrous V9.
4. Visser le toit avec 4 vis V1.
5. Accrocher chaque coque par ses crochets du bas dans les fentes du plateau 1, la redresser et la tenir avec 2 molettes V3.

## 7. Contrôles avant la première mise sous tension

- [ ] Aucun fil pincé, aucune vis tombée dans le robot
- [ ] Bleu et rouge des moteurs non inversés
- [ ] Aucun court-circuit au multimètre entre TP6 (12 V) et TP3 (GND)
- [ ] Aucun câble USB branché
- [ ] Robot posé sur une cale, **roues en l'air**

Glisser la batterie (A8) par l'ouverture arrière, la serrer avec la sangle, la brancher, puis poser la trappe (11).

> ⚠️ Sortir la batterie du robot pour la charger, et la surveiller pendant la charge.
