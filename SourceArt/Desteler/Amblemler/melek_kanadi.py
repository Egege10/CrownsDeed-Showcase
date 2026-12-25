"""Meleklerin Lutfu amblemi: iki kanat, hale ve ortada isik damlasi. Ozgun cizim.
Calistirma: python melek_kanadi.py  ->  melek-kanadi.png (512, siyah, saydam zemin)
"""
import os
import struct
import zlib

import numpy as np

N, UST = 512, 3                                   # cikti boyu, ust ornekleme
n = N * UST
yy, xx = np.mgrid[0:n, 0:n].astype(np.float32)
X, Y = (xx + 0.5) / n - 0.5, 0.574 - (yy + 0.5) / n  # merkez 0 (cizim ortalansin diye biraz asagida), yukari +
AX = np.abs(X)                                     # sag kanat cizilir, sol ayna
BOSLUK = 0.0085
resim = np.zeros((n, n), bool)


def damla(px, py, a, b, ra, rb):
    """a'dan b'ye yaricapi degisen kapsule isaretli uzaklik."""
    ax, ay = a
    dx, dy = b[0] - ax, b[1] - ay
    t = np.clip(((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy), 0, 1)
    # tuy: ortaya dogru genisler, uca dogru sivrilir
    r = ra + (rb - ra) * t + 0.35 * (ra + rb) * np.sin(np.pi * t)
    return np.hypot(px - ax - dx * t, py - ay - dy * t) - r


def ekle(d):
    """Sekli cevresinde ince bosluk birakarak basar (oyma gorunumu)."""
    global resim
    resim = (resim & ~(d < BOSLUK)) | (d < 0)


def kol(t):
    p0, p1, p2 = np.array([0.062, -0.150]), np.array([0.075, 0.215]), np.array([0.300, 0.205])
    return (1 - t) ** 2 * p0 + 2 * t * (1 - t) * p1 + t * t * p2


def tuyler(adet, t0, t1, boy0, boy1, aci0, aci1, ra, rb):
    for i in range(adet):
        k = i / (adet - 1)
        a = kol(t0 + (t1 - t0) * k)
        boy, aci = boy0 + (boy1 - boy0) * k ** 0.8, np.radians(aci0 + (aci1 - aci0) * k)
        b = a + boy * np.array([np.cos(aci), np.sin(aci)])
        ekle(damla(AX, Y, a, b, ra, rb))


tuyler(7, 0.10, 1.00, 0.17, 0.385, -80, -64, 0.022, 0.009)   # uzun tuyler
tuyler(6, 0.20, 0.98, 0.095, 0.195, -70, -56, 0.021, 0.011)  # orta sira
for i in range(160):                                           # kanat kolu
    t = i / 159
    q = kol(t)
    d = np.hypot(AX - q[0], Y - q[1]) - (0.033 - 0.011 * t)
    kol_d = d if i == 0 else np.minimum(kol_d, d)
ekle(kol_d)

# ortada isik damlasi
ekle(np.maximum(damla(X, Y, (0, -0.205), (0, -0.040), 0.026, 0.001), -0.5))
# hale: basik halka
hale = np.hypot(X / 0.150, (Y - 0.345) / 0.055)
kalin = np.hypot(X / 0.108, (Y - 0.349) / 0.026)
resim |= (hale < 1) & (kalin > 1)

alfa = resim.reshape(N, UST, N, UST).mean((1, 3))
rgba = np.zeros((N, N, 4), np.uint8)
rgba[..., 3] = (alfa * 255).round()
ham = b"".join(b"\0" + s.tobytes() for s in rgba)
parca = lambda tip, v: struct.pack(">I", len(v)) + tip + v + struct.pack(">I", zlib.crc32(tip + v))
yol = os.path.join(os.path.dirname(os.path.abspath(__file__)), "melek-kanadi.png")
with open(yol, "wb") as f:
    f.write(b"\x89PNG\r\n\x1a\n" + parca(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 6, 0, 0, 0))
            + parca(b"IDAT", zlib.compress(ham, 9)) + parca(b"IEND", b""))
print(yol)
