# Crown's Deed

Loş bir tavernanın masasında geçen, 2-4 kişilik fantastik bir masa oyunu. Zar at, toprak al, elf yurdunu Mabet'e dönüştür ve rakiplerini iflasa sürükle.

Unreal Engine 5.8 ile geliştiriliyor (C++ ve Blueprint). Oyun henüz yapım aşamasında.

> Bu depo bir tanıtımdır: oyunun C++ kaynak kodunu, Blender üretim betiklerini ve oyun görüntülerini içerir. Harita, Blueprint, model ve hazır paketler burada olmadığı için depo tek başına derlenip çalıştırılamaz.

![Oyun tahtası](docs/gorseller/tahta.jpg)

| Kurulum | Kader kartı | Mabet |
|---|---|---|
| ![Kurulum ekranı](docs/gorseller/kurulum.jpg) | ![Kraliyet Ödülü kartı](docs/gorseller/kart.jpg) | ![Mabet ve Narbash figürü](docs/gorseller/mabet.jpg) |

## Nasıl oynanır

1. Oyuncu sayısını, adları, renkleri ve figürleri seç: Golem, Greystone, Narbash ya da Wukong.
2. Herkes 1.500 altınla başlar. Sıran gelince **ZAR AT** düğmesine ya da **Space** tuşuna bas.
3. Sahipsiz mülkü satın alabilir ya da pas geçebilirsin. Başkasının mülkünde kira ödersin.
4. Kendi mülküne döndükçe onu geliştir: bayrak, üç seviye ev ve sonunda Mabet.
5. Parası biten iflas eder ve mülkleri yeniden satışa çıkar. Masada kalan son oyuncu kazanır.

### Kareler

| Kare | Etkisi |
|---|---|
| Mülk | Satın alınır, geliştirilir, kira getirir |
| Lonca | Satın alınabilen özel mülk |
| Kader Küresi | Yarı yarıya şansla Meleklerin Lütfu (iyi) ya da Musibet Çukuru (kötü) kartı çektirir |
| Ziyafet | Bir mülkün kirasını yükseltir |
| Hazine Sandığı | 100, 150 ya da 200 altın verir |
| Vergi | Hazineye ödeme yaptırır |
| Başlangıç Sunağı | Üstünden geçene altın verir |
| Arena | Şimdilik rastgele bir arena kartı uygular; zar düellosu planlanıyor |
| Karanlık Zindan | Uğrayan ziyaretçidir; bazı kartlar seni buraya kapatır |
| Mistik Yolculuk | Şimdilik mola yeri; ışınlanma planlanıyor |

## Durum

- [x] Aynı bilgisayarda 2-4 oyuncu
- [x] Mülk, kira, kart ve iflas kuralları
- [x] Online oyunun temeli: kurallar oyunu kuranın bilgisayarında çalışır
- [ ] Oda koduyla online bağlantı ve kopan oyuncunun geri dönüşü (yapılıyor)
- [ ] Oyuncu mumları, Zindan, Mistik Yolculuk ve Arena düellosu
- [ ] Ses efektleri ve bina ışıltıları

## Kaynak kod

Kurallar yalnızca oyunu kuranın bilgisayarında çalışır. Oyuncular istek yollar, sonuç bütün ekranlara dağıtılır. Aynı bilgisayarda oynanan oyun da aynı kodu kullanır.

| Dosya | Görev |
|---|---|
| [`PiyonKontrol`](Source/MunoPoly/PiyonKontrol.cpp) | Tur akışı, zar, yürüyüş, kare etkileri ve bakiye |
| [`SiraYonetici`](Source/MunoPoly/SiraYonetici.cpp) | Oyuncu listesi, sıra ve oyun sonu |
| [`OyunModu`](Source/MunoPoly/OyunModu.cpp) | Bağlanan oyuncuları karşılama |
| [`KareVerisi`](Source/MunoPoly/KareVerisi.cpp) | Sahiplik, kira ve binalar |
| [`TahtaDizici`](Source/MunoPoly/TahtaDizici.cpp) | 40 karelik tahtanın verisi ve dizilişi |
| [`TekZar`](Source/MunoPoly/TekZar.cpp) | Fizik tabanlı zar |
| [`KartGosterici`](Source/MunoPoly/KartGosterici.cpp) | Kart çekme animasyonu |
| [`KameraYonetici`](Source/MunoPoly/KameraYonetici.cpp) | Tahta, zar ve piyon kameraları |
| [`KurulumEkrani`](Source/MunoPoly/KurulumEkrani.cpp) | Kurulum ve oyun sonu ekranları |

`SourceArt` klasöründeki Python betikleri kart destelerini, zar tablasını, parşömen dokusunu, melek kanadı amblemini ve elf binasını üretir.

Proje MunoPoly adıyla başladı; C++ modülü bu adı hâlâ taşıyor.

## Haklar

Kaynak kod incelemeye açıktır, ancak bir açık kaynak lisansı verilmemiştir; tüm hakları saklıdır. Görüntülerdeki üçüncü taraf modeller (Paragon figürleri ve Fab paketleri) kendi sahiplerine aittir ve bu depoda yer almaz.
