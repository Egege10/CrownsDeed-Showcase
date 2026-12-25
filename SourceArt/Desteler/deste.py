"""Kader ve Musibet desteleri: arka yuz dokulari, kart yigini, ad levhalari.

Kullanim (Blender 5.2, arka planda):
  blender.exe -b --factory-startup --python deste.py -- [--onizleme <klasor>] [--yalniz-kart]

Uretir (bu betigin klasorune):
  T_KartArka_Kader.png, T_KartArka_Musibet.png   1024x1600 arka yuz dokusu
      Ust 1536 satir (v 0.04..1) kart arkasi, alt 64 satir (v 0..0.04) parsomen kenar seridi.
      Alfa = 1 - metal maskesi (M_Kart: Metallic = (1 - A) * MetalMiktari).
  SM_KartDestesi.fbx            36 kartlik yigin, tek malzeme yuvasi (M_Kart), pivot taban ortasi.
  SM_Kart.fbx                   tek kart (cekme animasyonu), ayni olcu/UV/yuva, pivot kart merkezi.
  SM_DesteLevha_Kader.fbx       pirinc levha + Cinzel yazi; yuvalar Pirinc, Yazi.
  SM_DesteLevha_Musibet.fbx
  Desteler.blend
--onizleme verilirse o klasore Eevee onizlemeleri yazar.
--yalniz-kart yalniz SM_Kart.fbx uretir, diger ciktilara dokunmaz.

Eksenler: kartin uzun kenari +X (Unreal'da zar kamerasindan ileri), yazi -Y yonunde okunur
(Unreal'da zar kamerasinin sag tarafi). Olcu metre; FBX global_scale=1, apply_unit_scale=False,
FBX_SCALE_NONE (Unreal'da metre degeri santim olarak dogru cikar).
"""
import math
import os
import random
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

KLASOR = os.path.dirname(os.path.abspath(__file__))
PROJE = os.path.abspath(os.path.join(KLASOR, "..", ".."))
IKON_KLASORU = os.path.join(KLASOR, "Amblemler")  # melek-kanadi ozgun cizim (melek_kanadi.py), skull-bolt = /Game/skull-bolt
CINZEL = os.path.join(PROJE, "SourceArt", "Fontlar", "Cinzel.ttf")

# --- Olculer (metre) ---
KART_EN, KART_BOY = 2.30, 3.45          # kare yuzunden (2x3 m) biraz buyuk
KART_KALINLIK, KART_ADIM = 0.0098, 0.010
KOSE_YARICAP, KOSE_PARCA = 0.10, 3
KART_SAYISI = 36
LEVHA_EN, LEVHA_BOY, LEVHA_KALINLIK = 0.42, 2.30, 0.03

# --- Doku ---
W, H_ART, H_SERIT = 1024, 1536, 64
H = H_ART + H_SERIT
V_SERIT = H_SERIT / H                    # 0.04


def hex_renk(h):
    return np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], np.float32) / 255.0


PARSOMEN = hex_renk("#E9DDBF")
ESKI_KENAR = hex_renk("#9C8462")
DESTELER = {
    "Kader": dict(zemin=hex_renk("#1C2B4F"), cerceve=hex_renk("#B8893B"), metal=1.0, ikon="melek-kanadi.png"),
    "Musibet": dict(zemin=hex_renk("#4E1A1E"), cerceve=hex_renk("#D8CCAA"), metal=0.0, ikon="skull-bolt.png"),
}
# Levha yazisi zemin renginin duz bir noktasini kullanir (madalyon ile cerceve arasi).
YAZI_UV = (0.5, V_SERIT + (1 - V_SERIT) * 0.12)


def gurultu(rng, h, w, hy, hx):
    """hy x hx hucreli yumusak deger gurultusu, 0..1."""
    g = rng.random((hy + 2, hx + 2)).astype(np.float32)
    y = np.arange(h, dtype=np.float32) / h * hy
    x = np.arange(w, dtype=np.float32) / w * hx
    iy, ix = y.astype(int), x.astype(int)
    ty, tx = (y - iy)[:, None], (x - ix)[None, :]
    ty, tx = ty * ty * (3 - 2 * ty), tx * tx * (3 - 2 * tx)
    a = g[iy[:, None], ix[None, :]]
    b = g[iy[:, None], ix[None, :] + 1]
    c = g[iy[:, None] + 1, ix[None, :]]
    d = g[iy[:, None] + 1, ix[None, :] + 1]
    ust = a + (b - a) * tx
    return ust + (c + (d - c) * tx - ust) * ty


