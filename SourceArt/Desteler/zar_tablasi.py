"""Zar tablasi: koyu ahsap cerceve, eskimis altin serit, koyu yesil keceden zemin.

Kullanim (Blender 5.2, arka planda; once deste.py calismis olmali):
  blender.exe -b --factory-startup --python zar_tablasi.py -- [--onizleme <klasor>]

Uretir (bu klasore):
  T_ZarTablasi.png     1024x1024 atlas. Alt yari (v 0..0.5) altin, sol ust ahsap, sag ust kece.
                       Alfa = 1 - metal maskesi (M_Kart ile ayni kural).
  SM_ZarTablasi.fbx    tek malzeme yuvasi "M_ZarTablasi" (Unreal'da MI_ZarTablasi, M_Kart cocugu).
                       UCX: duz zemin + 4 gorunmez yuksek duvar (zar disari sicramasin).
  ZarTablasi.blend

Olcu metre, pivot taban ortasi. Zar ~1,45 m kup (dice_011 x 0,52; 2026-12-21 kullanici istegiyle 0,8 -> 0,52); kenar yuksekligi yarim zar.
"""
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector

KLASOR = os.path.dirname(os.path.abspath(__file__))

DIS_YARI, DIS_R = 3.5, 0.30          # 7 x 7 m dis olcu
CERCEVE = 0.35                        # kenar genisligi
IC_YARI, IC_R = DIS_YARI - CERCEVE, 0.20
KENAR_H = 0.70                        # gorunen kenar yuksekligi (yarim zar)
ZEMIN_H = 0.04                        # kece zemin ust yuzeyi
SERIT = (0.23, 0.29, 0.012)           # altin serit: distan iceri baslangic/bitis, kabarma
CARPISMA_H = 5.0                      # gorunmez duvar yuksekligi
KOSE_PARCA = 4

N = 1024


def hex_renk(h):
    return np.array([int(h[i:i + 2], 16) for i in (1, 3, 5)], np.float32) / 255.0


AHSAP = hex_renk("#2B1D14")
AHSAP_ACIK = hex_renk("#4A3322")
ALTIN = hex_renk("#B8893B")
KECE = hex_renk("#1F3A2C")


def gurultu(rng, h, w, hy, hx):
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


def atlas():
    rng = np.random.default_rng(5)
    h = N // 2
    # ahsap: u yonunde uzanan damarlar
    yy, xx = np.mgrid[0:h, 0:h].astype(np.float32)
    bukum = gurultu(rng, h, h, 4, 2) * 18
    damar = 0.5 + 0.5 * np.sin((yy + bukum) * 0.55 + 3 * gurultu(rng, h, h, 16, 3))
    lif = gurultu(rng, h, h, 160, 6)
    t = np.clip(0.55 * damar ** 3 + 0.25 * lif, 0, 1)[..., None]
    ahsap = AHSAP * (1 - t) + AHSAP_ACIK * t
    # kece: ince lif gurultusu, hafif leke
    kece = KECE * (0.88 + 0.10 * gurultu(rng, h, h, 128, 128) + 0.08 * gurultu(rng, h, h, 6, 6))[..., None]
    # altin: asinmis, koyu lekeli
    altin = ALTIN * (0.80 + 0.22 * gurultu(rng, h, N, 24, 48) - 0.15 * (gurultu(rng, h, N, 5, 10) > 0.7))[..., None]

    rgb = np.zeros((N, N, 3), np.float32)
    rgb[:h, :h] = ahsap          # goruntu ust satirlari = v 0.5..1
    rgb[:h, h:] = kece
    rgb[h:, :] = altin
    alfa = np.ones((N, N), np.float32)
    alfa[h:, :] = 1 - 0.85       # altin metal
    rgba = np.concatenate([np.clip(rgb, 0, 1), alfa[..., None]], 2)
    img = bpy.data.images.new("T_ZarTablasi", N, N, alpha=True)
    img.pixels = rgba[::-1].ravel()
    img.filepath_raw = os.path.join(KLASOR, "T_ZarTablasi.png")
    img.file_format = "PNG"
    img.save()
    return img


def cevre(yari, r):
    """Yuvarlak koseli kare, saat yonu tersine."""
    p = []
    for cx, cy, a0 in ((yari - r, yari - r, 0), (-yari + r, yari - r, 90), (-yari + r, -yari + r, 180),
                       (yari - r, -yari + r, 270)):
        for k in range(KOSE_PARCA + 1):
            a = math.radians(a0 + 90 * k / KOSE_PARCA)
            p.append(Vector((cx + r * math.cos(a), cy + r * math.sin(a))))
    return p


def bolge_uv(bolge, s, t):
    """bolge: 'ahsap' | 'kece' | 'altin'; s,t 0..1 bolge icinde."""
    s, t = min(max(s, 0.0), 1.0), min(max(t, 0.0), 1.0)
    if bolge == "ahsap":
        return (0.004 + 0.492 * s, 0.504 + 0.492 * t)
    if bolge == "kece":
        return (0.504 + 0.492 * s, 0.504 + 0.492 * t)
    return (0.004 + 0.992 * s, 0.004 + 0.492 * t)


