"""Eskimis parsomen dokulari uretir (numpy gerekir; Blender'in Python'unda var).

Kullanim:
  "C:/Program Files/Blender Foundation/Blender 5.2/5.2/python/bin/python.exe" -I parsomen_uret.py <cikis_klasoru>

Cikti:
  T_Parsomen.png       2x2 atlas, her hucre 683x1024 (kare yuzu 200x300 orani).
                       Dort cesit; TahtaDizici kare indeksine gore (i % 4) UV bolgesi secer.
                       Hucre sirasi: 0 sol ust, 1 sag ust, 2 sol alt, 3 sag alt.
  T_Parsomen_Kose.png  1024x1024 kose parsomeni, ince eskimis altin ic cerceve.
"""
import os
import struct
import sys
import zlib

import numpy as np

TABAN = np.array([233, 221, 191], np.float32) / 255.0   # #E9DDBF krem
LEKE = np.array([196, 160, 104], np.float32) / 255.0    # cay lekesi
KENAR = np.array([150, 108, 60], np.float32) / 255.0    # eskimis kenar
YANIK = np.array([82, 54, 30], np.float32) / 255.0      # yanik uc
ALTIN = np.array([184, 137, 59], np.float32) / 255.0    # #B8893B
ACIK = np.array([246, 238, 214], np.float32) / 255.0    # acik krem