def ikon_maskesi(dosya, boyut):
    """Ikonu yukler, boyut x boyut maske (0..1, ust satir once) dondurur."""
    img = bpy.data.images.load(dosya)
    iw, ih = img.size
    px = np.array(img.pixels[:], np.float32).reshape(ih, iw, 4)[::-1]
    lum = px[..., :3] @ np.array([0.299, 0.587, 0.114], np.float32)
    m = px[..., 3] * (1.0 - lum)                 # siyah ikon, saydam ya da beyaz zemin
    bpy.data.images.remove(img)
    idx = (np.arange(boyut) * iw / boyut).astype(int)
    # kenar yumusatma icin 2x2 ortalama
    m2 = (m + np.roll(m, 1, 0) + np.roll(m, 1, 1) + np.roll(np.roll(m, 1, 0), 1, 1)) / 4
    return np.clip(m2[idx[:, None], idx[None, :]], 0, 1)


def arka_doku(ad, ayar, seed):
    rng = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:H_ART, 0:W].astype(np.float32)
    px, py = xx - (W - 1) / 2, yy - (H_ART - 1) / 2
    r = KOSE_YARICAP / KART_EN * W
    qx, qy = np.abs(px) - (W / 2 - r), np.abs(py) - (H_ART / 2 - r)
    ic = -(np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r)  # kenardan iceri px

    zemin, cerceve = ayar["zemin"], ayar["cerceve"]
    n_genis = gurultu(rng, H_ART, W, 6, 4)
    n_ince = gurultu(rng, H_ART, W, 48, 32)
    renk = np.empty((H_ART, W, 3), np.float32)
    metal = np.zeros((H_ART, W), np.float32)

    # zemin: hafif dalgalanma + soluk baklava kafes
    z = zemin * (0.92 + 0.12 * n_genis + 0.05 * n_ince)[..., None]
    a, b = (xx + yy) % 96, (xx - yy) % 96
    kafes = np.minimum(np.minimum(a, 96 - a), np.minimum(b, 96 - b))   # en yakin capraz cizgiye uzaklik
    cizgi = np.clip(1.5 - kafes, 0, 1)
    z = z * (1 + 0.10 * cizgi[..., None] * (ic > 84)[..., None])
    renk[:] = z

    def boya(maske, c, m=True):
        maske = np.clip(maske, 0, 1)[..., None]
        ton = c * (0.90 + 0.14 * n_ince)[..., None]
        renk[:] = renk * (1 - maske) + ton * maske
        if m:
            metal[:] = np.maximum(metal, maske[..., 0] * ayar["metal"])

    def bant(a, b):
        return np.clip(ic - a + 0.5, 0, 1) * np.clip(b - ic + 0.5, 0, 1)

    # dis parsomen payi, cerceve, ince ic cizgi
    pars = PARSOMEN * (0.95 + 0.08 * n_ince)[..., None]
    eskime = (0.6 * np.clip((14 - ic) / 14, 0, 1) * n_genis)[..., None]
    pars = pars * (1 - eskime) + ESKI_KENAR * eskime
    m_pars = np.clip(30.5 - ic, 0, 1)
    renk[:] = renk * (1 - m_pars[..., None]) + pars * m_pars[..., None]
    boya(bant(30, 52), cerceve)
    boya(bant(66, 72), cerceve)

    # kose baklavalari (ici bos)
    for sx in (-1, 1):
        for sy in (-1, 1):
            dd = np.abs(px - sx * (W / 2 - 112)) + np.abs(py - sy * (H_ART / 2 - 112))
            boya(np.clip(26.5 - dd, 0, 1) * np.clip(dd - 13.5, 0, 1), cerceve)
            boya(np.clip(6.5 - dd, 0, 1), cerceve)

    # madalyon: koyu disk, iki halka
    rr = np.hypot(px, py)
    disk = np.clip(300.5 - rr, 0, 1)[..., None]
    renk[:] = renk * (1 - disk) + zemin * 0.72 * (0.95 + 0.1 * n_genis)[..., None] * disk
    boya(np.clip(rr - 288.5, 0, 1) * np.clip(302.5 - rr, 0, 1), cerceve)
    boya(np.clip(rr - 314.5, 0, 1) * np.clip(320.5 - rr, 0, 1), cerceve)

    # amblem
    boyut = 420
    maske = ikon_maskesi(os.path.join(IKON_KLASORU, ayar["ikon"]), boyut)
    tam = np.zeros((H_ART, W), np.float32)
    y0, x0 = H_ART // 2 - boyut // 2, W // 2 - boyut // 2
    tam[y0:y0 + boyut, x0:x0 + boyut] = maske
    boya(tam, cerceve)

    # kenar seridi (kart yan yuzleri): parsomen, ust/alt kenarda koyu cizgi
    sy, sx = np.mgrid[0:H_SERIT, 0:W].astype(np.float32)
    ns = gurultu(rng, H_SERIT, W, 2, 64)
    serit = PARSOMEN * (0.90 + 0.12 * ns)[..., None]
    kenar = np.clip(1 - np.minimum(sy, H_SERIT - 1 - sy) / 7, 0, 1)[..., None]
    serit = serit * (1 - 0.45 * kenar) + ESKI_KENAR * 0.45 * kenar

    rgb = np.concatenate([renk, serit], 0)
    alfa = np.concatenate([1 - 0.85 * metal, np.ones((H_SERIT, W), np.float32)], 0)
    rgba = np.concatenate([np.clip(rgb, 0, 1), alfa[..., None]], 2)

    img = bpy.data.images.new(f"T_KartArka_{ad}", W, H, alpha=True)
    img.pixels = rgba[::-1].ravel()
    img.filepath_raw = os.path.join(KLASOR, f"T_KartArka_{ad}.png")
    img.file_format = "PNG"
    img.save()
    return img