def tabla_agi():
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    dis = cevre(DIS_YARI, DIS_R)
    ic = cevre(IC_YARI, IC_R)
    s1 = cevre(DIS_YARI - SERIT[0], DIS_R - SERIT[0] * 0.5)
    s2 = cevre(DIS_YARI - SERIT[1], DIS_R - SERIT[1] * 0.5)
    n = len(dis)
    E = 2 * DIS_YARI

    def ust_uv(f, bolge):
        for lp in f.loops:
            c = lp.vert.co
            lp[uv].uv = bolge_uv(bolge, (c.x + DIS_YARI) / E, (c.y + DIS_YARI) / E)

    def halka(a, b, za, zb, bolge):
        """a cevresinden b cevresine ust yuzey halkasi (yukari bakar)."""
        va = [bm.verts.new((p.x, p.y, za)) for p in a]
        vb = [bm.verts.new((p.x, p.y, zb)) for p in b]
        for i in range(n):
            j = (i + 1) % n
            ust_uv(bm.faces.new((va[i], va[j], vb[j], vb[i])), bolge)
        return va, vb

    def duvar(p, z0, z1, disa, bolge):
        alt = [bm.verts.new((q.x, q.y, z0)) for q in p]
        ust = [bm.verts.new((q.x, q.y, z1)) for q in p]
        uz = [0.0]
        for i in range(n):
            uz.append(uz[-1] + (p[(i + 1) % n] - p[i]).length)
        for i in range(n):
            j = (i + 1) % n
            q = (alt[i], alt[j], ust[j], ust[i]) if disa else (alt[j], alt[i], ust[i], ust[j])
            f = bm.faces.new(q)
            s0, s1_ = uz[i] / uz[-1], uz[i + 1] / uz[-1]
            ks = (s0, s1_, s1_, s0) if disa else (s1_, s0, s0, s1_)
            for lp, s, v in zip(f.loops, ks, (z0, z0, z1, z1)):
                # s cevre boyunca (damar u yonunde, kenar boyunca uzanir), t yukseklik
                lp[uv].uv = bolge_uv(bolge, s, v / KENAR_H * 0.25)

    H, Z = KENAR_H, SERIT[2]
    duvar(dis, 0.0, H, True, "ahsap")
    duvar(ic, ZEMIN_H, H, False, "ahsap")
    # ust yuzey: dis ahsap, kabarik altin serit (yan yuzleriyle), ic ahsap
    halka(dis, s1, H, H, "ahsap")
    duvar(s1, H, H + Z, True, "altin")
    halka(s1, s2, H + Z, H + Z, "altin")
    duvar(s2, H, H + Z, False, "altin")
    halka(s2, ic, H, H, "ahsap")
    # kece zemin ve alt yuz
    f = bm.faces.new([bm.verts.new((p.x, p.y, ZEMIN_H)) for p in ic])
    ust_uv(f, "kece")
    f = bm.faces.new([bm.verts.new((p.x, p.y, 0.0)) for p in reversed(dis)])
    ust_uv(f, "ahsap")
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    me = bpy.data.meshes.new("SM_ZarTablasi")
    bm.to_mesh(me)
    bm.free()
    return me


def kutu(ad, mn, mx):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector(((mn[0] + mx[0]) / 2 + v.co.x * (mx[0] - mn[0]), (mn[1] + mx[1]) / 2 + v.co.y * (mx[1] - mn[1]),
                       (mn[2] + mx[2]) / 2 + v.co.z * (mx[2] - mn[2])))
    me = bpy.data.meshes.new(ad)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(ad, me)
    bpy.context.scene.collection.objects.link(ob)
    ob.display_type = "WIRE"
    ob.hide_render = True
    return ob


def malzeme(ad, renk=None, doku=None, puruz=0.6):
    m = bpy.data.materials.new(ad)
    m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Roughness"].default_value = puruz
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
        m.node_tree.links.new(inv.outputs[0], b.inputs["Metallic"])
    return m


def lineer(c):
    return tuple(float(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4) for x in c)


