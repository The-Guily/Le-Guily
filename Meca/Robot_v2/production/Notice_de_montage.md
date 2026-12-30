# Notice de montage

![Vue éclatée repérée](images/11_eclate_repere.png)

**Outils** : tournevis plats de 4 mm, 3 mm et 2,5 mm environ, petit tournevis cruciforme (servo), clé de 5,5 mm ou pince (écrous M3), clé adaptée aux vis du kit moteur, fer à souder pour les inserts.

> ⚠️ La batterie reste **hors du robot** jusqu'à la dernière étape. Il n'y a pas d'interrupteur.

Gauche et droite sont celles du robot, vu de derrière et tourné vers l'avant.

## 1. Inserts

Poser les 24 inserts M3 (V7) dans les joues, au fer à 245 °C environ, sans forcer : 8 sur les appuis, 2 pour les coques et 2 pour les pare-chocs sur chaque joue. Aérer la pièce.

La carte, l'ultrason et le servo n'ont **pas d'insert** : leurs vis taillent elles-mêmes leur filet dans le plastique. Les visser droit, lentement, et s'arrêter dès que la tête touche.

## 2. Servo sur la joue droite

1. Passer le câble du servo (A10) par la petite ouverture 10 × 5 mm de la joue droite (02).
2. Entrer le servo par l'**extérieur** de la joue, axe vers l'extérieur et du côté avant.
3. Le visser avec ses 2 vis V12. Ne pas monter le palonnier (la pièce fixée sur l'axe) : il se place après avoir mis le servo à zéro par logiciel.

> ⚠️ Ne pas tourner l'axe du servo de force à la main : ses engrenages sont en plastique.

## 3. Moteurs sur le plateau 1

1. Visser chaque moteur (A1) sur son support (A2) avec 6 vis V6. L'axe du moteur est décentré : il doit être **en bas**, à 32,5 mm du sol.
2. Les vis ne doivent pas entrer de plus de 3,5 mm dans le réducteur. Plus longues, elles bloquent les engrenages.
3. Fixer les supports sous le plateau 1 (03) avec 8 vis V2, 8 rondelles V11 sous les têtes et 8 écrous V9.
4. Faire remonter les câbles des moteurs par les fentes du plateau.

## 4. Carte et breadboard

1. Visser la carte (A5) sur le plateau 1 avec 4 vis V4, port USB de la WeAct vers l'avant.
2. Brancher le moteur gauche sur J8 et le droit sur J10 : voir [Cablage.md](Cablage.md).
3. Poser la breadboard (A6) dans le rebord du plateau 2 (04). Elle y a 0,5 mm de jeu de chaque côté : la tenir avec son adhésif ou un peu de velcro.
4. Y enficher l'ESP32 (A7), ports USB vers la gauche.

![Intérieur](images/07_interieur.png)

## 5. Structure

Les trois plateaux se montent **en même temps**, entre les deux joues. Ils ne rentrent plus une fois les deux joues fixées.

1. Tenir la joue droite (02), face extérieure vers le bas, sur deux cales : le servo dépasse, il ne doit pas porter le poids.
2. Placer les plateaux 1, 2 et 3 sur leurs appuis et mettre leurs 6 vis V1 sans serrer.
3. Présenter la joue gauche (01) et mettre les 6 autres vis V1.
4. Redresser le robot, vérifier qu'il est d'équerre, puis serrer. La place au-dessus des vis est réduite : prendre un tournevis court ou coudé.

## 6. Pare-chocs et roues

1. Visser les pare-chocs (12 et 13) par l'intérieur avec 4 vis V2.
2. Fixer les moyeux (A3) sur les axes, vis de serrage sur le méplat, puis les roues (A4).
3. Vérifier que les roues tournent sans frotter sur les joues.

## 7. Coques et toit

1. Visser l'ultrason (A9) derrière la coque avant (08) avec 4 vis V5, sans forcer.
2. Fixer la poignée (07) sur le toit (06) avec 2 vis V2 et 2 écrous V9.
3. Visser le toit avec 4 vis V1.
4. Accrocher chaque coque par ses crochets du bas dans les fentes du plateau 1, la redresser et la tenir avec 2 vis V1.

## 8. Contrôles avant la première mise sous tension

- [ ] Aucun fil pincé, aucune vis tombée dans le robot
- [ ] Bleu et rouge des moteurs non inversés
- [ ] Aucun court-circuit au multimètre entre TP6 (12 V) et TP3 (GND)
- [ ] Aucun câble USB branché
- [ ] Robot posé sur une cale, **roues en l'air**

Glisser la batterie (A8) par l'ouverture arrière, la serrer avec la sangle, puis la brancher.

> ⚠️ Débrancher la batterie après chaque utilisation. La sortir du robot pour la charger, et la surveiller pendant la charge.