# ---------------------------------------------------------------- geometri

def kart_cevresi():
    """Yuvarlak koseli dikdortgen, ustten bakista saat yonu tersine (x uzun kenar)."""
    hx, hy, r = KART_BOY / 2, KART_EN / 2, KOSE_YARICAP
    noktalar = []
    for cx, cy, a0 in ((hx - r, hy - r, 0), (-hx + r, hy - r, 90), (-hx + r, -hy + r, 180), (hx - r, -hy + r, 270)):
        for k in range(KOSE_PARCA + 1):
            a = math.radians(a0 + 90 * k / KOSE_PARCA)
            noktalar.append(Vector((cx + r * math.cos(a), cy + r * math.sin(a))))
    return noktalar


def ust_uv(p):
    return ((-p.y + KART_EN / 2) / KART_EN, V_SERIT + (1 - V_SERIT) * (p.x + KART_BOY / 2) / KART_BOY)


def kart_ekle(bm, uv, pts, z0):
    """Tek kartin prizmasi: ust yuz arka doku, alt yuz ve yanlar parsomen serit. pts kart_cevresi() sirasinda."""
    cevre = kart_cevresi()
    n = len(cevre)
    uzun = [0.0]
    for i in range(n):
        uzun.append(uzun[-1] + (cevre[(i + 1) % n] - cevre[i]).length)
    alt = [bm.verts.new((p.x, p.y, z0)) for p in pts]
    ust = [bm.verts.new((p.x, p.y, z0 + KART_KALINLIK)) for p in pts]
    f = bm.faces.new(ust)
    for lp, p in zip(f.loops, cevre):
        lp[uv].uv = ust_uv(p)
    f = bm.faces.new(list(reversed(alt)))
    for lp, p in zip(f.loops, reversed(cevre)):
        lp[uv].uv = (ust_uv(p)[0], V_SERIT * 0.5)
    for i in range(n):
        j = (i + 1) % n
        f = bm.faces.new((alt[i], alt[j], ust[j], ust[i]))
        u0, u1 = uzun[i] / uzun[-1], uzun[i + 1] / uzun[-1]
        for lp, c in zip(f.loops, ((u0, 0.004), (u1, 0.004), (u1, 0.036), (u0, 0.036))):
            lp[uv].uv = c


def ag_yap(ad, bm):
    me = bpy.data.meshes.new(ad)
    bm.to_mesh(me)
    bm.free()
    return me


