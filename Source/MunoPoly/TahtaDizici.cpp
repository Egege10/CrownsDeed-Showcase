#include "TahtaDizici.h"
#include "Blueprint/UserWidget.h"
#include "Components/Border.h"
#include "Components/SceneComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/World.h"
#include "KareVerisi.h"
#include "TurkceMetin.h"

namespace {
// Grup rengini parşömen üstünde "boya" gibi dursun diye %10 soldurur.
FLinearColor YumusatRenk(const FLinearColor &Renk) {
  FLinearColor Hsv = Renk.LinearRGBToHSV();
  Hsv.G *= 0.9f;
  return Hsv.HSVToLinearRGB();
}

// BP_KareVerisi yüzü (Widget bileşeni): kare 200x300 cm, aktör merkezinin
// 10 cm gerisinde. Köşe yüzü, karelerin uzun kenarına eşit bir kare.
constexpr float KareGenisligi = 200.f;
constexpr float KoseKenari = 300.f;
constexpr float YuzKaymasi = -10.f;

// T_Parsomen 2x2 atlas: dört parşömen çeşidi, kareye sırayla dağıtılır.
constexpr int32 ParsomenCesidi = 4;

// Kenarın başındaki köşeden Adim. karenin aktör merkezine uzaklık. Köşeler
// 10 * KareAraligi arayla kalır; aradaki dokuz kare eşit boşlukla yayılır.
float KenarMesafesi(int32 Adim, float KareAraligi) {
  if (Adim == 0)
    return 0.f;
  const float Bosluk =
      (10.f * KareAraligi - KoseKenari - 9.f * KareGenisligi) / 10.f;
  return KoseKenari * 0.5f + Bosluk + KareGenisligi * 0.5f - YuzKaymasi +
         (Adim - 1) * (KareGenisligi + Bosluk);
}

// Köşe yüzünü kare yapar ve aktörün tam ortasına alır.
void KoseYuzunuKareYap(AKareVerisi *Kare) {
  UWidgetComponent *Yuz = Kare->FindComponentByClass<UWidgetComponent>();
  if (!IsValid(Yuz))
    return;
  Yuz->SetDrawSize(FVector2D(KoseKenari, KoseKenari));
  FVector Konum = Yuz->GetRelativeLocation();
  Konum.X = 0.f;
  Yuz->SetRelativeLocation(Konum);
}

// Kare yüzünün parşömenini atlastaki bir çeşide ayarlar.
void ParsomenCesidiSec(AKareVerisi *Kare, int32 Indeks) {
  const UWidgetComponent *Yuz = Kare->FindComponentByClass<UWidgetComponent>();
  UUserWidget *Widget = IsValid(Yuz) ? Yuz->GetUserWidgetObject() : nullptr;
  UBorder *Zemin = IsValid(Widget)
                       ? Cast<UBorder>(Widget->GetWidgetFromName(TEXT("Border_489")))
                       : nullptr;
  if (!IsValid(Zemin)) {
    UE_LOG(LogTemp, Warning,
           TEXT("%s: parsomen zemini (Border_489) bulunamadi."),
           *Kare->KareAdi);
    return;
  }
  const int32 Cesit = Indeks % ParsomenCesidi;
  const FVector2f Baslangic((Cesit % 2) * 0.5f, (Cesit / 2) * 0.5f);
  FSlateBrush Firca = Zemin->Background;
  Firca.SetUVRegion(FBox2f(Baslangic, Baslangic + FVector2f(0.5f, 0.5f)));
  Zemin->SetBrush(Firca);
}
} // namespace

ATahtaDizici::ATahtaDizici() {
  PrimaryActorTick.bCanEverTick = false;

  SahneKoku = CreateDefaultSubobject<USceneComponent>(TEXT("SahneKoku"));
  RootComponent = SahneKoku;
}

void ATahtaDizici::BeginPlay() {
  Super::BeginPlay();

  // Oyun başladığında tahta diziliyse verileri ve 3D widget'ları garanti olarak
  // güncelle
  if (SiraliKarelerListesi.Num() == 40) {
    KareBilgileriniDoldur();
  }
}

