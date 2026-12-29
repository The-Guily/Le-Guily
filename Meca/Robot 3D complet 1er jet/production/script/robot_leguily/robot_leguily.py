"""Le-Guily : construit le robot complet dans Fusion 360.

Lancer : onglet Utilitaires > Scripts et compléments > + > choisir ce dossier > Exécuter.
Repère : X = gauche/droite (axe des roues), -Y = avant, Z = haut, Z = 0 au sol. Cotes en mm.
Le script crée un nouveau document ; il ne modifie aucun document ouvert.
"""
import adsk.core, adsk.fusion, os, json, math, traceback

ICI = os.path.dirname(os.path.abspath(__file__))
MECA = os.path.abspath(os.path.join(ICI, '..', '..', '..'))
D3 = os.path.join(MECA, '..', '3D')
PCB_STEP = os.path.abspath(os.path.join(MECA, '..', '..', 'HW', 'Le_Guily_kicad', 'production', 'PCB_le_guily.step'))

app = adsk.core.Application.get()
LOG = []

# ---------------------------------------------------------------- cotes (mm)
AXE = 32.5            # hauteur de l'axe des roues
CM = AXE + 7          # centre du moteur (axe de sortie decentre de 7)
XI = 58.5             # face interieure des joues
EJ = 4.0              # epaisseur joue
XO = XI + EJ          # face exterieure des joues
YI = 39.5             # face avant/arriere des joues
EC = 2.5              # epaisseur coque
YO = YI + EC
EP = 3.0              # epaisseur plateau
Z1, Z2, Z3 = 67.5, 105.5, 140.5   # dessous des plateaux
ZT, ET = 172.5, 4.0   # dessous et epaisseur du toit
J = 0.3               # jeu entre pieces imprimees
D_M3 = 3.4            # passage M3
D_INS = 4.0           # percage insert laiton M3 et M2,5
H_INS = 6.5           # profondeur percage insert


def V(x):
    return adsk.core.ValueInput.createByReal(x / 10.0)


def P3(x, y, z):
    return adsk.core.Point3D.create(x / 10.0, y / 10.0, z / 10.0)


OPS = adsk.fusion.FeatureOperations
NEW, CUT, JOIN = OPS.NewBodyFeatureOperation, OPS.CutFeatureOperation, OPS.JoinFeatureOperation


class Piece:
    """Un composant ; toutes les formes sont donnees dans le repere du robot."""

    def __init__(self, root, nom, m=None):
        self.occ = root.occurrences.addNewComponent(m or adsk.core.Matrix3D.create())
        self.c = self.occ.component
        self.c.name = nom
        self.n = 0

    def plan(self, axe, pos):
        c = self.c
        base = {'X': c.yZConstructionPlane, 'Y': c.xZConstructionPlane, 'Z': c.xYConstructionPlane}[axe]
        nrm = base.geometry.normal
        s = {'X': nrm.x, 'Y': nrm.y, 'Z': nrm.z}[axe]
        if abs(pos) < 1e-9:
            return base, s
        i = c.constructionPlanes.createInput()
        i.setByOffset(base, V(pos * s))
        p = c.constructionPlanes.add(i)
        p.isLightBulbOn = False
        return p, s

    def forme(self, axe, a, b, formes, op=NEW, nom=None):
        """Extrude entre a et b le long de axe. formes : ('r',u0,v0,u1,v1) ('c',u,v,d) ('p',[(u,v)..]) ('o',u0,v0,u1,v1,r)
        (u,v) = (Y,Z) pour X ; (X,Z) pour Y ; (X,Y) pour Z."""
        pl, s = self.plan(axe, a)
        sk = self.c.sketches.add(pl)
        sk.isComputeDeferred = True

        def pt(u, v):
            q = {'X': (a, u, v), 'Y': (u, a, v), 'Z': (u, v, a)}[axe]
            m = sk.modelToSketchSpace(P3(*q))
            return adsk.core.Point3D.create(m.x, m.y, 0)
        L = sk.sketchCurves.sketchLines
        A = sk.sketchCurves.sketchArcs

        def poly(pts):
            q = [pt(*p) for p in pts]
            first = prev = None
            for k in range(len(q)):
                st = prev.endSketchPoint if prev else q[0]
                en = first.startSketchPoint if k == len(q) - 1 else q[k + 1]
                prev = L.addByTwoPoints(st, en)
                first = first or prev
        for f in formes:
            if f[0] == 'c':
                sk.sketchCurves.sketchCircles.addByCenterRadius(pt(f[1], f[2]), f[3] / 20.0)
            elif f[0] == 'r':
                u0, v0, u1, v1 = f[1:]
                poly([(u0, v0), (u1, v0), (u1, v1), (u0, v1)])
            elif f[0] == 'p':
                poly(f[1])
            elif f[0] == 'o':
                u0, v0, u1, v1, r = f[1:]
                pts = []
                for cu, cv, t0 in ((u1 - r, v0 + r, -90), (u1 - r, v1 - r, 0), (u0 + r, v1 - r, 90), (u0 + r, v0 + r, 180)):
                    pts.append([(cu + r * math.cos(math.radians(t0 + k)), cv + r * math.sin(math.radians(t0 + k))) for k in (0, 45, 90)])
                arcs = [A.addByThreePoints(pt(*p[0]), pt(*p[1]), pt(*p[2])) for p in pts]
                for k in range(4):
                    e = pt(*pts[k][2]); d = pt(*pts[(k + 1) % 4][0])
                    if e.distanceTo(d) > 1e-5:
                        def bout(arc, q):
                            return min((arc.startSketchPoint, arc.endSketchPoint), key=lambda w: w.geometry.distanceTo(q))
                        L.addByTwoPoints(bout(arcs[k], e), bout(arcs[(k + 1) % 4], d))
        sk.isComputeDeferred = False
        col = adsk.core.ObjectCollection.create()
        for p in sk.profiles:
            col.add(p)
        ex = self.c.features.extrudeFeatures
        inp = ex.createInput(col, op)
        inp.setDistanceExtent(False, V((b - a) * s))
        if op != NEW:
            inp.participantBodies = [self.c.bRepBodies.item(0)]
        f = ex.add(inp)
        self.n += 1
        if nom:
            f.name = nom
            sk.name = 'Esquisse ' + nom
        sk.isLightBulbOn = False
        return f

    def conge(self, r, test, nom):
        """Arrondit les aretes qui repondent au test(p0, p1) en mm."""
        col = adsk.core.ObjectCollection.create()
        for e in self.c.bRepBodies.item(0).edges:
            a, b = e.startVertex, e.endVertex
            if not a or not b:
                continue
            p, q = a.geometry, b.geometry
            if e.geometry.curveType == adsk.core.Curve3DTypes.Line3DCurveType and test((p.x * 10, p.y * 10, p.z * 10), (q.x * 10, q.y * 10, q.z * 10)):
                col.add(e)
        if not col.count:
            LOG.append('conge sans arete : ' + self.c.name + ' ' + nom)
            return
        try:
            i = self.c.features.filletFeatures.createInput()
            i.addConstantRadiusEdgeSet(col, V(r), False)
            self.c.features.filletFeatures.add(i).name = nom
        except Exception as e:
            LOG.append('conge refuse : %s %s %s' % (self.c.name, nom, str(e)[:80]))