def deste_agi():
    rng = random.Random(7)
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    for k in range(KART_SAYISI):
        son = k == KART_SAYISI - 1
        aci = math.radians(rng.uniform(-1.3, 1.3) if not son else 2.2)
        dx, dy = (rng.uniform(-0.022, 0.022), rng.uniform(-0.022, 0.022)) if not son else (0.012, -0.008)
        rot = Matrix.Rotation(aci, 2)
        kart_ekle(bm, uv, [rot @ p + Vector((dx, dy)) for p in kart_cevresi()], k * KART_ADIM)
    return ag_yap("SM_KartDestesi", bm)


def kart_agi():
    """Oyunda desteden cekilen tek kart; pivot kart merkezi, ust yuz arka yuz."""
    bm = bmesh.new()
    kart_ekle(bm, bm.loops.layers.uv.new("UVMap"), kart_cevresi(), -KART_KALINLIK / 2)
    return ag_yap("SM_Kart", bm)


def kutu_carpisma(ad, mn, mx):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector(((mn.x + mx.x) / 2 + v.co.x * (mx.x - mn.x), (mn.y + mx.y) / 2 + v.co.y * (mx.y - mn.y),
                       (mn.z + mx.z) / 2 + v.co.z * (mx.z - mn.z)))
    me = bpy.data.meshes.new(ad)
    bm.to_mesh(me)
    bm.free()
    return me


def sinirlar(me):
    xs = [v.co for v in me.vertices]
    return (Vector((min(c.x for c in xs), min(c.y for c in xs), min(c.z for c in xs))),
            Vector((max(c.x for c in xs), max(c.y for c in xs), max(c.z for c in xs))))


def yazi_agi(metin, font):
    cu = bpy.data.curves.new("yazi_tmp", "FONT")
    cu.body = metin
    cu.font = font
    cu.size = 1.0
    cu.align_x, cu.align_y = "CENTER", "CENTER"
    cu.extrude = 0.5
    cu.resolution_u = 3
    ob = bpy.data.objects.new("yazi_tmp", cu)
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(ob)
    bpy.data.curves.remove(cu)
    mn, mx = sinirlar(me)
    s = min(1.95 / (mx.x - mn.x), 0.19 / (mx.y - mn.y))
    yuk = 0.004
    # yazi -Y yonunde okunur, ustu +X; levhanin ust yuzeyine oturur
    T = (Matrix.Translation((0, 0, LEVHA_KALINLIK + yuk / 2 - 0.0005)) @ Matrix.Rotation(math.radians(-90), 4, "Z")
         @ Matrix.Diagonal((s, s, yuk / (mx.z - mn.z), 1)) @ Matrix.Translation(-(mn + mx) / 2))
    me.transform(T)
    return me


def levha_agi(ad, metin, font):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((v.co.x * LEVHA_EN, v.co.y * LEVHA_BOY, (v.co.z + 0.5) * LEVHA_KALINLIK))
    ust_kenar = [e for e in bm.edges if all(v.co.z > LEVHA_KALINLIK - 1e-5 for v in e.verts)]
    bmesh.ops.bevel(bm, geom=ust_kenar, offset=0.01, segments=1, affect="EDGES")
    levha_yuzleri = set(bm.faces)
    yazi = yazi_agi(metin, font)
    bm.from_mesh(yazi)
    bpy.data.meshes.remove(yazi)
    uv = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f in levha_yuzleri:
            # yuva 0 pirinc: metre olcekli kutu izdusumu
            f.material_index = 0
            eksen = max(range(3), key=lambda i: abs(f.normal[i]))
            for lp in f.loops:
                c = lp.vert.co
                lp[uv].uv = (c.y, c.x) if eksen == 2 else ((c.y, c.z) if eksen == 0 else (c.x, c.z))
        else:
            # yuva 1 yazi: deste dokusunun duz zemin rengi
            f.material_index = 1
            for lp in f.loops:
                lp[uv].uv = YAZI_UV
    me = bpy.data.meshes.new(ad)
    bm.to_mesh(me)
    bm.free()
    return me


# ---------------------------------------------------------------- sahne

def temizle():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 1.0


def nesne(ad, me, koleksiyon=None):
    ob = bpy.data.objects.new(ad, me)
    (koleksiyon or bpy.context.scene.collection).objects.link(ob)
    return ob


