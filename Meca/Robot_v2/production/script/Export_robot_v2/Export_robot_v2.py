"""Le-Guily : exporte le robot V2 depuis Fusion 360 vers le dossier Meca/Robot_v2.

Lancer dans le document Le-Guily_robot_V2 : Utilitaires > Scripts et compléments > + > ce dossier > Exécuter.
Remet les 4 vis de la carte si elles manquent, puis écrit les STEP, les STL et 3MF orientés
pour l'impression, les images et l'archive .f3d.
Repère du robot : +X = gauche, -Y = avant, Z = haut, Z = 0 au sol. Cotes en mm.
"""
import adsk.core, adsk.fusion, json, math, os, struct, tempfile, traceback, zipfile

PROD = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
ROBOT = os.path.dirname(PROD)
RAPPORT = os.path.join(os.path.expanduser('~'), 'Downloads', 'export_robot_v2.json')
VIS_CARTE = 'V4 Vis M2,5x6 a fente'
OPS = adsk.fusion.FeatureOperations
P3 = adsk.core.Point3D.create
app = adsk.core.Application.get()
R = {'journal': []}


def noter(t):
    R['journal'].append(t)


def essai(nom, f, *a):
    """Lance une étape ; une erreur est notée sans arrêter les suivantes."""
    try:
        f(*a)
        noter('ok ' + nom)
    except Exception:
        noter('ERREUR %s : %s' % (nom, traceback.format_exc()[-600:]))
    with open(RAPPORT, 'w', encoding='utf-8') as f_rapport:
        json.dump(R, f_rapport, indent=1, ensure_ascii=False)
    adsk.doEvents()


def nom_fichier(n):
    return n.replace(' - ', '_').replace(' ', '_').replace(',', '-')


ORIENTATION = {
    '01': ((0, 0, 1), (0, 1, 0), (-1, 0, 0)), '02': ((0, 0, 1), (0, -1, 0), (1, 0, 0)),
    '07': ((1, 0, 0), (0, 0, -1), (0, 1, 0)), '08': ((1, 0, 0), (0, 0, -1), (0, 1, 0)),
    '10': ((1, 0, 0), (0, 0, 1), (0, -1, 0))}
XML = '<?xml version="1.0" encoding="UTF-8"?>\n'
OPC = 'http://schemas.openxmlformats.org/package/2006/'
TROIS_D = 'http://schemas.microsoft.com/3dmanufacturing/'