def matrice(lignes, t):
    """lignes : images X, Y, Z du robot en fonction de (x, y, z) du modele."""
    m = adsk.core.Matrix3D.create()
    for i in range(3):
        for k in range(3):
            m.setCell(i, k, float(lignes[i][k]))
        m.setCell(i, 3, t[i] / 10.0)
    return m


def run(context):
    ui = app.userInterface
    try:
        etape = 'tout'
        if os.path.exists(os.path.join(ICI, 'etape.txt')):
            etape = open(os.path.join(ICI, 'etape.txt')).read().strip()
        if etape != 'tout':
            for e in etape.split():
                globals()[e]()
            LOG.append('FIN OK')
            open(os.path.join(ICI, 'journal.txt'), 'w').write('\n'.join(LOG))
            return
        doc = app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
        des = adsk.fusion.Design.cast(app.activeProduct)
        try:
            des.designIntent = adsk.fusion.DesignIntentTypes.HybridDesignIntentType
        except Exception as e:
            LOG.append('intention de conception : ' + str(e)[:100])
        des.designType = adsk.fusion.DesignTypes.ParametricDesignType
        des.fusionUnitsManager.distanceDisplayUnits = adsk.fusion.DistanceUnits.MillimeterDistanceUnits
        root = des.rootComponent
        construire(des, root)
        open(os.path.join(ICI, 'journal.txt'), 'w').write('\n'.join(LOG))
        finir(doc, des, root)
        app.activeViewport.fit()
        LOG.append('FIN OK')
    except Exception:
        LOG.append(traceback.format_exc())
    open(os.path.join(ICI, 'journal.txt'), 'w').write('\n'.join(LOG))


# ---------------------------------------------------------------- apparence
def teinte(des, nom, rgb):
    a = des.appearances.itemByName(nom)
    if a:
        return a
    lib = app.materialLibraries.itemByName('Fusion Appearance Library') or app.materialLibraries.item(2)
    src = None
    for n in ('Plastic - Matte (White)', 'Plastic - Matte (Yellow)', 'Plastic - Matte (Black)', 'Paint - Enamel Glossy (Yellow)'):
        src = lib.appearances.itemByName(n)
        if src:
            break
    src = src or lib.appearances.item(0)
    a = des.appearances.addByCopy(src, nom)
    for p in a.appearanceProperties:
        if p.objectType == adsk.core.ColorProperty.classType():
            try:
                p.value = adsk.core.Color.create(rgb[0], rgb[1], rgb[2], 255)
                break
            except Exception:
                pass
    return a


