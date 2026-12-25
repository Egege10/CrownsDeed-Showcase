import bpy, math, random
from mathutils import Vector, Matrix
random.seed(7)
PI = math.pi
LEVEL = globals().get("LEVEL", 1)          # 1-4: Agac Evi, Kosk, Konak, Elf Sarayi
SC = "ElfBina_Seviye%d" % LEVEL

# --- own scene only, safe to re-run
old = bpy.data.scenes.get(SC)
if old:
    for o in list(old.collection.all_objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for c in list(old.collection.children):
        bpy.data.collections.remove(c)
    scene = old
else:
    scene = bpy.data.scenes.new(SC)
if bpy.context.window:                                     # arka plan modunda pencere yok
    bpy.context.window.scene = scene
house = bpy.data.collections.new("ElfBina_Seviye%d_Model" % LEVEL)
stage = bpy.data.collections.new("ElfBina_Seviye%d_Sahne" % LEVEL)
scene.collection.children.link(house)
scene.collection.children.link(stage)


# --- materials
def mat(name, col, rough=.8, metal=0, emit=0):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    c = (*col, 1)
    b.inputs['Base Color'].default_value = c
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    b.inputs['Emission Color'].default_value = c
    b.inputs['Emission Strength'].default_value = emit
    m.diffuse_color = c
    return m


# --- palet: Unreal'daki T_ElfBina_Palet (8x4) ile ayni renkler.
# anahtar: (hucre x, hucre y [alttan], sRGB, doku miktari 0-1)
# Doku miktari PNG alfasina yazilir; M_ElfBina_Govde ahsap/tas damarini bununla karar.
# Koyu masal paleti: koyu ahsap #2B1D14, eskimis altin #B8893B, krem parsomen #E9DDBF, is siyahi #14100C.
PALET = {
    'moss':   (0, 0, '#4F5A30', .45),
    'bark2':  (1, 0, '#4A3322', 1.0),
    'bark1':  (2, 0, '#2B1D14', 1.0),
    'bark3':  (3, 0, '#6B4D33', 1.0),
    'door':   (4, 0, '#5C3A22', .8),
    'doord':  (5, 0, '#14100C', .35),
    'frame':  (6, 0, '#7D5D3D', .8),
    'gold':   (7, 0, '#B8893B', 0),
    'glow':   (0, 1, '#F5A043', 0),
    'magic':  (1, 1, '#4CC2B0', 0),
    'stone':  (2, 1, '#6E665A', 1.0),
    'leaf2':  (3, 1, '#3D6238', .3),
    'leaf3':  (4, 1, '#6A8445', .3),
    'leaf1':  (5, 1, '#243F2B', .3),
    'leafg':  (6, 1, '#C9963F', .15),
    'stem':   (7, 1, '#E9DDBF', .35),
    'cap':    (0, 2, '#3F7F95', 0),
    'banner': (1, 2, '#DA3F30', 0),   # onizlemede kirmizi; Unreal oyuncu rengine boyar
    'pale':   (2, 2, '#D2C4A5', .7),
}


def lin(hexcol):
    """sRGB onaltilik -> dogrusal renk (Blender malzemesi icin)."""
    c = [int(hexcol[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return tuple(v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4 for v in c)


def palet_yaz(path):
    """PALET'i 8x4 PNG olarak yazar (sRGB renk, alfa = doku miktari)."""
    im = bpy.data.images.new("T_ElfBina_Palet", 8, 4, alpha=True)
    px = [0.0, 0.0, 0.0, 1.0] * 32
    for x, y, hexcol, doku in PALET.values():
        i = (y * 8 + x) * 4
        # alfa 0 olmasin: Unreal PNG iceri alirken tam saydam pikselin rengini dolduruyor
        px[i:i + 4] = [int(hexcol[k:k + 2], 16) / 255 for k in (1, 3, 5)] + [max(doku, .02)]
    im.pixels = px
    im.filepath_raw = path
    im.file_format = 'PNG'
    im.save()
    bpy.data.images.remove(im)


def pmat(name, key, rough=.8, metal=0, emit=0):
    return mat(name, lin(PALET[key][2]), rough, metal, emit)


MATS = {
    'bark1': pmat('M_Elf_KabukKoyu', 'bark1'),
    'bark2': pmat('M_Elf_Kabuk', 'bark2'),
    'bark3': pmat('M_Elf_KabukAcik', 'bark3'),
    'moss': pmat('M_Elf_Yosun', 'moss', .95),
    'leaf1': pmat('M_Elf_YaprakKoyu', 'leaf1', .6),
    'leaf2': pmat('M_Elf_Yaprak', 'leaf2', .55),
    'leaf3': pmat('M_Elf_YaprakAcik', 'leaf3', .5),
    'leafg': pmat('M_Elf_YaprakAltin', 'leafg', .5),
    'door': pmat('M_Elf_Kapi', 'door', .6),
    'doord': pmat('M_Elf_KapiKoyu', 'doord', .8),
    'frame': pmat('M_Elf_Cerceve', 'frame', .55),
    'gold': pmat('M_Elf_Altin', 'gold', .35, .45),
    'glow': pmat('M_Elf_PencereIsik', 'glow', .4, 0, .85),
    'magic': pmat('M_Elf_Isilti', 'magic', .3, 0, 3.2),
    'cap': pmat('M_Elf_Mantar', 'cap', .4, 0, .22),
    'stem': pmat('M_Elf_MantarSap', 'stem', .8),
    'stone': pmat('M_Elf_Tas', 'stone', .9),
    'grass': mat('M_Elf_Cim', (.050, .145, .035), .95),     # yalniz sunum sahnesi, palette yok
    'soil': mat('M_Elf_Toprak', (.075, .040, .024), 1),
    'banner': pmat('M_Elf_Sancak', 'banner', .7),
    'pale': pmat('M_Elf_Ak', 'pale', .6),
}
PALET_PNG = globals().get("PALET_PNG")                     # verilirse paleti PNG olarak yaz
if PALET_PNG:
    palet_yaz(PALET_PNG)


class Build:
    def __init__(s):
        s.v, s.f, s.m = [], [], []

    def add(s, vs, fs, ms, mx=None):
        k = len(s.v)
        s.v += [tuple(mx @ Vector(p)) if mx else tuple(p) for p in vs]
        s.f += [tuple(i + k for i in f) for f in fs]
        s.m += [ms] * len(fs) if isinstance(ms, str) else ms

    def make(s, name, coll=house, moss=False):
        me = bpy.data.meshes.new(name)
        me.from_pydata(s.v, [], s.f)
        me.update()
        ms = list(s.m)
        if moss:
            for p in me.polygons:
                if ms[p.index].startswith('bark') and p.normal.z > .62 and random.random() < .8:
                    ms[p.index] = 'moss'
        used = sorted(set(ms))
        for u in used:
            me.materials.append(MATS[u])
        for p in me.polygons:
            p.material_index = used.index(ms[p.index])
        o = bpy.data.objects.new(name, me)
        coll.objects.link(o)
        return o


def frame(p, n, up):
    """Matrix: local z = n, local y ~ up."""
    n = Vector(n).normalized()
    x = Vector(up).cross(n).normalized()
    y = n.cross(x)
    m = Matrix((x, y, n)).transposed().to_4x4()
    m.translation = p
    return m


def tube(b, pts, rad, sides, ms, cap=True, lump=0):
    pts = [Vector(p) for p in pts]
    vs, fs = [], []
    ref = Vector((.13, .21, 1)).normalized()
    if abs((pts[-1] - pts[0]).normalized().dot(ref)) > .9:
        ref = Vector((1, .2, .1)).normalized()
    for i, p in enumerate(pts):
        d = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        x = ref.cross(d).normalized()
        y = d.cross(x)
        for j in range(sides):
            a = 2 * PI * j / sides
            r = rad[i] * (1 + lump * math.cos(3 * a + i * .6))
            vs.append(p + (x * math.cos(a) + y * math.sin(a)) * r)
    for i in range(len(pts) - 1):
        for j in range(sides):
            k = (j + 1) % sides
            fs.append((i * sides + j, i * sides + k, (i + 1) * sides + k, (i + 1) * sides + j))
    if cap:
        fs += [tuple(reversed(range(sides))), tuple(range(len(vs) - sides, len(vs)))]
    b.add(vs, fs, [random.choice(ms) for _ in fs] if isinstance(ms, (list, tuple)) else ms)


def bez(a, c, d, n):
    a, c, d = map(Vector, (a, c, d))
    return [a * (1 - t) ** 2 + c * 2 * t * (1 - t) + d * t * t for t in (i / (n - 1) for i in range(n))]


def leaf(b, mx, L, W, droop, m, rows=4):
    vs, fs = [(0, 0, 0)], []
    for i in range(1, rows):
        t = i / rows
        w = W * math.sin(PI * t ** .72)
        z = -droop * t * t
        vs += [(-w, L * t, z - w * .30), (0, L * t, z), (w, L * t, z - w * .30)]
    vs.append((0, L, -droop))
    fs += [(0, 2, 1), (0, 3, 2)]
    for i in range(rows - 2):
        k = 1 + i * 3
        fs += [(k, k + 1, k + 4, k + 3), (k + 1, k + 2, k + 5, k + 4)]
    k = len(vs) - 4
    fs += [(k, k + 1, k + 3), (k + 1, k + 2, k + 3)]
    b.add(vs, fs, m, mx)


def lathe(b, prof, n, m, mx=None):
    vs, fs = [], []
    for r, z in prof:
        vs += [(r * math.cos(2 * PI * j / n), r * math.sin(2 * PI * j / n), z) for j in range(n)]
    for i in range(len(prof) - 1):
        for j in range(n):
            k = (j + 1) % n
            fs.append((i * n + j, i * n + k, (i + 1) * n + k, (i + 1) * n + j))
    fs += [tuple(reversed(range(n))), tuple(range(len(vs) - n, len(vs)))]
    b.add(vs, fs, m, mx)


# --- trunk surface, shared by everything that sits on it
PROF = [(0, 1.02), (.12, .90), (.35, .77), (.7, .68), (1.1, .60), (1.5, .545), (1.9, .54), (2.2, .60), (2.45, .72), (2.7, .62)]


def prof(z):
    for (a, ra), (c, rc) in zip(PROF, PROF[1:]):
        if z <= c:
            t = (z - a) / (c - a)
            return ra + (rc - ra) * t
    return PROF[-1][1]


def centre(z):
    return Vector((.15 * math.sin(z * 1.25), .08 * math.sin(z * .9), z))


def ridge(a, z):
    return .085 * math.cos(6 * a + .9 * z) + .045 * math.cos(11 * a + 1.3 * z + 1)


def surf(a, z, off=0):
    flare = .30 * math.exp(-z / .20) * max(0, math.cos(3.5 * a + .4)) ** 2
    r = prof(z) * (1 + ridge(a, z) + flare) + off
    return centre(z) + Vector((math.cos(a) * r, math.sin(a) * r, 0))


# --- TRUNK
b = Build()
N, K = 52, 20
vs, fs, ms = [], [], []
for i in range(K + 1):
    z = 2.7 * (i / K) ** 1.12
    for j in range(N):
        a = 2 * PI * j / N
        p = surf(a, z)
        if abs(p.x) < .37 and p.y < 0 and z < 1.2:      # flat bed for the door
            p.y = max(p.y, -.66)
        vs.append(p)
for i in range(K):
    for j in range(N):
        k = (j + 1) % N
        fs.append((i * N + j, i * N + k, (i + 1) * N + k, (i + 1) * N + j))
        h = ridge(2 * PI * (j + .5) / N, 2.7 * i / K) + random.uniform(-.008, .008)
        ms.append('bark3' if h > .045 else 'bark1' if h < -.045 else 'bark2')
fs.append(tuple(range(K * N, K * N + N)))
ms.append('bark1')
b.add(vs, fs, ms)
# roots
for deg, L in [(-38, .95), (-8, .70), (28, .95), (66, .75), (104, .95), (146, .80), (184, .95), (222, .85)]:
    a = math.radians(deg)
    d = Vector((math.cos(a), math.sin(a), 0))
    s = Vector((-d.y, d.x, 0)) * random.uniform(-.25, .25)
    p = bez(d * .50 + Vector((0, 0, .36)), d * .98 + Vector((0, 0, .17)), d * (.72 + L * .8) + s + Vector((0, 0, -.03)), 8)
    tube(b, p, [.21, .19, .16, .135, .11, .08, .05, .015], 9, 'bark2', lump=.12)
# branches carrying the crown
BLOBS = [((.05, .05, 3.25), .95), ((-.92, .02, 2.92), .62), ((.98, .10, 3.02), .64), ((.10, .80, 2.95), .62),
         ((-.40, -.58, 2.98), .52), ((.50, -.54, 3.10), .52), ((-.02, .02, 3.86), .58), ((.10, .02, 4.28), .34), ((.24, .02, 4.56), .17)]
if LEVEL >= 3:                                             # daha dolgun ve uzun tac
    BLOBS += [((-.52, .42, 3.52), .40), ((.50, -.18, 3.68), .40), ((.05, .30, 4.62), .26), ((.12, .05, 5.02), .16)]
for (x, y, z), r in BLOBS[1:6]:
    c = centre(2.15)
    tube(b, bez(c, (x * .55, y * .55, 2.35), (x, y, z), 6), [.24, .19, .15, .12, .09, .05], 7, ['bark1', 'bark2', 'bark3'], lump=.08)
# lantern branches
HOOKS = []
for a0, tip in [(-.35, (1.22, -.62, 2.10)), (PI + .42, (-1.16, -.62, 1.86))]:
    s = surf(a0, 1.72, -.1)
    tube(b, bez(s, (tip[0] * .85, tip[1] * .7, 1.72), tip, 7), [.10, .085, .07, .055, .045, .035, .02], 6, ['bark2', 'bark3'], lump=.08)
    HOOKS.append(Vector(tip))
b.make("SM_ElfEvi_Govde", moss=True)


# --- pointed arch pieces
def arch(w, s, h, n=7):
    L = [(-w, 0)] + [tuple(p)[:2] for p in bez((-w, s, 0), (-w * .92, s + (h - s) * .62, 0), (0, h, 0), n)]
    return L + [(-x, y) for x, y in reversed(L[:-1])]


def plate(b, pts, z0, z1, m, mx):
    n = len(pts)
    vs = [(x, y, z0) for x, y in pts] + [(x, y, z1) for x, y in pts]
    ar = sum(pts[i][0] * pts[(i + 1) % n][1] - pts[(i + 1) % n][0] * pts[i][1] for i in range(n))
    o = list(range(n)) if ar > 0 else list(reversed(range(n)))
    fs = [tuple(reversed(o)), tuple(i + n for i in o)]
    fs += [(o[i], o[(i + 1) % n], o[(i + 1) % n] + n, o[i] + n) for i in range(n)]
    b.add(vs, fs, m, mx)


def ring(b, inner, outer, z0, z1, m, mx, closed=False):
    n = len(inner)
    vs = [(*p, z) for z in (z0, z1) for p in inner] + [(*p, z) for z in (z0, z1) for p in outer]
    fs = []
    for i in range(n if closed else n - 1):
        k = (i + 1) % n
        fs += [(i + n, k + n, k + 3 * n, i + 3 * n), (i, i + 2 * n, k + 2 * n, k),
               (i, k, k + n, i + n), (i + 2 * n, i + 3 * n, k + 3 * n, k + 2 * n)]
    ar = sum(inner[i][0] * inner[(i + 1) % n][1] - inner[(i + 1) % n][0] * inner[i][1] for i in range(n))
    b.add(vs, [tuple(reversed(f)) for f in fs] if ar > 0 else fs, m, mx)


# --- DOOR (local x right, y up, z out of the trunk)
b = Build()
D = frame((0, -.66, .06), (0, -1, 0), (0, 0, 1))
plate(b, arch(.27, .58, .98), -.05, .07, 'door', D)
for x in (-.135, 0, .135):
    plate(b, [(x - .008, .02), (x + .008, .02), (x + .008, .80 - abs(x)), (x - .008, .80 - abs(x))], .07, .076, 'doord', D)
ring(b, arch(.265, .58, .975), arch(.355, .60, 1.12), -.12, .17, 'frame', D)
ring(b, arch(.350, .60, 1.112), arch(.385, .61, 1.165), -.10, .12, 'gold', D)
for y in (.20, .52):
    plate(b, [(-.26, y - .022), (.06, y - .012), (.11, y), (.06, y + .012), (-.26, y + .022)], .07, .088, 'gold', D)
win = [(0, .60), (.058, .70), (0, .83), (-.058, .70)]
plate(b, win, .07, .088, 'glow', D)
ring(b, win, [(x * 1.45, .705 + (y - .705) * 1.28) for x, y in win], .07, .10, 'gold', D, True)
lathe(b, [(.012, -.03), (.034, -.015), (.034, .015), (.012, .03)], 8, 'gold', D @ Matrix.Translation((.19, .40, .105)))
gem = D @ Matrix.Translation((0, 1.17, .10))
lathe(b, [(.004, -.085), (.055, 0), (.004, .085)], 6, 'magic', gem @ Matrix.Rotation(-PI / 2, 4, 'X'))
# threshold and stepping stones
for y, r, sx in [(-.93, .37, 1), (-1.28, .25, 1.15), (-1.60, .22, 1.2)]:
    o = random.uniform(0, 1)
    pts = [(sx * r * random.uniform(.88, 1.08) * math.cos(o + 2 * PI * i / 8), .68 * r * random.uniform(.9, 1.1) * math.sin(o + 2 * PI * i / 8)) for i in range(8)]
    top = .075 if y > -1 else .05
    plate(b, pts, -.02, top, 'stone', Matrix.Translation((random.uniform(-.05, .05) if y < -1 else 0, y, 0)))


# --- WINDOWS
def window(deg, z, w, h):
    a = math.radians(deg)
    p = surf(a, z)
    n = Vector((math.cos(a), math.sin(a), 0))
    m = frame(p + n * .015, n, (0, 0, 1))
    q = [(w * math.sin(t) * (1 - .18 * math.cos(t)), -h * math.cos(t) * (1.12 if math.cos(t) < -.9 else 1)) for t in (2 * PI * i / 14 for i in range(14))]
    plate(b, q, -.12, .035, 'glow', m)
    ring(b, q, [(x * 1.34, y * 1.26) for x, y in q], -.14, .085, 'frame', m, True)
    ring(b, [(x * 1.31, y * 1.235) for x, y in q], [(x * 1.45, y * 1.36) for x, y in q], -.12, .06, 'gold', m, True)
    plate(b, [(-.010, -h), (.010, -h), (.010, h), (-.010, h)], .03, .052, 'doord', m)
    plate(b, [(-w, -.010), (w, -.010), (w, .010), (-w, .010)], .03, .052, 'doord', m)
    for s in (-1, 0, 1):                                   # little leaf hood
        d = (n * .9 + Vector((-n.y, n.x, 0)) * s * .75 + Vector((0, 0, -.12))).normalized()
        leaf(b, frame(p + Vector((0, 0, h * 1.32)) + n * .0, Vector((0, 0, 1)) + n * .25, d), .27, .075, .08, 'leaf3' if s == 0 else 'leaf2')


window(-124, 1.62, .105, .165)
window(-42, 1.30, .105, .165)
window(-82, 2.06, .080, .115)
window(60, 1.35, .105, .165)
b.make("SM_ElfEvi_KapiPencere")

# --- CROWN
b = Build()
GA = PI * (3 - math.sqrt(5))
for (x, y, z), r in BLOBS:
    c = Vector((x, y, z))
    lathe(b, [(r * .80 * math.sin(PI * t), -r * .62 * math.cos(PI * t)) for t in (.02, .2, .38, .55, .72, .88, .98)], 10, 'leaf1', Matrix.Translation(c))
    n = int(185 * r * r + 30)
    for i in range(n):
        q = 1 - 2 * (i + .5) / n
        if q < -.72:
            continue
        s = math.sqrt(1 - q * q)
        a = GA * i
        o = Vector((math.cos(a) * s, math.sin(a) * s, q))
        p = c + Vector((o.x * r * .80, o.y * r * .80, o.z * r * .64))
        down = Vector((0, 0, -1)) - o * (-o.z)
        if down.length < .25:
            down = Vector((math.cos(a), math.sin(a), 0))
        d = (down.normalized() + o * .62 + Vector([random.uniform(-.28, .28) for _ in range(3)])).normalized()
        h = p.z + random.uniform(-.28, .28)
        m = 'leafg' if random.random() < .055 else 'leaf3' if h > 3.38 else 'leaf2' if h > 2.86 else 'leaf1'
        L = random.uniform(.24, .34) * (1 if r > .4 else .72)
        leaf(b, frame(p, o + Vector((0, 0, .35)), d), L, L * .33, L * .26, m, 3)
# leaf awning over the door
for s, L, m in [(-2, .50, 'leaf2'), (2, .50, 'leaf2'), (-1, .58, 'leaf3'), (1, .58, 'leaf3'), (0, .60, 'leafg')]:
    d = Vector((s * .52, -1, .10 - abs(s) * .20)).normalized()
    leaf(b, frame((s * .085, -.50, 1.56 - abs(s) * .045), Vector((s * .10, -.22, 1)), d), L, .145, .17, m, 6)
# vine
pts = []
for i in range(56):
    t = i / 55
    pts.append(surf(math.radians(-20 + 470 * t), .36 + 2.08 * t, .028))
tube(b, pts, [.036 - .016 * i / 55 for i in range(56)], 5, 'leaf2')
for i in range(2, 54, 2):
    n = (pts[i] - centre(pts[i].z)).normalized()
    for s in (-1, 1):
        leaf(b, frame(pts[i], n, Vector((0, 0, .5 * s - .1)) + n.cross(Vector((0, 0, 1))) * .5 + n * .25), .20, .06, .03, random.choice(['leaf2', 'leaf3']), 3)
b.make("SM_ElfEvi_Yapraklar")

# --- PROPS: lanterns, mushrooms, grass
b = Build()
LAMPS = []
for h in HOOKS:
    tube(b, [h, h - Vector((0, 0, .20))], [.009, .009], 4, 'gold')
    c = h - Vector((0, 0, .34))
    T = Matrix.Translation(c)
    lathe(b, [(.004, .15), (.06, .105), (.105, .085), (.085, .07)], 6, 'gold', T)
    lathe(b, [(.045, -.085), (.078, 0), (.052, .075)], 6, 'magic', T)
    lathe(b, [(.004, -.15), (.05, -.10), (.062, -.08)], 6, 'gold', T)
    LAMPS.append(c)
for x, y, s in [(-.92, -.92, 1.15), (-1.10, -.80, .75), (-.80, -1.10, .6), (.86, -1.06, .9), (1.04, -.95, .6), (1.30, .35, .9), (-1.32, .42, .8), (.25, 1.42, .9)]:
    T = Matrix.Translation((x, y, 0)) @ Matrix.Rotation(random.uniform(-.16, .16), 4, 'Y') @ Matrix.Scale(s, 4)
    lathe(b, [(.048, -.03), (.036, .10), (.032, .20)], 7, 'stem', T)
    lathe(b, [(.10, .175), (.155, .185), (.145, .235), (.095, .285), (.02, .31)], 9, 'cap', T)
    for i in range(5):
        a = i * 2 * PI / 5 + x
        n = Vector((math.cos(a) * .8, math.sin(a) * .8, .75))
        lathe(b, [(.020, 0), (.012, .010)], 6, 'magic', T @ frame(Vector((math.cos(a) * .118, math.sin(a) * .118, .262)), n, (0, 0, 1)))
for i in range(46):
    a, r = random.uniform(0, 2 * PI), random.uniform(1.15, 1.72)
    p = Vector((math.cos(a) * r, math.sin(a) * r, 0))
    if abs(p.x) < .34 and p.y < 0:
        continue
    for j in range(4):
        d = Vector((random.uniform(-.5, .5), random.uniform(-.5, .5), 1))
        leaf(b, frame(p, Vector((random.uniform(-1, 1), random.uniform(-1, 1), .1)), d), random.uniform(.12, .22), .018, .03, random.choice(['moss', 'leaf2', 'leaf3']), 3)
b.make("SM_ElfEvi_Detaylar")

# --- SEVIYE EKLERI (her seviye oncekilerin ustune eklenir)
def leaf_cone(b, c, r0, z0, z1, n):
    """Koni bicimli yaprak cati: govde + ustune serpistirilmis yapraklar."""
    lathe(b, [(r0, z0), (r0 * .55, z0 + (z1 - z0) * .55), (.02, z1)], 12, 'leaf1', Matrix.Translation(c))
    for i in range(n):
        t = (i + .5) / n
        a = GA * i * 3.1
        rr = r0 * (1 - t * .92) + .02
        p = c + Vector((math.cos(a) * rr, math.sin(a) * rr, z0 + (z1 - z0) * t))
        o = Vector((math.cos(a), math.sin(a), .55)).normalized()
        d = (Vector((math.cos(a), math.sin(a), -1.1)) + Vector([random.uniform(-.2, .2) for _ in range(3)])).normalized()
        L = random.uniform(.24, .32) * (1.1 - t * .5)
        leaf(b, frame(p, o, d), L, L * .34, L * .22, 'leafg' if random.random() < .06 else random.choice(['leaf2', 'leaf3']), 3)


def round_window(b, p, n, w, h, m='glow'):
    mx = frame(p, n, (0, 0, 1))
    q = [(w * math.sin(t), -h * math.cos(t)) for t in (2 * PI * i / 12 for i in range(12))]
    plate(b, q, -.06, .03, m, mx)
    ring(b, q, [(x * 1.35, y * 1.28) for x, y in q], -.07, .06, 'gold', mx, True)


def pod(b, deg, dist, deck_z, h, r):
    """Dalin ucunda kucuk agac kosku: guverte, yumurta govde, yaprak cati, pencere, fener."""
    a = math.radians(deg)
    d = Vector((math.cos(a), math.sin(a), 0))
    c = Vector((d.x * dist, d.y * dist, deck_z))
    s = surf(a, deck_z - .35, -.05)                       # tasiyici dal
    tube(b, bez(s, (s + c) / 2 + Vector((0, 0, -.12)), c + Vector((0, 0, -.06)), 7), [.17, .15, .13, .11, .09, .08, .06], 8, ['bark1', 'bark2'], lump=.1)
    lathe(b, [(r * 1.32, -.07), (r * 1.36, -.02), (r * 1.30, .01)], 16, 'frame', Matrix.Translation(c))   # guverte
    for i in range(10):                                   # korkuluk direkleri
        q = 2 * PI * i / 10
        if abs(((q - a + PI) % (2 * PI)) - PI) < .5:      # govdeye bakan taraf acik
            continue
        p0 = c + Vector((math.cos(q) * r * 1.25, math.sin(q) * r * 1.25, 0))
        tube(b, [p0, p0 + Vector((0, 0, .24))], [.018, .016], 5, 'frame')
    lathe(b, [(r * .55, 0), (r * .95, h * .22), (r, h * .48), (r * .86, h * .72), (r * .52, h * .82)], 14, 'bark2', Matrix.Translation(c))
    leaf_cone(b, c, r * 1.12, h * .70, h * 1.45, 70)
    out = Vector((-d.y, d.x, 0)) * .35 + Vector((0, -1, 0))   # pencere kameraya (-Y) donuk
    out = Vector((out.x, out.y, 0)).normalized()
    round_window(b, c + out * r * .93 + Vector((0, 0, h * .42)), out, .10, .14)
    side = Vector((-out.y, out.x, 0))
    hook = c + (out * .55 + side * .85).normalized() * r * 1.4 + Vector((0, 0, h * .80))
    tube(b, [c + Vector((0, 0, h * .75)) + out * r * .7, hook], [.025, .02], 5, 'bark2')
    T = Matrix.Translation(hook - Vector((0, 0, .26)))
    lathe(b, [(.004, .12), (.05, .085), (.085, .07), (.07, .056)], 6, 'gold', T)
    lathe(b, [(.036, -.07), (.063, 0), (.042, .06)], 6, 'magic', T)
    return c


def tower(b, deg, dist, h, r):
    """Seviye 4: ince elf kulesi, yaprak kulah, altin tepelik, isik yariklari."""
    a = math.radians(deg)
    c = Vector((math.cos(a) * dist, math.sin(a) * dist, -.02))
    lathe(b, [(r * 1.35, 0), (r * 1.2, .12), (r, .25), (r * .9, h * .6), (r * .95, h * .92), (r * 1.25, h)], 12, 'pale', Matrix.Translation(c))
    for z in (.25, h * .55, h * .92):
        lathe(b, [(r * 1.08, z - .025), (r * 1.12, z), (r * 1.08, z + .025)], 12, 'gold', Matrix.Translation(c))
    o = Vector((0, -1, 0)) * .6 + Vector((math.cos(a), math.sin(a), 0))
    o = o.normalized()
    for z in (h * .38, h * .72):
        plate(b, [(-.025, -.11), (.025, -.11), (.025, .08), (0, .12), (-.025, .08)], -.03, .01, 'glow', frame(c + o * r * .88 + Vector((0, 0, z)), o, (0, 0, 1)))
    leaf_cone(b, c, r * 1.5, h, h + r * 4.2, 26)
    top = c + Vector((0, 0, h + r * 4.2))
    lathe(b, [(.03, 0), (.05, .06), (.02, .16), (.004, .30)], 8, 'gold', Matrix.Translation(top))
    lathe(b, [(.004, -.06), (.04, 0), (.004, .07)], 6, 'magic', Matrix.Translation(top + Vector((0, 0, .36))))


def banner(b, base, pole, w, hgt):
    """Tepedeki flama: direk altin, bez oyuncu renginde (ayri malzeme)."""
    tube(b, [base, base + Vector((0, 0, pole))], [.022, .016], 6, 'gold')
    lathe(b, [(.004, -.04), (.035, 0), (.004, .05)], 6, 'gold', Matrix.Translation(base + Vector((0, 0, pole + .03))))
    top = base + Vector((0, 0, pole - .04))
    vs, fs = [], []
    for i in range(7):                                     # dalgali bez
        t = i / 6
        x = w * t
        wv = .05 * math.sin(t * PI * 1.6)
        vs += [(x, wv, -hgt * (1 - t * .55)), (x, wv, -hgt * .02 - t * hgt * .05)]
    for i in range(6):
        fs.append((i * 2, i * 2 + 2, i * 2 + 3, i * 2 + 1))   # tek yuz; Unreal'da iki yuzlu malzeme
    return vs, fs, Matrix.Translation(top)


b = Build()
TOPZ = max(z + r * .64 for (x, y, z), r in BLOBS)
if LEVEL >= 2:
    pod(b, 2, 1.42, 1.35, .85, .42)
if LEVEL >= 3:
    c2 = pod(b, 140, 1.45, 1.92, 1.0, .48)
    for i in range(15):                                   # koske cikan sarmal merdiven
        t = i / 14
        a = math.radians(-30 + 160 * t)
        z = .16 + 1.62 * t
        rad = Vector((math.cos(a), math.sin(a), 0))
        p = centre(z) + rad * 1.0
        plate(b, [(-.17, -.09), (.17, -.09), (.17, .09), (-.17, .09)], -.03, .02, 'frame', frame(p, (0, 0, 1), rad))
        tube(b, [surf(a, z - .05, -.08), p - Vector((0, 0, .02))], [.04, .03], 5, 'bark2')
if LEVEL >= 4:
    for deg in (-22, -158, 95):
        tower(b, deg, 1.85, 1.85, .16)
    cz = TOPZ - .42                                        # altin tac halkasi ve kristaller
    cc = Vector((.12, .03, cz))
    lathe(b, [(.42, -.04), (.47, 0), (.42, .05)], 18, 'gold', Matrix.Translation(cc))
    for i in range(7):
        q = 2 * PI * i / 7
        p = cc + Vector((math.cos(q) * .45, math.sin(q) * .45, .03))
        lathe(b, [(.004, 0), (.05, .07), (.004, .26 + .08 * (i % 2))], 6, 'magic', Matrix.Translation(p))
b.make("SM_ElfBina_Ekler")

b = Build()
big = LEVEL >= 4
vs, fs, mx = banner(b, Vector((.14, .03, TOPZ - .12)), .95 if big else .62, .62 if big else .34, .42 if big else .22)
b.add(vs, fs, 'banner', mx)
b.make("SM_ElfBina_Sancak")

# --- SPARKLES (separate so UE can replace them with Niagara)
b = Build()
for i in range(46):
    a = i * GA
    z = .35 + 3.55 * (i + .5) / 46
    r = random.uniform(1.05, 1.55) if z < 2.2 else random.uniform(1.30, 1.75)
    T = Matrix.Translation((math.cos(a) * r, math.sin(a) * r, z))
    s = random.choice([.6, .8, 1, 1.35])
    if i % 3:
        lathe(b, [(.002, -.020 * s), (.018 * s, 0), (.002, .020 * s)], 6, 'magic' if i % 4 else 'glow', T)
    else:                                                  # four-point star
        for R in (Matrix.Identity(4), Matrix.Rotation(PI / 2, 4, 'Y'), Matrix.Rotation(PI / 2, 4, 'X')):
            lathe(b, [(.001, -.062 * s), (.011 * s, 0), (.001, .062 * s)], 4, 'magic', T @ R)
sp = b.make("SM_ElfEvi_Isiltilar")
sp.driver_add('rotation_euler', 2).driver.expression = "frame*0.006"

# --- presentation stage (not part of the asset)
b = Build()
lathe(b, [(1.72, -.26), (1.90, -.16), (1.90, -.05)], 40, 'soil')
lathe(b, [(1.93, -.06), (1.93, -.02), (1.86, 0)], 40, 'grass')
b.make("Sahne_Zemin", stage)


def light(name, kind, loc, col, e, size=.1, aim=None):
    d = bpy.data.lights.new(name, kind)
    d.color, d.energy = col, e
    if kind == 'AREA':
        d.size = size
    elif kind == 'POINT':
        d.shadow_soft_size = size
    o = bpy.data.objects.new(name, d)
    o.location = loc
    if aim:
        o.rotation_euler = (Vector(aim) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    stage.objects.link(o)


light('Ana', 'AREA', (-4, -5, 6), (1, .86, .70), 520, 3, (0, 0, 1.6))
light('Dolgu', 'AREA', (5, -4, 2.5), (.45, .62, 1), 170, 4, (0, 0, 1.5))
light('Arka', 'AREA', (2.5, 5, 5), (.35, .95, .85), 480, 2.5, (0, 0, 2.2))
light('Kapi', 'POINT', (0, -1.15, .75), (1, .55, .18), 14, .15)
for i, c in enumerate(LAMPS):
    light('Fener%d' % i, 'POINT', c + Vector((0, -.16, 0)), (.15, .95, .85), 11, .08)
w = bpy.data.worlds.get('ElfEvi_Gece') or bpy.data.worlds.new('ElfEvi_Gece')
w.use_nodes = True
bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND')
bg.inputs[0].default_value = (.018, .030, .055, 1)
bg.inputs[1].default_value = 1
scene.world = w
cd = bpy.data.cameras.new('ElfEvi_Kamera')
cam = bpy.data.objects.new('ElfEvi_Kamera', cd)
cam.location = (2.5, -9.2, 3.6)
cam.rotation_euler = (Vector((0, 0, 2.18 + .12 * (LEVEL - 1))) - cam.location).to_track_quat('-Z', 'Y').to_euler()
cd.lens = 58 - 4 * (LEVEL - 1)
stage.objects.link(cam)
scene.camera = cam
notes = []
scene.render.engine = 'BLENDER_EEVEE'
scene.render.resolution_x, scene.render.resolution_y, scene.render.resolution_percentage = 1100, 1250, 100
try:
    scene.view_settings.look = 'AgX - Medium High Contrast'
except Exception as e:
    notes.append(str(e))
# bloom
try:
    g = bpy.data.node_groups.get('ElfEvi_Parlama')
    if g:
        bpy.data.node_groups.remove(g)
    g = bpy.data.node_groups.new('ElfEvi_Parlama', 'CompositorNodeTree')
    g.interface.new_socket('Image', in_out='OUTPUT', socket_type='NodeSocketColor')
    rl, gl, out = g.nodes.new('CompositorNodeRLayers'), g.nodes.new('CompositorNodeGlare'), g.nodes.new('NodeGroupOutput')
    rl.scene = scene
    gl.inputs['Type'].default_value = 'Bloom'
    gl.inputs['Threshold'].default_value = 1.0
    gl.inputs['Strength'].default_value = .42
    gl.inputs['Size'].default_value = .5
    g.links.new(rl.outputs['Image'], gl.inputs['Image'])
    g.links.new(gl.outputs['Image'], out.inputs[0])
    scene.compositing_node_group = g
except Exception as e:
    notes.append('bloom: ' + str(e))

scene.view_layers[0].update()
tris = {o.name: sum(len(p.vertices) - 2 for p in o.data.polygons) for o in house.objects}
pts = [o.matrix_world @ Vector(c) for o in house.objects if 'Isilti' not in o.name for c in o.bound_box]
result = {'tris': tris, 'total': sum(tris.values()), 'materials': len({m.name for o in house.objects for m in o.data.materials}),
          'size_m': [round(max(p[i] for p in pts) - min(p[i] for p in pts), 2) for i in range(3)], 'notes': notes}