def deger_gurultusu(rng, h, w, hy, hx):
    """hy x hx hucreli yumusak deger gurultusu, 0..1."""
    g = rng.random((hy + 2, hx + 2)).astype(np.float32)
    y = np.arange(h, dtype=np.float32) / h * hy
    x = np.arange(w, dtype=np.float32) / w * hx
    iy, ix = y.astype(int), x.astype(int)
    ty, tx = y - iy, x - ix
    ty = (ty * ty * (3 - 2 * ty))[:, None]
    tx = (tx * tx * (3 - 2 * tx))[None, :]
    a = g[iy[:, None], ix[None, :]]
    b = g[iy[:, None], ix[None, :] + 1]
    c = g[iy[:, None] + 1, ix[None, :]]
    d = g[iy[:, None] + 1, ix[None, :] + 1]
    return (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty


def fbm(rng, h, w, hucre, oktav, kalicilik=0.5):
    """hucre: en buyuk olcekte kisa kenardaki hucre sayisi."""
    toplam = np.zeros((h, w), np.float32)
    genlik, norm = 1.0, 0.0
    k = min(h, w)
    for o in range(oktav):
        n = hucre * (2 ** o)
        toplam += genlik * deger_gurultusu(rng, h, w, max(1, round(n * h / k)), max(1, round(n * w / k)))
        norm += genlik
        genlik *= kalicilik
    return toplam / norm


def bulanik(a, r):
    """Kutu bulaniklik (ayrilabilir), r piksel yaricap."""
    if r < 1:
        return a
    k = 2 * r + 1
    p = np.pad(a, r, mode='edge')
    c = np.cumsum(p, axis=0)
    c = np.vstack([np.zeros((1, c.shape[1]), c.dtype), c])
    a = (c[k:] - c[:-k]) / k
    c = np.cumsum(a, axis=1)
    c = np.hstack([np.zeros((c.shape[0], 1), c.dtype), c])
    return (c[:, k:] - c[:, :-k]) / k


def lifler(rng, h, w, adet):
    """Rastgele yonlu kisa, hafif kivrik lifler; -1..1 arasi iz."""
    iz = np.zeros((h, w), np.float32)
    ornek = 24
    t = np.linspace(0, 1, ornek, dtype=np.float32)[None, :]
    x0 = rng.random((adet, 1)) * w
    y0 = rng.random((adet, 1)) * h
    aci = rng.random((adet, 1)) * np.pi
    # lifler cogunlukla tek yone yakin (deri dokusu), bir kismi rastgele
    aci = np.where(rng.random((adet, 1)) < 0.6, 0.25 + rng.normal(0, 0.35, (adet, 1)), aci)
    boy = rng.uniform(0.012, 0.05, (adet, 1)) * min(h, w)
    kivrim = rng.normal(0, 0.25, (adet, 1))
    a = aci + kivrim * (t - 0.5)
    x = (x0 + np.cos(a) * boy * (t - 0.5)).astype(int) % w
    y = (y0 + np.sin(a) * boy * (t - 0.5)).astype(int) % h
    isaret = np.where(rng.random((adet, 1)) < 0.65, -1.0, 1.0) * rng.uniform(0.4, 1.0, (adet, 1))
    np.add.at(iz, (y.ravel(), x.ravel()), np.repeat(isaret, ornek, axis=1).ravel())
    return np.clip(bulanik(iz, 1) * 1.6, -1, 1)


def karistir(renk, hedef, m):
    return renk + (hedef[None, None, :] - renk) * m[:, :, None]


def parsomen(tohum, h, w, altin_cerceve=False):
    rng = np.random.default_rng(tohum)
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    k = float(min(h, w))

    # 1. bulutlanma: genis, yumusak parlaklik ve sicaklik dalgalari
    bulut = fbm(rng, h, w, 3, 5) - 0.5
    sicak = fbm(rng, h, w, 2, 3) - 0.5
    renk = np.broadcast_to(TABAN, (h, w, 3)).copy()
    # koyu bolgeler griye degil sicak kahveye kayar
    renk = karistir(renk, LEKE, np.clip(-bulut * 1.15, 0, 0.38))
    renk = karistir(renk, ACIK, np.clip(bulut * 0.7, 0, 0.22))
    renk = karistir(renk, LEKE, np.clip(sicak * 0.35 + 0.03, 0, 0.15))

    # 2. lifler ve ince tane
    lif = lifler(rng, h, w, int(h * w / 70))
    renk *= (1 + lif * 0.028)[:, :, None]
    tane = rng.normal(0, 1, (h, w)).astype(np.float32)
    renk *= (1 + bulanik(tane, 1) * 0.022 + tane * 0.008)[:, :, None]

    # 3. cay lekeleri: hafif ic koyulasma, belirgin kurumus kenar halkasi
    for _ in range(rng.integers(2, 5)):
        cx, cy = rng.uniform(0.05, 0.95) * w, rng.uniform(0.05, 0.95) * h
        r = rng.uniform(0.12, 0.32) * k
        bozulma = fbm(rng, h, w, 3, 5) - 0.5
        dn = np.hypot(xx - cx, (yy - cy) * rng.uniform(0.75, 1.3)) / r + bozulma * 1.1
        ic = np.clip((1 - dn) / 0.25, 0, 1)
        # halka yer yer kopuk: kurumus cay izi
        kopukluk = np.clip(fbm(rng, h, w, 5, 2) * 2.2 - 0.7, 0, 1)
        halka = np.exp(-((dn - 1) / 0.03) ** 2) * kopukluk
        guc = rng.uniform(0.5, 1.0)
        renk = karistir(renk, LEKE, (ic * 0.12 + halka * 0.18) * guc)

    # 4. pas lekeleri (foxing): kucuk kahverengi noktalar
    for _ in range(rng.integers(10, 26)):
        cx, cy = rng.random() * w, rng.random() * h
        r = rng.uniform(0.003, 0.011) * k
        x0, x1 = int(max(0, cx - 4 * r)), int(min(w, cx + 4 * r + 1))
        y0, y1 = int(max(0, cy - 4 * r)), int(min(h, cy + 4 * r + 1))
        d = np.hypot(xx[y0:y1, x0:x1] - cx, yy[y0:y1, x0:x1] - cy) / r
        m = np.exp(-d * d) * rng.uniform(0.15, 0.35)
        renk[y0:y1, x0:x1] = karistir(renk[y0:y1, x0:x1], KENAR, m)

    # 5. kenar eskimesi: gurultuyle bozulmus kenar uzakligi
    kenar_px = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy))
    kenar_px = kenar_px + (fbm(rng, h, w, 5, 6, 0.55) - 0.5) * 0.07 * k
    bant = 0.085 * k
    e = np.clip(1 - kenar_px / bant, 0, 1) ** 2.2
    renk = karistir(renk, KENAR, e * 0.62)
    yanik = np.clip(1 - kenar_px / (0.014 * k), 0, 1) ** 1.3
    renk = karistir(renk, YANIK, yanik * 0.8)

    # 6. kose asinmasi ve hafif vinyet
    kose = np.zeros((h, w), np.float32)
    for kx, ky in ((0, 0), (w, 0), (0, h), (w, h)):
        kose = np.maximum(kose, np.clip(1 - np.hypot(xx - kx, yy - ky) / (0.22 * k), 0, 1))
    renk = karistir(renk, KENAR, kose ** 2 * 0.45)
    vx, vy = (xx / w - 0.5) * 2, (yy / h - 0.5) * 2
    vinyet = np.clip((vx * vx + vy * vy) / 2, 0, 1)
    renk *= (1 - vinyet * 0.07)[:, :, None]

    # 7. kose parsomeni: ince eskimis altin ic cerceve (cift cizgi)
    if altin_cerceve:
        icp = np.minimum(np.minimum(xx, w - 1 - xx), np.minimum(yy, h - 1 - yy))
        asinma = np.clip(fbm(rng, h, w, 10, 3) * 1.6 - 0.15, 0.35, 1.0)
        for uzak, kalin, guc in ((0.058, 0.009, 0.95), (0.08, 0.0035, 0.75)):
            cizgi = np.clip(1 - np.abs(icp - uzak * k) / (kalin * k), 0, 1)
            renk = karistir(renk, ALTIN, cizgi * guc * asinma)

    return np.clip(renk, 0, 1)


def png_yaz(yol, rgb):
    h, w, _ = rgb.shape
    veri = (rgb * 255 + 0.5).astype(np.uint8)
    ham = b''.join(b'\x00' + veri[y].tobytes() for y in range(h))

    def parca(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)

    with open(yol, 'wb') as fp:
        fp.write(b'\x89PNG\r\n\x1a\n')
        fp.write(parca(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)))
        fp.write(parca(b'IDAT', zlib.compress(ham, 9)))
        fp.write(parca(b'IEND', b''))
    print('ok', yol, w, h)


def main(klasor):
    hw, hh = 683, 1024
    atlas = np.zeros((2 * hh, 2 * hw, 3), np.float32)
    for c, tohum in enumerate((11, 23, 37, 41)):
        y, x = (c // 2) * hh, (c % 2) * hw
        atlas[y:y + hh, x:x + hw] = parsomen(tohum, hh, hw)
    png_yaz(os.path.join(klasor, 'T_Parsomen.png'), atlas)
    png_yaz(os.path.join(klasor, 'T_Parsomen_Kose.png'), parsomen(53, 1024, 1024, altin_cerceve=True))


if __name__ == '__main__':
    main(sys.argv[1])