def construire(des, root):
    blanc = teinte(des, 'LeGuily blanc', (233, 235, 238))
    gris = teinte(des, 'LeGuily anthracite', (52, 58, 68))
    noir = teinte(des, 'LeGuily TPU', (34, 37, 43))
    orange = teinte(des, 'LeGuily orange', (255, 90, 31))
    fume = None
    for lib in app.materialLibraries:
        for n in ('Glass - Window', 'Glass (Clear)', 'Glass', 'Acrylic (Clear)', 'Polycarbonate, Clear', 'Glass - Clear'):
            try:
                fume = fume or lib.appearances.itemByName(n)
            except Exception:
                pass
    fume = fume or teinte(des, 'LeGuily vitre fumee', (40, 48, 58))
    LOG.append('vitre : ' + fume.name + ' | ' + ', '.join(sorted({a.name for lib in app.materialLibraries for a in lib.appearances if 'lass' in a.name or 'crylic' in a.name or 'olycarb' in a.name})[:40]))
    laiton = teinte(des, 'LeGuily laiton', (196, 160, 80))
    acier = teinte(des, 'LeGuily acier', (150, 156, 165))
    pieces = {}

    def peindre(p, a):
        for b in p.c.bRepBodies:
            b.appearance = a

    S4 = [(sx, sy) for sx in (1, -1) for sy in (1, -1)]

    # ------------------------------------------------ joues
    def joue(nom, s):
        p = Piece(root, nom)
        a, b = (XI, XO) if s > 0 else (-XI, -XO)
        prof = [(-34, 20), (-19.5, 20), (-19.5, CM)]
        prof += [(19.5 * math.cos(math.radians(180 - k)), CM + 19.5 * math.sin(math.radians(180 - k))) for k in range(10, 180, 10)]
        prof += [(19.5, CM), (19.5, 20), (34, 20), (YI, 28), (YI, ZT), (-YI, ZT), (-YI, 28)]
        p.forme('X', a, b, [('p', prof)], NEW, 'Plaque')
        # poteaux d'angle, appuis de plateaux et bossages de pare-chocs (cote interieur)
        p.forme('X', a, s * (XI - 8), [('r', sy * 31.5, 62, sy * YI, ZT) for sy in (1, -1)], JOIN, 'Poteaux')
        ap = [('r', sy * 21, z - 8, sy * 31.5, z) for z in (Z1, Z2, Z3, ZT) for sy in (1, -1)]
        p.forme('X', a, s * (XI - 8.5), ap, JOIN, 'Appuis des plateaux')
        p.forme('X', a, s * (XI - 4), [('r', sy * 27, 24, sy * 36.5, 34) for sy in (1, -1)], JOIN, 'Bossages pare-chocs')
        for k, z in enumerate((Z1, Z2, Z3, ZT)):
            p.forme('Z', z, z - H_INS, [('c', s * 54.5, sy * 26, D_INS) for sy in (1, -1)], CUT, 'Inserts M3 etage %d' % (k + 1))
        for sy in (1, -1):
            p.forme('Y', sy * YI, sy * (YI - H_INS), [('c', s * 54.5, 164, D_INS)], CUT, 'Insert M3 molette ' + ('arriere' if sy > 0 else 'avant'))
        p.forme('X', s * (XI - 4), s * (XI - 4 + H_INS), [('c', sy * 32, 29, D_INS) for sy in (1, -1)], CUT, 'Inserts M3 pare-chocs')
        grille = [('c', y, z, D_M3) for z in (78, 88, 98, 148, 158) for y in ((-10, 0, 10) if z == 98 else (-20, -10, 0, 10, 20))]
        p.forme('X', a, b, grille, CUT, 'Grille M3 pas 10')
        p.forme('X', a, b, [('o', -14, 112.5, 14, 131.5, 3)], CUT, 'Ouverture USB ESP32')
        p.conge(1.0, lambda q, r: abs(q[0] - b) < .01 and abs(r[0] - b) < .01 and abs(q[1] - r[1]) < .01 and abs(q[1]) > 39 , 'Arrondi exterieur')
        peindre(p, blanc)
        return p
    pieces['joue_gauche'] = joue('01 Joue gauche', 1)
    pieces['joue_droite'] = joue('02 Joue droite', -1)

    # ------------------------------------------------ plateaux
    def contour(yb):
        x0, x1, y1 = XI - J, XI - 8 - J, 31.5 - J
        return [(-x1, -yb), (x1, -yb), (x1, -y1), (x0, -y1), (x0, y1), (x1, y1), (x1, yb), (-x1, yb), (-x1, y1), (-x0, y1), (-x0, -y1), (-x1, -y1)]
    vis_plateau = [('c', sx * 54.5, sy * 26, D_M3) for sx, sy in S4]

    PCBX, PCBY = 45.02, 26.756
    p1 = Piece(root, '03 Plateau 1 - carte')
    p1.forme('Z', Z1, Z1 + EP, [('p', contour(39.2))], NEW, 'Plaque')
    p1.forme('Z', Z1 + EP, Z1 + EP + 6, [('c', sx * PCBX, sy * PCBY, 8) for sx, sy in S4], JOIN, 'Entretoises PCB')
    p1.forme('Z', Z1 + EP + 6, Z1 + EP + 6 - H_INS, [('c', sx * PCBX, sy * PCBY, D_INS) for sx, sy in S4], CUT, 'Inserts M2,5 PCB')
    p1.forme('Z', Z1 + EP, Z1, vis_plateau + [('c', sx * x, sy * 15, D_M3) for x in (49.5, 25.5) for sx, sy in S4], CUT, 'Passages M3')
    p1.forme('Z', Z1 + EP, Z1, [('o', sx * 20 - 12, sy * 34 - 3, sx * 20 + 12, sy * 34 + 3, 2.9) for sx, sy in S4], CUT, 'Passages de cables')
    p1.forme('Z', Z1 + EP, Z1, [('r', sx * 43.5 - 5, sy * 35.3 - 1.6, sx * 43.5 + 5, sy * 35.3 + 1.6) for sx, sy in S4], CUT, 'Fentes des crochets')
    peindre(p1, gris); pieces['plateau_1'] = p1

    p2 = Piece(root, '04 Plateau 2 - breadboard')
    p2.forme('Z', Z2, Z2 + EP, [('p', contour(36.8))], NEW, 'Plaque')
    p2.forme('Z', Z2 + EP, Z2, vis_plateau + [('c', x, sy * 33, D_M3) for x in range(-40, 41, 10) for sy in (1, -1)], CUT, 'Passages et grille M3')
    p2.forme('Z', Z2 + EP, Z2, [('o', sx * 47 - 2.6, -15, sx * 47 + 2.6, 15, 2.5) for sx in (1, -1)], CUT, 'Passages de cables')
    peindre(p2, gris); pieces['plateau_2'] = p2

    p3 = Piece(root, '05 Plateau 3 - batterie')
    p3.forme('Z', Z3, Z3 + EP, [('p', contour(36.8))], NEW, 'Plaque')
    p3.forme('Z', Z3 + EP, Z3 + EP + 8, [('r', 38, -13.5, 40.5, 20), ('r', -40.5, -13.5, -38, 20)], JOIN, 'Butees laterales')
    p3.forme('Z', Z3 + EP, Z3 + EP + 8, [('r', -38, -13.5, 38, -11.3)], JOIN, 'Butee avant')
    p3.forme('Z', Z3 + EP, Z3, vis_plateau, CUT, 'Passages M3')
    p3.forme('Z', Z3 + EP, Z3, [('o', sx * 45.5 - 2.6, -15, sx * 45.5 + 2.6, 15, 2.5) for sx in (1, -1)], CUT, 'Passages de cables')
    p3.forme('Z', Z3 + EP, Z3, [('o', -10.5, -18, 10.5, -14.8, 1.5), ('o', -10.5, 21.3, 10.5, 24.5, 1.5)], CUT, 'Fentes de la sangle')
    p3.forme('Z', Z3 + EP, Z3, [('r', -9, -37.5, 9, -21.5)], CUT, 'Degagement cable ultrason')
    peindre(p3, gris); pieces['plateau_3'] = p3

    # ------------------------------------------------ toit et poignee
    t = Piece(root, '06 Toit porte-modules')
    t.forme('Z', ZT, ZT + ET, [('o', -XO, -YO, XO, YO, 4)], NEW, 'Plaque')
    t.forme('Z', ZT + ET, ZT, vis_plateau + [('c', sx * 49, 0, D_M3) for sx in (1, -1)], CUT, 'Passages M3')
    t.forme('Z', ZT + ET, ZT + ET - 1.8, [('c', sx * 54.5, sy * 26, 6.4) for sx, sy in S4], CUT, 'Lamages M3')
    t.forme('Z', ZT + ET, ZT, [('c', x, y, D_M3) for x in range(-40, 41, 10) for y in (-30, -20, 20, 30)], CUT, 'Grille M3 pas 10')
    peindre(t, blanc); pieces['toit'] = t

    ZH = ZT + ET
    h = Piece(root, '07 Poignee TPU')
    h.forme('Y', -9, 9, [('p', [(-56, ZH), (-34, ZH), (-34, ZH + 16), (34, ZH + 16), (34, ZH), (56, ZH), (56, ZH + 4), (42, ZH + 4), (40, ZH + 6), (40, ZH + 18), (36, ZH + 22), (-36, ZH + 22), (-40, ZH + 18), (-40, ZH + 6), (-42, ZH + 4), (-56, ZH + 4)])], NEW, 'Arche')
    h.forme('Z', ZH + 4, ZH, [('c', sx * 49, 0, D_M3) for sx in (1, -1)], CUT, 'Passages M3')
    h.conge(2.0, lambda q, r: abs(q[1] - r[1]) < .01 and abs(q[2] - r[2]) < .01 and q[2] > ZH + 21, 'Confort')
    peindre(h, orange); pieces['poignee'] = h

    # ------------------------------------------------ coques
    def crochets(p, sy):
        p.forme('Y', sy * YI, sy * 34.3, [('r', sx * 43.5 - 4.5, 64.5, sx * 43.5 + 4.5, 67.0) for sx in (1, -1)], JOIN, 'Crochets bas')
        p.forme('Z', 67.0, 70.0, [('r', sx * 43.5 - 4.5, sy * 34.3, sx * 43.5 + 4.5, sy * 36.3) for sx in (1, -1)], JOIN, 'Levres des crochets')

    cav = Piece(root, '08 Coque avant')
    cav.forme('Y', -YO, -YI, [('r', -XO, 62, XO, ZT - J)], NEW, 'Panneau')
    crochets(cav, -1)
    ZUS = 157.5
    cav.forme('Y', -YI, -30.9, [('c', sx * 20.5, ZUS + sz * 8.25, 4.6) for sx, sz in S4], JOIN, 'Colonnettes HC-SR04')
    cav.forme('Y', -30.9, -30.9 - 6, [('c', sx * 20.5, ZUS + sz * 8.25, 1.7) for sx, sz in S4], CUT, 'Avant-trous M2')
    cav.forme('Y', -YO, -YI, [('c', sx * 13.15, ZUS, 16.8) for sx in (1, -1)], CUT, 'Yeux HC-SR04')
    cav.forme('Y', -YO, -YI, [('o', -42.5, 78.5, 42.5, 132.5, 6)], CUT, 'Fenetre')
    cav.forme('Y', -YO, -YI, [('c', sx * 46.3, z, D_M3) for sx in (1, -1) for z in (74.5, 136.5)] + [('c', sx * 54.5, 164, D_M3) for sx in (1, -1)], CUT, 'Passages M3')
    cav.conge(2.0, lambda q, r: abs(q[1] + YO) < .01 and abs(r[1] + YO) < .01 and abs(q[0] - r[0]) < .01 and abs(q[0]) > 62, 'Arrondi des aretes')
    try:
        pl, s = cav.plan('Y', -YO)
        sk = cav.c.sketches.add(pl)
        a = sk.modelToSketchSpace(P3(-24, -YO, 139)); b = sk.modelToSketchSpace(P3(24, -YO, 145.5))
        ti = sk.sketchTexts.createInput2('LE-GUILY', 0.6)
        ti.setAsMultiLine(adsk.core.Point3D.create(a.x, a.y, 0), adsk.core.Point3D.create(b.x, b.y, 0), adsk.core.HorizontalAlignments.CenterHorizontalAlignment, adsk.core.VerticalAlignments.MiddleVerticalAlignment, 0)
        ti.textStyle = adsk.fusion.TextStyles.TextStyleBold
        ti.isVerticalFlip = True
        tx = sk.sketchTexts.add(ti)
        ei = cav.c.features.extrudeFeatures.createInput(tx, CUT)
        ei.setDistanceExtent(False, V(0.6 * s)); ei.participantBodies = [cav.c.bRepBodies.item(0)]
        cav.c.features.extrudeFeatures.add(ei).name = 'Marquage LE-GUILY'
        sk.isLightBulbOn = False
    except Exception as e:
        LOG.append('texte : ' + str(e)[:120])
    peindre(cav, blanc); pieces['coque_avant'] = cav

    vt = Piece(root, '09 Vitre polycarbonate 2 mm')
    vt.forme('Y', -YI, -YI + 2, [('o', -49.5, 71.8, 49.5, 139.3, 3)], NEW, 'Plaque')
    vt.forme('Y', -YI, -YI + 2, [('c', sx * 46.3, z, D_M3) for sx in (1, -1) for z in (74.5, 136.5)], CUT, 'Passages M3')
    vt.forme('Y', -YI, -YI + 2, [('o', 5.3, 79, 19.3, 89, 3)], CUT, 'Ouverture USB WeAct')
    peindre(vt, fume); pieces['vitre'] = vt

    car = Piece(root, '10 Coque arriere')
    car.forme('Y', YO, YI, [('r', -XO, 62, XO, ZT - J)], NEW, 'Panneau')
    crochets(car, 1)
    car.forme('Y', YO, YI, [('r', -47, 142.5, 47, 168.5)], CUT, 'Ouverture batterie')
    car.forme('Y', YI, 34, [('r', 47, 144, 50, 168.5), ('r', -50, 144, -47, 168.5)], JOIN, 'Liaisons des portees')
    car.forme('Y', 38, 34, [('r', 40, 144, 47, 168.5), ('r', -47, 144, -40, 168.5)], JOIN, 'Portees aimantees')
    car.forme('Y', 38, 38 - 3.1, [('c', sx * 43.5, z, 6.2) for sx in (1, -1) for z in (150, 162)], CUT, 'Logements aimants 6x3')
    fentes = [('o', -36, z, 36, z + 3, 1.45) for z in (76, 82, 88, 94)] + [('o', -36, z, 36, z + 3, 1.45) for z in (112, 118, 124, 130)]
    car.forme('Y', YO, YI, fentes, CUT, 'Aeration')
    car.forme('Y', YO, YI, [('c', sx * 54.5, 164, D_M3) for sx in (1, -1)], CUT, 'Passages M3')
    car.conge(2.0, lambda q, r: abs(q[1] - YO) < .01 and abs(r[1] - YO) < .01 and abs(q[0] - r[0]) < .01 and abs(q[0]) > 62, 'Arrondi des aretes')
    peindre(car, blanc); pieces['coque_arriere'] = car

    tr = Piece(root, '11 Trappe batterie')
    tr.forme('Y', YO, 38, [('r', -47 + J, 142.5 + J, 47 - J, 168.5 - J)], NEW, 'Plaque')
    tr.forme('Y', 38, 38 + 3.1, [('c', sx * 43.5, z, 6.2) for sx in (1, -1) for z in (150, 162)], CUT, 'Logements aimants 6x3')
    tr.forme('Y', YO, 38, [('o', -10, 158, 10, 164, 2.9)], CUT, 'Prise de doigt')
    peindre(tr, orange); pieces['trappe'] = tr

    # ------------------------------------------------ pare-chocs
    def parechocs(nom, sy):
        p = Piece(root, nom)
        p.forme('X', -XO, XO, [('p', [(sy * 40, 20), (sy * 43, 20), (sy * 45, 24), (sy * 45, 34), (sy * 43, 38), (sy * 43, 61.5), (sy * 40, 61.5)])], NEW, 'Poutre')
        for sx in (1, -1):
            p.forme('X', sx * (XI - 4), sx * (XI - 8), [('r', sy * 27.5, 24.5, sy * 41, 33.5)], JOIN, 'Oreille ' + ('gauche' if sx > 0 else 'droite'))
            p.forme('X', sx * (XI - 8), sx * (XI - 4), [('c', sy * 32, 29, D_M3)], CUT, 'Passage M3 ' + ('gauche' if sx > 0 else 'droite'))
        peindre(p, noir)
        return p
    pieces['pare_chocs_avant'] = parechocs('12 Pare-chocs avant TPU', -1)
    pieces['pare_chocs_arriere'] = parechocs('13 Pare-chocs arriere TPU', 1)
    LOG.append('pieces imprimees : %d' % len(pieces))

    # ------------------------------------------------ composants achetes
    im = app.importManager

    def importer(chemin, nom, m):
        occ = root.occurrences.addNewComponent(m)
        occ.component.name = nom
        o = im.createSTEPImportOptions(chemin)
        o.isViewFit = False
        im.importToTarget(o, occ.component)
        return occ

    def copie(occ, m):
        return root.occurrences.addExistingComponent(occ.component, m)
    f = lambda n: os.path.join(D3, n)
    mot = importer(f('moteur_JGB37-520_encodeur.step'), 'A1 Moteur JGB37-520 encodeur', matrice([(0, -1, 0), (-1, 0, 0), (0, 0, -1)], (XI - 1.5, 0, CM)))
    copie(mot, matrice([(0, 1, 0), (1, 0, 0), (0, 0, -1)], (-XI + 1.5, 0, CM)))
    sup = importer(f('support_moteur_37mm.step'), 'A2 Support moteur alu', matrice([(-1, 0, 0), (0, 0, -1), (0, -1, 0)], (XI, 0, CM)))
    copie(sup, matrice([(1, 0, 0), (0, 0, 1), (0, -1, 0)], (-XI, 0, CM)))
    moy = importer(f('moyeu_hex_6mm.step'), 'A3 Moyeu hexagonal', matrice([(0, -1, 0), (1, 0, 0), (0, 0, 1)], (80.3, 0, AXE)))
    copie(moy, matrice([(0, 1, 0), (-1, 0, 0), (0, 0, 1)], (-80.3, 0, AXE)))
    XR = 83.3 - 13.25
    rou = importer(f('roue_65mm.step'), 'A4 Roue 65 mm', matrice([(0, 0, 1), (1, 0, 0), (0, 1, 0)], (XR, 0, AXE)))
    copie(rou, matrice([(0, 0, -1), (-1, 0, 0), (0, 1, 0)], (-XR, 0, AXE)))
    importer(PCB_STEP, 'A5 PCB Le-Guily et modules', matrice([(1, 0, 0), (0, 1, 0), (0, 0, 1)], (-109.2454, 73.7489, Z1 + EP + 6)))
    importer(f('breadboard_400.step'), 'A6 Breadboard 400', matrice([(0, 0, 1), (1, 0, 0), (0, 1, 0)], (-0.75, 0.75, Z2 + EP)))
    importer(f('ESP32-S3_Freenove_camera.step'), 'A7 ESP32-S3 Freenove', matrice([(1, 0, 0), (0, 0, -1), (0, 1, 0)], (14, 0, Z2 + EP + 10.35 + 4.05)))
    importer(f('batterie_LiPo_3S_1000mAh.step'), 'A8 Batterie LiPo 3S', matrice([(1, 0, 0), (0, 1, 0), (0, 0, 1)], (-37.5, -11.2, Z3 + EP)))
    importer(f('ultrason_HC-SR04.step'), 'A9 Ultrason HC-SR04', matrice([(1, 0, 0), (0, 0, -1), (0, 1, 0)], (0, -30.9, ZUS)))
    LOG.append('composants importes')

    # ------------------------------------------------ visserie (axe local +Z = du bout vers la tete, z=0 sous tete)
    def filetage(p, face, desig, interne, modele):
        try:
            th = p.c.features.threadFeatures
            info = th.createThreadInfo(interne, 'ISO Metric profile', desig, '6H' if interne else '6g')
            col = adsk.core.ObjectCollection.create(); col.add(face)
            i = th.createInput(col, info)
            i.isModeled = modele
            i.isFullLength = True
            th.add(i)
        except Exception as e:
            LOG.append('filetage %s : %s' % (desig, str(e)[:100]))

    def cyl(p, d):
        for fa in p.c.bRepBodies.item(0).faces:
            g = fa.geometry
            if g.surfaceType == adsk.core.SurfaceTypes.CylinderSurfaceType and abs(g.radius * 20 - d) < .01:
                return fa

    def vis(nom, d, desig, L, dt, ht, cle, liste, teint=acier):
        p = Piece(root, nom, place(liste[0]))
        p.forme('Z', 0, -L, [('c', 0, 0, d)], NEW, 'Tige')
        p.forme('Z', 0, ht, [('c', 0, 0, dt)], JOIN, 'Tete')
        if cle:
            r = cle / math.sqrt(3)
            p.forme('Z', ht, ht * .45, [('p', [(r * math.cos(math.radians(60 * k)), r * math.sin(math.radians(60 * k))) for k in range(6)])], CUT, 'Empreinte')
        filetage(p, cyl(p, d), desig, False, True)
        peindre(p, teint)
        poser(p, liste)

    def bague(nom, de, di, H, desig, liste, hexa=False, teint=laiton):
        p = Piece(root, nom, place(liste[0]))
        if hexa:
            r = de / math.sqrt(3)
            p.forme('Z', 0, -H, [('p', [(r * math.cos(math.radians(60 * k)), r * math.sin(math.radians(60 * k))) for k in range(6)])], NEW, 'Corps')
        else:
            p.forme('Z', 0, -H, [('c', 0, 0, de)], NEW, 'Corps')
        p.forme('Z', 0, -H, [('c', 0, 0, di)], CUT, 'Alesage')
        filetage(p, cyl(p, di), desig, True, False)
        peindre(p, teint)
        poser(p, liste)

    M = {'+Z': [(1, 0, 0), (0, 1, 0), (0, 0, 1)], '-Z': [(1, 0, 0), (0, -1, 0), (0, 0, -1)],
         '+X': [(0, 0, 1), (0, 1, 0), (-1, 0, 0)], '-X': [(0, 0, -1), (0, 1, 0), (1, 0, 0)],
         '+Y': [(1, 0, 0), (0, 0, 1), (0, -1, 0)], '-Y': [(1, 0, 0), (0, 0, -1), (0, 1, 0)]}
    compte = {}

    def place(q):
        return matrice(M[q[0]], q[1:])

    def poser(p, liste):
        """liste : (direction de la tete, x, y, z)."""
        for q in liste[1:]:
            root.occurrences.addExistingComponent(p.c, place(q))
        compte[p.c.name] = len(liste)

    vis('V1 Vis M3x8 ISO 7380', 3, 'M3x0.5', 8, 5.7, 1.65, 2, [('+Z', sx * 54.5, sy * 26, z + EP) for z in (Z1, Z2, Z3) for sx, sy in S4]
          + [('+Z', sx * 54.5, sy * 26, ZT + ET - 1.8) for sx, sy in S4]
          + [('+Z', sx * x, sy * 15, Z1 + EP) for x in (49.5, 25.5) for sx, sy in S4]
          + [('-Y', sx * 46.3, -YO, z) for sx in (1, -1) for z in (74.5, 136.5)]
          + [('-X' if sx > 0 else '+X', sx * (XI - 8), sy * 32, 29) for sx, sy in S4])
    vis('V2 Vis M3x12 ISO 7380', 3, 'M3x0.5', 12, 5.7, 1.65, 2, [('+Z', sx * 49, 0, ZH + 4) for sx in (1, -1)])
    vis('V3 Molette M3x8', 3, 'M3x0.5', 8, 10, 4, 0, [('+Y' if sy > 0 else '-Y', sx * 54.5, sy * YO, 164) for sx, sy in S4], orange)
    vis('V4 Vis M2,5x6 ISO 7380', 2.5, 'M2.5x0.45', 6, 4.7, 1.4, 1.5, [('+Z', sx * PCBX, sy * PCBY, Z1 + EP + 6 + 1.56) for sx, sy in S4])
    vis('V5 Vis M2x6', 2, 'M2x0.4', 6, 3.8, 1.3, 1.3, [('+Y', sx * 20.5, -30.9 + 1.54, ZUS + sz * 8.25) for sx, sz in S4])
    vis('V6 Vis M3x5 du kit moteur', 3, 'M3x0.5', 5, 5.5, 2, 0,
          [('+X' if sx > 0 else '-X', sx * XI, 15.5 * math.cos(math.radians(60 * k)), CM + 15.5 * math.sin(math.radians(60 * k))) for sx in (1, -1) for k in range(6)])
    bague('V7 Insert laiton M3x5,7', 4, 2.5, 5.7, 'M3x0.5',
          [('+Z', sx * 54.5, sy * 26, z) for z in (Z1, Z2, Z3, ZT) for sx, sy in S4]
          + [('+Y' if sy > 0 else '-Y', sx * 54.5, sy * YI, 164) for sx, sy in S4]
          + [('-X' if sx > 0 else '+X', sx * (XI - 4), sy * 32, 29) for sx, sy in S4])
    bague('V8 Insert laiton M2,5x5,7', 4, 2.05, 5.7, 'M2.5x0.45', [('+Z', sx * PCBX, sy * PCBY, Z1 + EP + 6) for sx, sy in S4])
    bague('V9 Ecrou M3 ISO 4032', 5.5, 2.5, 2.4, 'M3x0.5',
          [('+Z', sx * x, sy * 15, Z1 - 1.5) for x in (49.5, 25.5) for sx, sy in S4]
          + [('+Y', sx * 46.3, -YI + 2 + 2.4, z) for sx in (1, -1) for z in (74.5, 136.5)]
          + [('+Z', sx * 49, 0, ZT) for sx in (1, -1)], True, acier)
    la = [('+Y', sx * 43.5, y, z) for y in (38, 41) for sx in (1, -1) for z in (150, 162)]
    aim = Piece(root, 'V10 Aimant neodyme 6x3', place(la[0]))
    aim.forme('Z', 0, -3, [('c', 0, 0, 6)], NEW, 'Disque'); peindre(aim, acier)
    poser(aim, la)
    LOG.append('visserie : ' + json.dumps(compte, ensure_ascii=False))

    # ------------------------------------------------ controle : encombrement, volumes
    infos = {}
    for k, p in pieces.items():
        bb = p.c.boundingBox
        infos[k] = {'corps': p.c.bRepBodies.count, 'vol_cm3': round(sum(b.volume for b in p.c.bRepBodies), 2),
                    'dim': [round((bb.maxPoint.x - bb.minPoint.x) * 10, 1), round((bb.maxPoint.y - bb.minPoint.y) * 10, 1), round((bb.maxPoint.z - bb.minPoint.z) * 10, 1)],
                    'cdg': [round(v * 10, 1) for v in (lambda q: (q.x, q.y, q.z))(p.c.physicalProperties.centerOfMass)]}
    for occ in root.occurrences:
        bb = occ.boundingBox
        infos.setdefault('occ', []).append([occ.name] + [round(v * 10, 1) for v in (bb.minPoint.x, bb.maxPoint.x, bb.minPoint.y, bb.maxPoint.y, bb.minPoint.z, bb.maxPoint.z)])
    json.dump(infos, open(os.path.join(ICI, 'controle.json'), 'w'), indent=1, ensure_ascii=False)