def malzeme(ad, renk=None, doku=None, metal=0.0, puruz=0.6):
    m = bpy.data.materials.new(ad)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Roughness"].default_value = puruz
    b.inputs["Metallic"].default_value = metal
    if renk is not None:
        b.inputs["Base Color"].default_value = (*renk, 1)
    if doku is not None:
        t = m.node_tree.nodes.new("ShaderNodeTexImage")
        t.image = doku
        m.node_tree.links.new(t.outputs["Color"], b.inputs["Base Color"])
        inv = m.node_tree.nodes.new("ShaderNodeMath")
        inv.operation = "SUBTRACT"
        inv.inputs[0].default_value = 1.0
        m.node_tree.links.new(t.outputs["Alpha"], inv.inputs[1])
        mul = m.node_tree.nodes.new("ShaderNodeMath")
        mul.operation = "MULTIPLY"
        mul.inputs[1].default_value = 0.6
        m.node_tree.links.new(inv.outputs[0], mul.inputs[0])
        m.node_tree.links.new(mul.outputs[0], b.inputs["Metallic"])
    return m


def disa_aktar(nesneler, dosya):
    bpy.ops.object.select_all(action="DESELECT")
    for o in nesneler:
        o.hide_set(False)
        o.select_set(True)
    bpy.context.view_layer.objects.active = nesneler[0]
    bpy.ops.export_scene.fbx(filepath=dosya, use_selection=True, global_scale=1.0, apply_unit_scale=False,
                             apply_scale_options="FBX_SCALE_NONE", mesh_smooth_type="FACE", use_mesh_modifiers=True,
                             add_leaf_bones=False, bake_anim=False, object_types={"MESH"})


def lineer(c):
    return tuple(float(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4) for x in c)