def orienter(brut, n, dossier):
    """Pose la pièce à plat sur le plateau d'impression et l'écrit en STL et en 3MF."""
    with open(brut, 'rb') as f:
        b = f.read()
    m = ORIENTATION.get(n[:2], ((1, 0, 0), (0, 1, 0), (0, 0, 1)))
    pts = []
    for k in range(struct.unpack_from('<I', b, 80)[0]):
        v = struct.unpack_from('<9f', b, 84 + 50 * k + 12)
        pts += [tuple(sum(l[j] * v[3 * i + j] for j in range(3)) for l in m) for i in range(3)]
    bas = [min(p[j] for p in pts) for j in range(3)]
    haut = [max(p[j] for p in pts) for j in range(3)]
    o = ((bas[0] + haut[0]) / 2, (bas[1] + haut[1]) / 2, bas[2])
    pts = [tuple(round(p[j] - o[j], 4) + 0.0 for j in range(3)) for p in pts]
    index, tri = {}, []
    stl = bytearray(('Le-Guily V2 ' + n).encode().ljust(80) + struct.pack('<I', len(pts) // 3))
    for k in range(0, len(pts), 3):
        stl += struct.pack('<12fH', 0, 0, 0, *pts[k], *pts[k + 1], *pts[k + 2], 0)
        t = [index.setdefault(p, len(index)) for p in pts[k:k + 3]]
        if len(set(t)) == 3:
            tri.append(t)
    with open(os.path.join(dossier, 'STL', n + '.stl'), 'wb') as f:
        f.write(stl)
    modele = (XML + '<model unit="millimeter" xml:lang="fr" xmlns="%score/2015/02"><resources><object id="1" name="%s" type="model"><mesh><vertices>' % (TROIS_D, n)
              + ''.join('<vertex x="%g" y="%g" z="%g"/>' % p for p in index) + '</vertices><triangles>'
              + ''.join('<triangle v1="%d" v2="%d" v3="%d"/>' % tuple(t) for t in tri)
              + '</triangles></mesh></object></resources><build><item objectid="1"/></build></model>')
    with zipfile.ZipFile(os.path.join(dossier, '3MF', n + '.3mf'), 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml', XML + '<Types xmlns="%scontent-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
                   '<Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>' % OPC)
        z.writestr('_rels/.rels', XML + '<Relationships xmlns="%srelationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="%s2013/01/3dmodel"/></Relationships>' % (OPC, TROIS_D))
        z.writestr('3D/3dmodel.model', modele)


def pieces(root):
    return [o for o in root.occurrences if o.component.name[:2].isdigit()]


def vis_carte(root):
    """Affiche les vis de la carte, ou les recrée si elles ont été supprimées."""
    la = [o for o in root.occurrences if o.component.name.startswith('V4')]
    if la:
        for o in la:
            o.isLightBulbOn = True
        noter('vis de la carte presentes : %d' % len(la))
        return
    val = lambda x: adsk.core.ValueInput.createByReal(x / 10.0)
    pos = []
    for sx in (1, -1):
        for sy in (1, -1):
            m = adsk.core.Matrix3D.create()
            m.translation = adsk.core.Vector3D.create(sx * 4.502, sy * 2.6756, 7.806)
            pos.append(m)
    c = root.occurrences.addNewComponent(pos[0]).component
    c.name = VIS_CARTE

    def extruder(dessin, dist, op, depart=0):
        s = c.sketches.add(c.xYConstructionPlane)
        dessin(s.sketchCurves)
        i = c.features.extrudeFeatures.createInput(s.profiles.item(0), op)
        if depart:
            i.startExtent = adsk.fusion.OffsetStartDefinition.create(val(depart))
        i.setDistanceExtent(False, val(dist))
        if c.bRepBodies.count:
            i.participantBodies = [c.bRepBodies.item(0)]
        c.features.extrudeFeatures.add(i)
        s.isVisible = False
    extruder(lambda k: k.sketchCircles.addByCenterRadius(P3(0, 0, 0), .125), -6, OPS.NewBodyFeatureOperation)
    extruder(lambda k: k.sketchCircles.addByCenterRadius(P3(0, 0, 0), .225), 1.6, OPS.JoinFeatureOperation)
    extruder(lambda k: k.sketchLines.addTwoPointRectangle(P3(-.45, -.03, 0), P3(.45, .03, 0)), .9, OPS.CutFeatureOperation, .9)
    for o in root.occurrences:
        if o.component.name.startswith('V1 ') and o.component.bRepBodies.count:
            c.bRepBodies.item(0).appearance = o.component.bRepBodies.item(0).appearance
            break
    for m in pos[1:]:
        root.occurrences.addExistingComponent(c, m)
    noter('vis de la carte recreees : 4')


def mesures(root):
    for o in root.occurrences:
        b = o.boundingBox
        R.setdefault('occ', []).append([o.name, o.isLightBulbOn] + [round(v * 10, 1) for v in (
            b.minPoint.x, b.maxPoint.x, b.minPoint.y, b.maxPoint.y, b.minPoint.z, b.maxPoint.z)])
    for o in pieces(root):
        q = o.physicalProperties
        g = q.centerOfMass
        R.setdefault('pieces', {})[o.component.name] = {
            'corps': o.component.bRepBodies.count, 'vol_cm3': round(q.volume, 2),
            'cdg': [round(v * 10, 1) for v in (g.x, g.y, g.z)]}


def collisions(des, root):
    col = adsk.core.ObjectCollection.create()
    for o in root.occurrences:
        n = o.component.name
        if n[:2].isdigit() or n[:2] in ('A1', 'A2', 'A6', 'A7', 'A8', 'A9') or n.startswith(('SG90', 'V4')):
            col.add(o)
    i = des.createInterferenceInput(col)
    i.areCoincidentFacesIncluded = False
    cumul = {}
    for r in des.analyzeInterference(i):
        n = []
        for e in (r.entityOne, r.entityTwo):
            o = e if e.objectType == adsk.fusion.Occurrence.classType() else getattr(e, 'assemblyContext', None)
            n.append(o.fullPathName.split('+')[0] if o else e.parentComponent.name)
        if n[0] != n[1]:
            k = ' / '.join(sorted(n))
            cumul[k] = round(cumul.get(k, 0) + r.interferenceBody.volume * 1000, 2)
    R['collisions_mm3'] = cumul


def exporter(des, root):
    ex = des.exportManager
    for d in ('STEP', 'STL', '3MF', 'images', 'plans'):
        os.makedirs(os.path.join(PROD, d), exist_ok=True)
    tmp = tempfile.mkdtemp()
    for o in pieces(root):
        c, n = o.component, nom_fichier(o.component.name)
        brut = os.path.join(tmp, n + '.stl')
        ex.execute(ex.createSTEPExportOptions(os.path.join(PROD, 'STEP', n + '.step'), c))
        i = ex.createSTLExportOptions(c, brut)
        i.meshRefinement = adsk.fusion.MeshRefinementSettings.MeshRefinementHigh
        i.sendToPrintUtility = False
        i.isBinaryFormat = True
        ex.execute(i)
        orienter(brut, n, PROD)


def archives(des):
    ex = des.exportManager
    ex.execute(ex.createFusionArchiveExportOptions(os.path.join(ROBOT, 'Le-Guily_robot_V2.f3d')))
    n = '00_Le-Guily_robot_complet'
    brut = os.path.join(tempfile.mkdtemp(), n + '.step')
    ex.execute(ex.createSTEPExportOptions(brut))
    with zipfile.ZipFile(os.path.join(PROD, 'STEP', n + '.zip'), 'w', zipfile.ZIP_DEFLATED) as z:
        z.write(brut, n + '.step')


def vue(root, nom, oeil, cible=(0, 0, 9.5), masque=()):
    vp = app.activeViewport
    caches = [o for o in root.occurrences if o.isLightBulbOn and o.component.name.startswith(tuple(masque))] if masque else []
    for o in caches:
        o.isLightBulbOn = False
    try:
        cam = vp.camera
        cam.isSmoothTransition = False
        cam.cameraType = adsk.core.CameraTypes.OrthographicCameraType
        cam.target = P3(*cible)
        k = 60 / math.sqrt(sum(q * q for q in oeil))
        cam.eye = P3(*[cible[j] + oeil[j] * k for j in range(3)])
        cam.upVector = adsk.core.Vector3D.create(0, 1, 0) if oeil[:2] == (0, 0) else adsk.core.Vector3D.create(0, 0, 1)
        cam.isFitView = True
        vp.camera = cam
        vp.fit()
        vp.refresh()
        adsk.doEvents()
        vp.saveAsImageFile(os.path.join(PROD, 'images', nom + '.png'), 1600, 1400)
    finally:
        for o in caches:
            o.isLightBulbOn = True


def images(root):
    app.activeViewport.visualStyle = adsk.core.VisualStyles.ShadedWithVisibleEdgesOnlyVisualStyle
    for a in (root.asBuiltJoints, root.joints):
        for j in a:
            j.isLightBulbOn = False
    vue(root, '01_avant_gauche', (0.8, -1, 0.55))
    vue(root, '02_arriere_droite', (-0.8, 1, 0.55))
    vue(root, '03_face', (0, -1, 0))
    vue(root, '04_cote_gauche', (1, 0, 0))
    vue(root, '05_dessus', (0, 0, 1))
    vue(root, '06_dessous', (0.6, -1, -0.9))
    vis = ('V1 ', 'V2', 'V5', 'V7', 'V9', 'V11')
    vue(root, '07_interieur', (0.9, -1, 0.35), masque=('08', '01', 'roue', 'A3', 'A9') + vis)
    vue(root, '08_interieur_arriere', (0.9, 1, 0.35), masque=('10', '01', 'roue', 'A3') + vis)
    vue(root, '12_cote_droit_servo', (-1, -0.55, 0.3))


def eclater(des, root):
    """Écarte les pièces, prend deux vues, puis remet chaque pièce à sa place."""
    ecart = {'01': (70, 0, 0), '02': (-70, 0, 0), '03': (0, 0, 40), '04': (0, 0, 95), '05': (0, 0, 150), '06': (0, 0, 215),
             '07': (0, 0, 245), '08': (0, -150, 0), '10': (0, 110, 0), '12': (0, -90, -20), '13': (0, 90, -20),
             'A5': (0, 0, 60), 'A6': (0, 0, 112), 'A7': (0, 0, 130), 'A8': (0, 0, 180), 'A9': (0, -90, 0)}
    lat = {'A1': 10, 'A2': 35, 'A3': 95, 'roue': 125, 'SG90': 135}
    liste = list(root.occurrences)
    avant = [o.transform2.copy() for o in liste]
    try:
        for o in liste:
            n = o.component.name.split(' ')[0]
            n = 'roue' if n.startswith('roue') else n
            d = ecart.get(n)
            if n in lat:
                b = o.boundingBox
                d = (lat[n] if b.minPoint.x + b.maxPoint.x > 0 else -lat[n], 0, 0)
            if d:
                m = avant[liste.index(o)].copy()
                t = m.translation
                m.translation = adsk.core.Vector3D.create(*[(t.x, t.y, t.z)[j] + d[j] / 10.0 for j in range(3)])
                o.transform2 = m
        adsk.doEvents()
        vue(root, '09_eclate', (0.9, -1, 0.45), (0, 0, 20), ('V',))
        vue(root, '10_eclate_arriere', (-0.9, 1, 0.45), (0, 0, 20), ('V',))
    finally:
        if des.snapshots.hasPendingSnapshot:
            des.snapshots.revertPendingSnapshot()
        for o, m in zip(liste, avant):
            if not o.transform2.isEqualTo(m):
                o.transform2 = m


def run(context):
    ui = app.userInterface
    try:
        des = adsk.fusion.Design.cast(app.activeProduct)
        if not des or 'V2' not in app.activeDocument.name.upper() or not pieces(des.rootComponent):
            ui.messageBox("Ouvre d'abord Le-Guily_robot_V2 dans l'espace Conception.")
            return
        ok = ui.messageBox('Document : %s\n\nRemettre les vis de la carte, puis exporter les pièces et les images ?\n'
                           'Fusion peut rester bloqué quelques minutes.' % app.activeDocument.name, 'Export du robot V2',
                           adsk.core.MessageBoxButtonTypes.YesNoButtonType)
        if ok != adsk.core.DialogResults.DialogYes:
            return
        des.activateRootComponent()
        root = des.rootComponent
        try:
            if des.snapshots.hasPendingSnapshot:
                des.snapshots.add()
                noter('position capturee')
        except Exception:
            noter('pas de position a capturer')
        essai('vis de la carte', vis_carte, root)
        essai('mesures', mesures, root)
        essai('pieces STEP et STL', exporter, des, root)
        essai('archives', archives, des)
        essai('images', images, root)
        essai('collisions', collisions, des, root)
        essai('enregistrement', lambda: app.activeDocument.save('Vis de la carte'))
        essai('vue eclatee', eclater, des, root)
        vue(root, '01_avant_gauche', (0.8, -1, 0.55))
        ko = [t for t in R['journal'] if t.startswith('ERREUR')]
        ui.messageBox('Export terminé.' + ('\n\n%d étape(s) en erreur, dis-le à Claude :\n%s' % (len(ko), '\n'.join(t[:120] for t in ko)) if ko else ' Tout est bon.'))
    except Exception:
        ui.messageBox('Erreur, envoie ce texte à Claude :\n\n' + traceback.format_exc())