PROD = os.path.join(MECA, 'production')


def finir(doc, des, root):
    """Collisions, images, fichiers d'echange et d'impression, sauvegarde."""
    # collisions entre composants differents
    col = adsk.core.ObjectCollection.create()
    for o in root.occurrences:
        col.add(o)
    try:
        inp = des.createInterferenceInput(col)
        inp.areCoincidentFacesIncluded = False
        res = des.analyzeInterference(inp)
        cumul = {}
        for r in res:
            n = []
            for e in (r.entityOne, r.entityTwo):
                o = e if e.objectType == adsk.fusion.Occurrence.classType() else getattr(e, 'assemblyContext', None)
                n.append(o.fullPathName.split('+')[0] if o else e.parentComponent.name)
            if n[0] == n[1]:
                continue
            k = ' / '.join(sorted(n))
            cumul[k] = cumul.get(k, 0) + r.interferenceBody.volume * 1000
        json.dump(cumul, open(os.path.join(ICI, 'collisions.json'), 'w'), indent=1, ensure_ascii=False)
        LOG.append('collisions : %d couples' % len(cumul))
    except Exception:
        LOG.append('collisions : ' + traceback.format_exc()[-400:])

    for d in ('STEP', 'STL', '3MF', 'images', 'plans'):
        os.makedirs(os.path.join(PROD, d), exist_ok=True)
    ex = des.exportManager

    def propre(n):
        return n.replace(' - ', '_').replace(' ', '_').replace(',', '-')
    for o in root.occurrences:
        c = o.component
        if c.name[:2].isdigit():
            n = propre(c.name)
            ex.execute(ex.createSTEPExportOptions(os.path.join(PROD, 'STEP', n + '.step'), c))
            i = ex.createSTLExportOptions(c, os.path.join(PROD, 'STL', n + '.stl'))
            i.meshRefinement = adsk.fusion.MeshRefinementSettings.MeshRefinementHigh
            i.sendToPrintUtility = False
            ex.execute(i)
    LOG.append('STEP et STL exportes')

    vp = app.activeViewport
    g = des.rootComponent

    def vue(nom, oeil, cible=(0, 0, 95), larg=26, masque=()):
        caches = []
        for o in root.occurrences:
            if any(o.component.name.startswith(m) for m in masque) and o.isLightBulbOn:
                o.isLightBulbOn = False
                caches.append(o)
        cam = vp.camera
        cam.isSmoothTransition = False
        cam.cameraType = adsk.core.CameraTypes.OrthographicCameraType
        cam.target = P3(*cible)
        k = 600 / math.sqrt(sum(q * q for q in oeil))
        cam.eye = P3(cible[0] + oeil[0] * k, cible[1] + oeil[1] * k, cible[2] + oeil[2] * k)
        cam.upVector = adsk.core.Vector3D.create(0, 1, 0) if abs(oeil[2]) > 10 * (abs(oeil[0]) + abs(oeil[1])) else adsk.core.Vector3D.create(0, 0, 1)
        cam.isFitView = True
        vp.camera = cam
        vp.fit()
        vp.refresh()
        adsk.doEvents()
        vp.saveAsImageFile(os.path.join(PROD, 'images', nom + '.png'), 1600, 1400)
        for o in caches:
            o.isLightBulbOn = True
    vue('01_avant_gauche', (0.8, -1, 0.55))
    vue('02_arriere_droite', (-0.8, 1, 0.55))
    vue('03_face', (0, -1, 0))
    vue('04_cote', (1, 0, 0))
    vue('05_dessus', (0, 0, 1))
    vue('06_dessous', (0.6, -1, -0.9))
    ouvert = ('08', '09', '01', 'A4', 'A3', 'V1 ', 'V2', 'V3', 'V5', 'V7', 'V9', 'A9')
    vue('07_interieur', (0.9, -1, 0.35), masque=ouvert)
    vue('08_interieur_arriere', (0.9, 1, 0.35), masque=('10', '11', '01', '09', 'A4', 'V'))
    eclater(des, root, vue)
    LOG.append('images faites')

    ex.execute(ex.createFusionArchiveExportOptions(os.path.join(MECA, 'Le-Guily_robot.f3d')))
    LOG.append('archive f3d faite')
    ex.execute(ex.createSTEPExportOptions(os.path.join(PROD, 'STEP', '00_Le-Guily_robot_complet.step')))
    LOG.append('STEP complet fait')
    try:
        projets = [p for p in app.data.dataProjects]
        LOG.append('projets : ' + ', '.join(p.name for p in projets))
        pr = next((p for p in projets if p.name == 'Default Project'), projets[0])
        for d in [d for d in app.documents if d != doc]:
            q = adsk.fusion.Design.cast(d.products.itemByProductType('DesignProductType'))
            if q and any(o.component.name.startswith('01 Joue') for o in q.rootComponent.occurrences):
                LOG.append('ancien passage ferme : ' + d.name)
                d.close(False)
        for q in [q for q in pr.rootFolder.dataFiles if q.name == 'Le-Guily_robot']:
            LOG.append('ancienne version supprimee : %s' % q.deleteMe())
        ok = doc.saveAs('Le-Guily_robot', pr.rootFolder, 'Robot complet', '')
        LOG.append('enregistre dans Fusion : %s %s' % (pr.name, ok))
    except Exception as e:
        LOG.append('enregistrement Fusion : ' + str(e)[:200])