def onizleme(klasor, destemiz, levhalar, mats):
    sc = bpy.context.scene
    os.makedirs(klasor, exist_ok=True)
    try:
        sc.render.engine = "BLENDER_EEVEE"
    except TypeError:
        sc.render.engine = "BLENDER_EEVEE_NEXT"
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x, sc.render.resolution_y = 1600, 1000
    on = bpy.data.collections.new("Onizleme")
    sc.collection.children.link(on)
    w = bpy.data.worlds.new("Dunya")
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs["Color"].default_value = (0.012, 0.010, 0.009, 1)
    sc.world = w

    masa = bpy.data.meshes.new("masa")
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=8)
    bm.to_mesh(masa)
    bm.free()
    m_masa = nesne("Masa", masa, on)
    m_masa.data.materials.append(malzeme("Onz_Masa", lineer(hex_renk("#2B1D14")), puruz=0.7))

    # Kader solda (Blender +Y = Unreal -Y), Musibet sagda
    yer = {"Kader": 1.6, "Musibet": -1.6}
    kader = destemiz
    kader.location = (0, yer["Kader"], 0)
    mus = nesne("Onizleme_Musibet", destemiz.data, on)
    mus.location = (0, yer["Musibet"], 0)
    mus.material_slots[0].link = "OBJECT"
    mus.material_slots[0].material = mats["Musibet"]
    for ad, lv in levhalar.items():
        lv.location = (-(KART_BOY / 2 + 0.40), yer[ad], 0)

    def isik(ad, tip, renk, guc, konum, boyut=3.0):
        L = bpy.data.lights.new(ad, tip)
        L.color, L.energy = renk, guc
        if tip == "AREA":
            L.size = boyut
        o = bpy.data.objects.new(ad, L)
        on.objects.link(o)
        o.location = konum
        o.rotation_euler = (Vector((0, 0, 0)) - Vector(konum)).to_track_quat("-Z", "Y").to_euler()
        return o

    isik("Ana", "AREA", (1.0, 0.72, 0.45), 4000, (-4, 3, 6), 4)
    isik("Dolgu", "AREA", (0.6, 0.7, 1.0), 600, (3, -5, 4), 5)

    cam = bpy.data.objects.new("Kamera", bpy.data.cameras.new("Kamera"))
    on.objects.link(cam)
    sc.camera = cam

    def cek(dosya, konum, hedef, lens=35, orto=None):
        cam.location = konum
        yon = Vector(hedef) - Vector(konum)
        # tam tepeden bakarken goruntunun ustu +X (zar kamerasindan ileri)
        cam.rotation_euler = ((0, 0, -math.pi / 2) if yon.normalized().z < -0.999
                              else yon.to_track_quat("-Z", "Y").to_euler())
        cam.data.type = "ORTHO" if orto else "PERSP"
        if orto:
            cam.data.ortho_scale = orto
        cam.data.lens = lens
        sc.render.filepath = os.path.join(klasor, dosya)
        bpy.ops.render.render(write_still=True)

    cek("deste_onizleme_zar_kamerasi.png", (-7.5, 0, 5.2), (0, 0, 0.2), 40)
    cek("deste_onizleme_ust.png", (-0.3, 0, 10), (-0.3, 0, 0), orto=7.0)
    cek("deste_onizleme_yakin.png", (-4.2, 4.6, 1.3), (0, 1.6, 0.15), 45)

    # sahneyi kaydetmeden once onizleme yerlesimini geri al
    kader.location = (0, 0, 0)
    for lv in levhalar.values():
        lv.location = (0, 0, 0)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    onz = argv[argv.index("--onizleme") + 1] if "--onizleme" in argv else None
    temizle()
    if "--yalniz-kart" in argv:
        kart = nesne("SM_Kart", kart_agi())
        kart.data.materials.append(malzeme("M_Kart"))
        disa_aktar([kart], os.path.join(KLASOR, "SM_Kart.fbx"))
        return
    dokular = {ad: arka_doku(ad, ayar, seed) for (ad, ayar), seed in zip(DESTELER.items(), (11, 23))}
    # FBX yuva adi "M_Kart"; Blender'da onizleme icin Kader dokusunu tasir, Unreal'da yuvaya MI atanir.
    mats = {"Kader": malzeme("M_Kart", doku=dokular["Kader"], puruz=0.55),
            "Musibet": malzeme("Onz_Kart_Musibet", doku=dokular["Musibet"], puruz=0.55)}

    me = deste_agi()
    me.materials.append(mats["Kader"])
    deste = nesne("SM_KartDestesi", me)
    mn, mx = sinirlar(me)
    ucx = nesne("UCX_SM_KartDestesi", kutu_carpisma("UCX_SM_KartDestesi", mn, mx))
    ucx.display_type = "WIRE"
    disa_aktar([deste, ucx], os.path.join(KLASOR, "SM_KartDestesi.fbx"))

    kart_me = kart_agi()
    kart_me.materials.append(mats["Kader"])
    kart = nesne("SM_Kart", kart_me)
    kart.hide_render = True
    disa_aktar([kart], os.path.join(KLASOR, "SM_Kart.fbx"))

    font = bpy.data.fonts.load(CINZEL)
    pirinc = malzeme("Pirinc", lineer(hex_renk("#B5893F")), metal=1.0, puruz=0.45)
    levhalar = {}
    for ad, metin in (("Kader", "MELEKLERİN LÜTFU"), ("Musibet", "MUSİBET ÇUKURU")):
        lme = levha_agi(f"SM_DesteLevha_{ad}", metin, font)
        lme.materials.append(pirinc)
        lme.materials.append(malzeme(f"Yazi_{ad}", lineer(DESTELER[ad]["zemin"]), puruz=0.6))
        lob = nesne(f"SM_DesteLevha_{ad}", lme)
        levhalar[ad] = lob
        mn, mx = sinirlar(lme)
        mx.z = LEVHA_KALINLIK + 0.004
        lucx = nesne(f"UCX_SM_DesteLevha_{ad}", kutu_carpisma(f"UCX_SM_DesteLevha_{ad}", mn, mx))
        lucx.display_type = "WIRE"
        disa_aktar([lob, lucx], os.path.join(KLASOR, f"SM_DesteLevha_{ad}.fbx"))

    if onz:
        for o in bpy.data.objects:
            if o.name.startswith("UCX_"):
                o.hide_render = True
        onizleme(onz, deste, levhalar, mats)

    for img in dokular.values():
        img.pack()
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(KLASOR, "Desteler.blend"))
    print("DESTE_TAMAM", {o.name: tuple(round(d, 3) for d in o.dimensions) for o in bpy.data.objects
                          if o.type == "MESH"})


main()