void ATahtaDizici::KareleriOtomatikDiz() {
  if (!OrnekKareClass) {
    UE_LOG(
        LogTemp, Error,
        TEXT("HATA: OrnekKareClass secilmemis! Lutfen BP_KareVerisi atayin."));
    return;
  }

  // Önce sahnedeki eski kareleri temizle
  for (AKareVerisi *EskiKare : SiraliKarelerListesi) {
    if (IsValid(EskiKare)) {
      EskiKare->Destroy();
    }
  }
  SiraliKarelerListesi.Empty();

  UWorld *World = GetWorld();
  if (!World)
    return;

  FVector MerkezKonum = GetActorLocation();

  for (int32 i = 0; i < 40; i++) {
    int32 Kenar = i / 10;       // 0: Alt, 1: Sol, 2: Üst, 3: Sağ
    int32 Adim = i % 10;        // 0..9 arası kenar içi indeks
    bool bKoseMi = (Adim == 0); // 0, 10, 20, 30 indeksleri tam köşelerdir!

    const float KenarBoyu = 10.f * KareAraligi;
    const float Mesafe = KenarMesafesi(Adim, KareAraligi);
    FVector YerelPos = FVector::ZeroVector;
    FRotator Rotasyon = FRotator::ZeroRotator;

    // 10x10 Tahta Çevresi Hesaplaması
    switch (Kenar) {
    case 0: // 0 -> 10 arası
      YerelPos = FVector(Mesafe, 0.f, YPozisyonuZemin);
      Rotasyon = FRotator(0.f, 0.f, 0.f);
      break;
    case 1: // 10 -> 20 arası
      YerelPos = FVector(KenarBoyu, Mesafe, YPozisyonuZemin);
      Rotasyon = FRotator(0.f, 90.f, 0.f);
      break;
    case 2: // 20 -> 30 arası
      YerelPos = FVector(KenarBoyu - Mesafe, KenarBoyu, YPozisyonuZemin);
      Rotasyon = FRotator(0.f, 180.f, 0.f);
      break;
    case 3: // 30 -> 0 arası
      YerelPos = FVector(0.f, KenarBoyu - Mesafe, YPozisyonuZemin);
      Rotasyon = FRotator(0.f, 270.f, 0.f);
      break;
    }

    FVector DunyaPos = MerkezKonum + YerelPos;

    // Köşeyse ve Özel Köşe Sınıfı atanmışsa onu kullan, yoksa standart sınıfı
    // kullan
    TSubclassOf<AKareVerisi> SpawnSinifi =
        (bKoseMi && OzelKoseClass) ? OzelKoseClass : OrnekKareClass;
    if (!SpawnSinifi || !SpawnSinifi->IsChildOf(AKareVerisi::StaticClass())) {
      UE_LOG(LogTemp, Error,
             TEXT("HATA: Kare %d icin gecersiz SpawnSinifi! AKareVerisi turevi "
                  "olmali."),
             i);
      continue;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;
    SpawnParams.SpawnCollisionHandlingOverride =
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AKareVerisi *YeniKare = World->SpawnActor<AKareVerisi>(
        SpawnSinifi, DunyaPos, Rotasyon, SpawnParams);
    if (YeniKare) {
      YeniKare->AttachToActor(this,
                              FAttachmentTransformRules::KeepWorldTransform);

      // 4 ANA KÖŞENİN BOYUTUNU DİĞER KARTLARDAN FARKLI HALE GETİRİYORUZ
      if (bKoseMi) {
        YeniKare->SetActorScale3D(KoseBoyutCarpani);
      } else {
        YeniKare->SetActorScale3D(StandartKareBoyutu);
      }

      SiraliKarelerListesi.Add(YeniKare);
    }
  }

  // Kareler dizilir dizilmez bilgilerini ve renklerini üstlerine yaz!
  KareBilgileriniDoldur();
}

void ATahtaDizici::KareBilgileriniDoldur() {
  if (SiraliKarelerListesi.Num() == 0)
    return;

  TArray<FKareBilgiVerisi> Tablo;

  // --- 1. KENAR (0 - 9) ---
  Tablo.Add(FKareBilgiVerisi(TEXT("Başlangıç Sunağı"), EKareTipi::Baslangic, 0,
                             0, 0)); // KÖŞE 1 (İndeks 0)
  Tablo.Add(FKareBilgiVerisi(TEXT("Kerpiç Köy"), EKareTipi::Mulk, 1, 60, 10));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Kader Küresi"), EKareTipi::KaderKuresi, 0, 0, 0));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Bakır Ocakları"), EKareTipi::Mulk, 1, 60, 12));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Krallık Vergisi"), EKareTipi::Vergi, 0, 50, 0));
  Tablo.Add(FKareBilgiVerisi(TEXT("Demirciler Loncası"), EKareTipi::Lonca, 9,
                             200, 25));
  Tablo.Add(FKareBilgiVerisi(TEXT("Gümüş Dere"), EKareTipi::Mulk, 2, 100, 15));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Kader Küresi"), EKareTipi::KaderKuresi, 0, 0, 0));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Rüzgarlı Tepe"), EKareTipi::Mulk, 2, 100, 15));
  Tablo.Add(FKareBilgiVerisi(TEXT("Fırtına Gözetlemesi"), EKareTipi::Mulk, 2,
                             120, 20));

  // --- 2. KENAR (10 - 19) ---
  Tablo.Add(FKareBilgiVerisi(TEXT("Karanlık Zindan"), EKareTipi::Zindan, 0, 0,
                             0)); // KÖŞE 2 (İndeks 10)
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Kristal Mağara"), EKareTipi::Mulk, 3, 140, 25));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Krallık Ziyafeti"), EKareTipi::Ziyafet, 0, 0, 0));
  Tablo.Add(FKareBilgiVerisi(TEXT("Zümrüt Vadi"), EKareTipi::Mulk, 3, 140, 25));
  Tablo.Add(FKareBilgiVerisi(TEXT("Yakut Kule"), EKareTipi::Mulk, 3, 160, 30));
  Tablo.Add(FKareBilgiVerisi(TEXT("Tüccarlar Loncası"), EKareTipi::Lonca, 9,
                             200, 25));
  Tablo.Add(FKareBilgiVerisi(TEXT("Altın Başak"), EKareTipi::Mulk, 4, 180, 35));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Kader Küresi"), EKareTipi::KaderKuresi, 0, 0, 0));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Güneş Limanı"), EKareTipi::Mulk, 4, 180, 35));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Şafak Kalesi"), EKareTipi::Mulk, 4, 200, 40));

  // --- 3. KENAR (20 - 29) ---
  Tablo.Add(FKareBilgiVerisi(TEXT("Arena (Düello Meydanı)"), EKareTipi::Arena,
                             0, 0, 0)); // KÖŞE 3 (İndeks 20)
  Tablo.Add(FKareBilgiVerisi(TEXT("Kızıl Çöl"), EKareTipi::Mulk, 5, 220, 45));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Kader Küresi"), EKareTipi::KaderKuresi, 0, 0, 0));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Akrep Vahası"), EKareTipi::Mulk, 5, 220, 45));
  Tablo.Add(FKareBilgiVerisi(TEXT("Serap Şehri"), EKareTipi::Mulk, 5, 240, 50));
  Tablo.Add(FKareBilgiVerisi(TEXT("Büyücüler Loncası"), EKareTipi::Lonca, 9,
                             200, 25));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Buzul Geçidi"), EKareTipi::Mulk, 6, 260, 55));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Kuzey Işıkları"), EKareTipi::Mulk, 6, 260, 55));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Hazine Sandığı"), EKareTipi::Hazine, 0, 0, 0));
  Tablo.Add(FKareBilgiVerisi(TEXT("Kışhisar"), EKareTipi::Mulk, 6, 280, 60));

  // --- 4. KENAR (30 - 39) ---
  Tablo.Add(FKareBilgiVerisi(TEXT("Mistik Yolculuk"), EKareTipi::MistikYolculuk,
                             0, 0, 0)); // KÖŞE 4 (İndeks 30)
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Ejderha Yuvası"), EKareTipi::Mulk, 7, 300, 65));
  Tablo.Add(FKareBilgiVerisi(TEXT("Anka Tepesi"), EKareTipi::Mulk, 7, 300, 65));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Kader Küresi"), EKareTipi::KaderKuresi, 0, 0, 0));
  Tablo.Add(FKareBilgiVerisi(TEXT("Grifon Kayalıkları"), EKareTipi::Mulk, 7,
                             320, 70));
  Tablo.Add(FKareBilgiVerisi(TEXT("Suikastçılar Loncası"), EKareTipi::Lonca, 9,
                             200, 25));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Kader Küresi"), EKareTipi::KaderKuresi, 0, 0, 0));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Gökyüzü Sarayı"), EKareTipi::Mulk, 8, 350, 80));
  Tablo.Add(
      FKareBilgiVerisi(TEXT("Servet Vergisi"), EKareTipi::Vergi, 0, 100, 0));
  Tablo.Add(FKareBilgiVerisi(TEXT("Ebedi Taht"), EKareTipi::Mulk, 8, 400, 100));

  int32 Limit = FMath::Min(SiraliKarelerListesi.Num(), Tablo.Num());

  for (int32 i = 0; i < Limit; i++) {
    AKareVerisi *Kare = SiraliKarelerListesi[i];
    if (!IsValid(Kare))
      continue;

    const FKareBilgiVerisi &D = Tablo[i];

    Kare->KareAdi = D.Ad;
    Kare->Tip = D.Tip;
    Kare->RenkGrubuKodu = D.Renk;
    Kare->SatinAlmaFiyati = D.Fiyat;

    // Ev ve Otel maliyetlerini otomatik oranla
    if (D.Tip == EKareTipi::Mulk) {
      Kare->EvMaliyeti = FMath::Max(25, D.Fiyat / 2);
      Kare->OtelMaliyeti = D.Fiyat;
      Kare->EvBasiKiraArtisi = FMath::RoundToInt(D.Kira * 0.8f);
      Kare->OtelKiraBonusu = FMath::RoundToInt(D.Kira * 2.5f);
    }
    // Bağlananda bina bilgisi bu tablodan önce gelmiş olabilir: kirası ezilmesin.
    Kare->KiraBedeli = D.Kira + Kare->BinaKiraPayi();

    // 4 Ana Köşe İçin Özel Vurgu Renkleri ve Standart Mülk Renkleri
    FLinearColor SecilenRenk = FLinearColor::Gray;

    if (D.Tip == EKareTipi::Baslangic)
      SecilenRenk =
          FLinearColor(0.0f, 0.85f, 0.25f); // Zümrüt Yeşili (Başlangıç)
    else if (D.Tip == EKareTipi::Zindan)
      SecilenRenk = FLinearColor(0.12f, 0.12f, 0.15f); // Koyu Antrasit (Zindan)
    else if (D.Tip == EKareTipi::Arena)
      SecilenRenk = FLinearColor(0.85f, 0.1f, 0.05f); // Kan Kırmızısı (Arena)
    else if (D.Tip == EKareTipi::MistikYolculuk)
      SecilenRenk =
          FLinearColor(0.55f, 0.0f, 0.95f); // Mistik Mor (Mistik Yolculuk)
    else if (D.Tip == EKareTipi::KaderKuresi)
      SecilenRenk = FLinearColor(1.0f, 0.65f, 0.0f); // Turuncu/Altın
    else if (D.Tip == EKareTipi::Musibet || D.Tip == EKareTipi::Vergi)
      SecilenRenk = FLinearColor(0.4f, 0.0f, 0.1f); // Bordo
    else {
      switch (D.Renk) {
      case 1:
        SecilenRenk = FLinearColor(0.45f, 0.25f, 0.1f);
        break; // Kahverengi
      case 2:
        SecilenRenk = FLinearColor(0.2f, 0.7f, 1.0f);
        break; // Açık Mavi
      case 3:
        SecilenRenk = FLinearColor(0.85f, 0.15f, 0.6f);
        break; // Pembe/Macenta
      case 4:
        SecilenRenk = FLinearColor(1.0f, 0.45f, 0.0f);
        break; // Turuncu
      case 5:
        SecilenRenk = FLinearColor(0.9f, 0.1f, 0.1f);
        break; // Kırmızı
      case 6:
        SecilenRenk = FLinearColor(0.95f, 0.85f, 0.1f);
        break; // Sarı
      case 7:
        SecilenRenk = FLinearColor(0.1f, 0.65f, 0.2f);
        break; // Yeşil
      case 8:
        SecilenRenk = FLinearColor(0.1f, 0.15f, 0.85f);
        break; // Koyu Mavi
      case 9:
        SecilenRenk = FLinearColor(0.25f, 0.25f, 0.3f);
        break; // Lonca Grisi
      default:
        SecilenRenk = FLinearColor::White;
        break;
      }
    }

    // Köşelerin boyutunu tekrar garantiye al (Sonradan sadece
    // KareBilgileriniDoldur basılırsa bile bozulmasın)
    bool bKoseMi = (i % 10 == 0);
    Kare->SetActorScale3D(bKoseMi ? KoseBoyutCarpani : StandartKareBoyutu);

    // Blueprint'teki 3D Widget'ı tetikle!
    SecilenRenk = YumusatRenk(SecilenRenk);
    Kare->KartRengi = SecilenRenk;
    Kare->KartiGuncelle(FText::FromString(TurkceBuyukHarf(D.Ad)), SecilenRenk,
                       D.Fiyat);
    if (bKoseMi)
      KoseYuzunuKareYap(Kare);
    else
      ParsomenCesidiSec(Kare, i);
  }

  UE_LOG(LogTemp, Log,
         TEXT("✅ 40 Karenin tamamı dizildi, 4 köşe kare yapıldı ve kart "
              "bilgileri güncellendi!"));
}