def eclater(des, root, vue):
    """Vue eclatee : deplacement provisoire des composants, une image, puis retour."""
    ecart = {'01': (70, 0, 0), '02': (-70, 0, 0), '03': (0, 0, 40), '04': (0, 0, 95), '05': (0, 0, 150), '06': (0, 0, 215), '07': (0, 0, 245),
             '08': (0, -150, 0), '09': (0, -110, 0), '10': (0, 110, 0), '11': (0, 150, 0), '12': (0, -90, -20), '13': (0, 90, -20),
             'A5': (0, 0, 60), 'A6': (0, 0, 112), 'A7': (0, 0, 130), 'A8': (0, 0, 180), 'A9': (0, -90, 0)}
    lat = {'A1': 10, 'A2': 35, 'A3': 95, 'A4': 125}
    try:
        for o in root.occurrences:
            n = o.component.name.split(' ')[0]
            m = o.transform2
            t = m.translation
            d = ecart.get(n)
            if n in lat:
                d = (lat[n] if t.x > 0 else -lat[n], 0, 0)
            if d:
                m.translation = adsk.core.Vector3D.create(t.x + d[0] / 10, t.y + d[1] / 10, t.z + d[2] / 10)
                o.transform2 = m
        adsk.doEvents()
        vue('09_eclate', (0.9, -1, 0.45), cible=(0, 0, 200), masque=('V',))
        vue('10_eclate_arriere', (-0.9, 1, 0.45), cible=(0, 0, 200), masque=('V',))
        if des.snapshots.hasPendingSnapshot:
            des.snapshots.revertPendingSnapshot()
        LOG.append('vue eclatee faite')
    except Exception:
        LOG.append('eclate : ' + traceback.format_exc()[-300:])