def onizleme(klasor, tabla):
    sc = bpy.context.scene
    os.makedirs(klasor, exist_ok=True)
    try:
        sc.render.engine = "BLENDER_EEVEE"
    except TypeError:
        sc.render.engine = "BLENDER_EEVEE_NEXT"
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x, sc.render.resolution_y = 1600, 1000
    w = bpy.data.worlds.new("Dunya")
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs["Color"].default_value = (0.015, 0.012, 0.010, 1)
    sc.world = w
    on = bpy.data.collections.new("Onizleme")
    sc.collection.children.link(on)

    # tahta yerine acik ahsap zemin
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=13)
    me = bpy.data.meshes.new("tahta")
    bm.to_mesh(me)
    bm.free()
    tahta = bpy.data.objects.new("Tahta", me)
    on.objects.link(tahta)
    tahta.data.materials.append(malzeme("Onz_Tahta", lineer(hex_renk("#9A6A3C")), puruz=0.7))

    # desteler ve levhalar (Desteler.blend'den), tablanin iki yaninda, 40 cm aralikla
    dosya = os.path.join(KLASOR, "Desteler.blend")
    with bpy.data.libraries.load(dosya) as (src, dst):
        dst.objects = [n for n in src.objects if n in ("SM_KartDestesi", "Onizleme_Musibet", "SM_DesteLevha_Kader",
                                                        "SM_DesteLevha_Musibet")]
    dy = DIS_YARI + 0.40 + 1.21
    yer = {"SM_KartDestesi": (0, dy, 0), "Onizleme_Musibet": (0, -dy, 0),
           "SM_DesteLevha_Kader": (-2.25, dy, 0), "SM_DesteLevha_Musibet": (-2.25, -dy, 0)}
    for o in dst.objects:
        on.objects.link(o)
        o.location = yer[o.name]

    # olcek icin zar vekili (1,45 m kup)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.45)
    me = bpy.data.meshes.new("zar")
    bm.to_mesh(me)
    bm.free()
    zar = bpy.data.objects.new("Zar_Vekili", me)
    on.objects.link(zar)
    zar.location = (0.5, 0.6, ZEMIN_H + 0.725)
    zar.rotation_euler = (0, 0, 0.5)
    zar.data.materials.append(malzeme("Onz_Zar", lineer(hex_renk("#C9A56A")), puruz=0.5))

    def isik(ad, renk, guc, konum, boyut):
        L = bpy.data.lights.new(ad, "AREA")
        L.color, L.energy, L.size = renk, guc, boyut
        o = bpy.data.objects.new(ad, L)
        on.objects.link(o)
        o.location = konum
        o.rotation_euler = (-Vector(konum)).to_track_quat("-Z", "Y").to_euler()

    isik("Ana", (1.0, 0.72, 0.45), 14000, (-10, 6, 16), 8)
    isik("Dolgu", (0.6, 0.7, 1.0), 1500, (8, -12, 10), 10)

    cam = bpy.data.objects.new("Kamera", bpy.data.cameras.new("Kamera"))
    on.objects.link(cam)
    sc.camera = cam

    def cek(ad, konum, hedef, lens=20, ust=False):
        cam.location = konum
        cam.rotation_euler = ((0, 0, -math.pi / 2) if ust
                              else (Vector(hedef) - Vector(konum)).to_track_quat("-Z", "Y").to_euler())
        cam.data.lens = lens
        cam.data.sensor_width = 24
        sc.render.filepath = os.path.join(klasor, ad)
        bpy.ops.render.render(write_still=True)

    # zar kamerasi: pitch -60, 30 m uzaklik (oyundaki ZarKameraNoktasi ile ayni aci ve 20 mm lens)
    cek("tabla_onizleme_zar_kamerasi.png", (-15.0, 0, 25.98), (0, 0, 0), 20)
    cek("tabla_onizleme_yakin.png", (-8.5, 5, 4.2), (0, 0, 0.35), 28)
    cek("tabla_onizleme_ust.png", (0, 0, 22), (0, 0, 0), 24, ust=True)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    onz = argv[argv.index("--onizleme") + 1] if "--onizleme" in argv else None
    bpy.ops.wm.read_factory_settings(use_empty=True)
    doku = atlas()
    me = tabla_agi()
    me.materials.append(malzeme("M_ZarTablasi", doku=doku, puruz=0.65))
    tabla = bpy.data.objects.new("SM_ZarTablasi", me)
    bpy.context.scene.collection.objects.link(tabla)

    D, C, H = DIS_YARI, CERCEVE, CARPISMA_H
    carp = [kutu("UCX_SM_ZarTablasi_00", (-D, -D, 0), (D, D, ZEMIN_H)),          # duz zemin
            kutu("UCX_SM_ZarTablasi_01", (D - C, -D, 0), (D, D, H)),
            kutu("UCX_SM_ZarTablasi_02", (-D, -D, 0), (-D + C, D, H)),
            kutu("UCX_SM_ZarTablasi_03", (-D + C, D - C, 0), (D - C, D, H)),
            kutu("UCX_SM_ZarTablasi_04", (-D + C, -D, 0), (D - C, -D + C, H))]

    bpy.ops.object.select_all(action="DESELECT")
    for o in [tabla] + carp:
        o.select_set(True)
    bpy.context.view_layer.objects.active = tabla
    bpy.ops.export_scene.fbx(filepath=os.path.join(KLASOR, "SM_ZarTablasi.fbx"), use_selection=True,
                             global_scale=1.0, apply_unit_scale=False, apply_scale_options="FBX_SCALE_NONE",
                             mesh_smooth_type="FACE", add_leaf_bones=False, bake_anim=False,
                             object_types={"MESH"})
    if onz:
        onizleme(onz, tabla)
    doku.pack()
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(KLASOR, "ZarTablasi.blend"))
    print("TABLA_TAMAM", tuple(round(d, 3) for d in tabla.dimensions), len(me.polygons))


main()