def plans():
    """Mise en plan automatique : ensemble, nomenclature et une feuille par piece."""
    import adsk.drawing as dr
    src = next(d for d in app.documents if d.name.startswith('Le-Guily_robot') and d.isSaved and adsk.fusion.Design.cast(d.products.itemByProductType('DesignProductType')))
    LOG.append('source : %s' % src.name)
    man = dr.DrawingManager.get()
    i = man.createDrawingInput(src.dataFile, dr.DrawingCreationModes.AutomaticDrawingCreationMode)
    i.standard = dr.DrawingStandardTypes.ISODrawingStandardType
    i.units = dr.DrawingUnitTypes.MillimeterDrawingUnitType
    i.sheetSize = dr.SheetSizes.A3ISOSheetSize
    i.sheetCreationType = dr.SheetCreationTypes.FirstLevelOnlySheetCreationType
    a = i.automationPreferences
    g = a.globalPreferences
    g.isAutoDimensionEnabled = True
    g.isComponentSheetGenerated = True
    g.isMainAssemblySheetGenerated = True
    g.isSubAssemblySheetGenerated = False
    g.isAnimationSheetGenerated = False
    g.isFlatPatternSheetGenerated = False
    g.isFoldedModelSheetGenerated = False
    g.omitComponentsWithKeywords = ','.join(['A%d ' % k for k in range(1, 10)] + ['V%d ' % k for k in range(1, 11)])
    c = a.componentPreferences
    c.sheetViewPreferences.isOrthogonalViewAdded = True
    c.sheetViewPreferences.isIsometricViewAdded = True
    c.autoDimensionPreferences.isAutoDimensionEnabled = True
    c.autoDimensionPreferences.dimensionStrategyType = dr.DimensionStrategyTypes.AutomaticDimensionStrategyType
    c.drawingViewPreferences.style = dr.DrawingViewStyleTypes.VisibleAndHiddenEdgesDrawingViewStyleType
    m = a.mainAssemblyPreferences
    m.isoViewSheetPreferences.isSheetCreated = True
    m.isoViewSheetPreferences.isPartsListIncluded = True
    m.orthogonalViewSheetPreferences.isSheetCreated = True
    m.autoDimensionPreferences.isAutoDimensionEnabled = True
    d = man.createDrawing(i)
    LOG.append('plan cree : %s' % (d.name if d else None))
    LOG.append('documents : ' + ', '.join(q.name + ' ' + q.objectType for q in app.documents))
    if d and not any(q.objectType == dr.DrawingDocument.classType() for q in app.documents):
        app.documents.open(d)
    feuilles()


def feuilles():
    """Liste les feuilles du plan actif et l'exporte en PDF."""
    import adsk.drawing as dr
    doc = next(d for d in app.documents if d.objectType == dr.DrawingDocument.classType())
    doc = dr.DrawingDocument.cast(doc)
    doc.activate()
    f = doc.drawing.sheets
    for k in range(f.count):
        q = f.item(k)
        LOG.append('feuille %d : %s, %d vues' % (k + 1, q.name, q.views.count))
    e = doc.drawing.exportManager
    o = e.createPDFExportOptions(os.path.join(PROD, 'plans', 'Le-Guily_plans.pdf'))
    o.openPDF = False
    LOG.append('PDF : %s' % e.execute(o))
